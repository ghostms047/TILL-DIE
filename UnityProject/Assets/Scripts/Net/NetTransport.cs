using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using TillDie.Core;
using TillDie.Data;
using UnityEngine;

namespace TillDie.Net
{
    /// <summary>
    /// Self-contained LAN networking: TCP for state, UDP broadcast for host discovery. No third-party
    /// package, so the Android build has no external dependency and the host is authoritative for
    /// every gameplay decision.
    /// </summary>
    public sealed class NetTransport : MonoBehaviour
    {
        public bool IsHost { get; private set; }
        public bool Active { get; private set; }
        public int LocalPlayerId { get; private set; }
        public string PlayerName = "Investigator";
        public string Status = "offline";
        public int PeerCount { get { return _peers.Count; } }
        public List<LanHost> DiscoveredHosts = new List<LanHost>();

        public string MapId = "rowanhouse";
        public string EntityId = "mirrorveil";
        public int Difficulty;
        public int Seed;

        private sealed class Peer
        {
            public TcpClient Client;
            public NetworkStream Stream;
            public Thread Thread;
            public int PlayerId;
            public string Name;
            public volatile bool Dead;
            public readonly object WriteLock = new object();
        }

        private TcpListener _listener;
        private Thread _acceptThread;
        private Thread _discoveryThread;
        private UdpClient _discovery;
        private readonly List<Peer> _peers = new List<Peer>();
        private Peer _server; // set on clients: the connection to the host
        private int _nextPlayerId = 1;
        private volatile bool _running;
        private readonly ConcurrentQueue<KeyValuePair<Peer, byte[]>> _inbox = new ConcurrentQueue<KeyValuePair<Peer, byte[]>>();
        private readonly ConcurrentQueue<LanHost> _hostsFound = new ConcurrentQueue<LanHost>();
        private float _stateTimer;

        // ------------------------------------------------------------------ events

        public event Action PlayerBecameHost;
        public event Action<string> JoinFailed;
        public event Action Joined;
        public event Action<int, string> PeerJoined;
        public event Action<int> PeerLeft;
        public event Action<PlayerNet> PlayerStateReceived;
        public event Action<int, bool> DoorReceived;
        public event Action<int, bool> LightReceived;
        public event Action<EvidenceType, int> EvidenceReceived;
        public event Action<bool, int> HuntReceived;
        public event Action<byte, int, int> WorldEventReceived;
        public event Action<Vector3, float, int, bool, float> GhostReceived;
        public event Action<int, Vector3> PropReceived;
        public event Action<int, string> DeathReceived;
        public event Action<int, int> ReviveStartReceived;
        public event Action<int> ReviveReceived;
        public event Action<string> ChatReceived;
        public event Action<EvidenceType, int> JournalMarkReceived;
        public event Action<string> IdentifyReceived;
        public event Action<bool> BreakerReceived;
        public event Action<int, bool> HiddenReceived;
        public event Action<int> ExtractReceived;

        // ------------------------------------------------------------------ lifecycle

        public void HostGame(string playerName, string mapId, string entityId, int difficulty, int seed)
        {
            Leave();
            PlayerName = playerName;
            MapId = mapId;
            EntityId = entityId;
            Difficulty = difficulty;
            Seed = seed;

            try
            {
                _listener = new TcpListener(IPAddress.Any, GameInfo.GamePort);
                _listener.Start();
            }
            catch (Exception e)
            {
                Status = "host failed: " + e.Message;
                JoinFailed?.Invoke(Status);
                return;
            }

            IsHost = true;
            Active = true;
            LocalPlayerId = 0;
            _nextPlayerId = 1;
            _running = true;
            Status = "hosting on port " + GameInfo.GamePort;

            _acceptThread = new Thread(AcceptLoop) { IsBackground = true };
            _acceptThread.Start();
            StartDiscovery();
            PlayerBecameHost?.Invoke();
        }

        public void JoinGame(string playerName, string address)
        {
            Leave();
            PlayerName = playerName;
            Status = "connecting to " + address;

            TcpClient client = new TcpClient();
            Thread thread = new Thread(() =>
            {
                try
                {
                    client.Connect(address, GameInfo.GamePort);
                    Peer peer = new Peer
                    {
                        Client = client,
                        Stream = client.GetStream(),
                        PlayerId = -1,
                        Name = playerName
                    };
                    _server = peer;
                    _running = true;
                    StartReader(peer);
                    SendRaw(peer, NetProtocol.Frame(MsgType.JoinRequest, w =>
                    {
                        w.Write(GameInfo.ProtocolVersion);
                        NetProtocol.WriteString(w, playerName);
                    }));
                    Status = "handshaking";
                }
                catch (Exception e)
                {
                    Status = "join failed: " + e.Message;
                    JoinFailed?.Invoke(Status);
                }
            });
            thread.IsBackground = true;
            thread.Start();
        }

        public void Leave()
        {
            _running = false;
            Active = false;
            IsHost = false;
            Status = "offline";

            try { if (_listener != null) _listener.Stop(); } catch (Exception) { }
            _listener = null;

            try { if (_discovery != null) _discovery.Close(); } catch (Exception) { }
            _discovery = null;

            for (int i = 0; i < _peers.Count; i++) ClosePeer(_peers[i]);
            _peers.Clear();

            if (_server != null) { ClosePeer(_server); _server = null; }
        }

        private void OnDestroy()
        {
            Leave();
        }

        private void ClosePeer(Peer peer)
        {
            if (peer == null) return;
            peer.Dead = true;
            try { if (peer.Stream != null) peer.Stream.Close(); } catch (Exception) { }
            try { if (peer.Client != null) peer.Client.Close(); } catch (Exception) { }
        }

        // ------------------------------------------------------------------ sockets

        private void AcceptLoop()
        {
            while (_running && _listener != null)
            {
                try
                {
                    TcpClient client = _listener.AcceptTcpClient();
                    client.NoDelay = true;
                    Peer peer = new Peer
                    {
                        Client = client,
                        Stream = client.GetStream(),
                        PlayerId = -1
                    };
                    lock (_peers) { _peers.Add(peer); }
                    StartReader(peer);
                }
                catch (Exception)
                {
                    if (!_running) return;
                    Thread.Sleep(150);
                }
            }
        }

        private void StartReader(Peer peer)
        {
            peer.Thread = new Thread(() =>
            {
                try
                {
                    while (_running && !peer.Dead)
                    {
                        byte[] payload = NetFraming.ReadFrame(peer.Stream);
                        if (payload == null) break;
                        _inbox.Enqueue(new KeyValuePair<Peer, byte[]>(peer, payload));
                    }
                }
                catch (Exception) { }
                peer.Dead = true;
            });
            peer.Thread.IsBackground = true;
            peer.Thread.Start();
        }

        private void SendRaw(Peer peer, byte[] payload)
        {
            if (peer == null || peer.Stream == null || peer.Dead) return;
            try
            {
                lock (peer.WriteLock)
                {
                    NetFraming.WriteFrame(peer.Stream, payload);
                }
            }
            catch (Exception)
            {
                peer.Dead = true;
            }
        }

        private void SendToHost(MsgType type, Action<BinaryWriter> write)
        {
            if (IsHost) return;
            SendRaw(_server, NetProtocol.Frame(type, write));
        }

        private void Broadcast(MsgType type, Action<BinaryWriter> write, int exceptPlayerId = -1)
        {
            if (!IsHost) return;
            byte[] payload = NetProtocol.Frame(type, write);
            lock (_peers)
            {
                for (int i = 0; i < _peers.Count; i++)
                {
                    Peer peer = _peers[i];
                    if (peer.Dead || peer.PlayerId < 0 || peer.PlayerId == exceptPlayerId) continue;
                    SendRaw(peer, payload);
                }
            }
        }

        // ------------------------------------------------------------------ tick / dispatch

        private void Update()
        {
            Tick();
        }

        public void Tick()
        {
            if (!_running) return;

            LanHost found;
            while (_hostsFound.TryDequeue(out found))
            {
                bool replaced = false;
                for (int i = 0; i < DiscoveredHosts.Count; i++)
                {
                    if (DiscoveredHosts[i].Address == found.Address)
                    {
                        DiscoveredHosts[i] = found;
                        replaced = true;
                        break;
                    }
                }
                if (!replaced) DiscoveredHosts.Add(found);
            }

            KeyValuePair<Peer, byte[]> entry;
            int guard = 0;
            while (_inbox.TryDequeue(out entry) && guard++ < 256)
            {
                try { Handle(entry.Key, entry.Value); }
                catch (Exception e) { Debug.LogWarning("[TILL DIE] net message error: " + e.Message); }
            }

            if (IsHost)
            {
                lock (_peers)
                {
                    for (int i = _peers.Count - 1; i >= 0; i--)
                    {
                        Peer peer = _peers[i];
                        if (!peer.Dead) continue;
                        if (peer.PlayerId >= 0) PeerLeft?.Invoke(peer.PlayerId);
                        _peers.RemoveAt(i);
                    }
                }
            }
            else if (_server != null && _server.Dead)
            {
                _server = null;
                Active = false;
                Status = "disconnected";
                JoinFailed?.Invoke("Lost connection to the host");
            }
        }

        private void Handle(Peer peer, byte[] payload)
        {
            using (MemoryStream stream = new MemoryStream(payload))
            using (BinaryReader reader = new BinaryReader(stream, Encoding.UTF8))
            {
                MsgType type = (MsgType)reader.ReadByte();
                switch (type)
                {
                    case MsgType.JoinRequest:
                    {
                        if (!IsHost) return;
                        int version = reader.ReadInt32();
                        string name = NetProtocol.ReadStringSafe(reader);
                        if (version != GameInfo.ProtocolVersion)
                        {
                            SendRaw(peer, NetProtocol.Frame(MsgType.JoinReject, w => NetProtocol.WriteString(w, "Version mismatch")));
                            return;
                        }
                        if (_peers.Count > GameInfo.MaxPlayers)
                        {
                            SendRaw(peer, NetProtocol.Frame(MsgType.JoinReject, w => NetProtocol.WriteString(w, "Session full")));
                            return;
                        }

                        peer.PlayerId = _nextPlayerId++;
                        peer.Name = name;
                        SendRaw(peer, NetProtocol.Frame(MsgType.JoinAccept, w =>
                        {
                            w.Write(GameInfo.ProtocolVersion);
                            w.Write(peer.PlayerId);
                            NetProtocol.WriteString(w, MapId);
                            NetProtocol.WriteString(w, EntityId);
                            w.Write(Difficulty);
                            w.Write(Seed);
                        }));

                        // Send existing players so the newcomer can build proxies immediately.
                        var existing = new List<PlayerNet>();
                        lock (_peers)
                        {
                            for (int i = 0; i < _peers.Count; i++)
                            {
                                Peer other = _peers[i];
                                if (other == peer || other.PlayerId < 0) continue;
                                existing.Add(new PlayerNet
                                {
                                    Id = other.PlayerId,
                                    Name = other.Name ?? "Investigator",
                                    Position = Vector3.zero,
                                    Alive = true
                                });
                            }
                        }
                        for (int i = 0; i < existing.Count; i++)
                        {
                            PlayerNet p = existing[i];
                            SendRaw(peer, NetProtocol.Frame(MsgType.PlayerState, w => p.Write(w)));
                        }
                        PeerJoined?.Invoke(peer.PlayerId, name);
                        break;
                    }

                    case MsgType.JoinAccept:
                    {
                        if (IsHost) return;
                        reader.ReadInt32();
                        int id = reader.ReadInt32();
                        MapId = reader.ReadString();
                        EntityId = reader.ReadString();
                        Difficulty = reader.ReadInt32();
                        Seed = reader.ReadInt32();
                        LocalPlayerId = id;
                        Active = true;
                        Status = "connected";
                        Joined?.Invoke();
                        break;
                    }

                    case MsgType.JoinReject:
                    {
                        string reason = NetProtocol.ReadStringSafe(reader);
                        Status = "rejected: " + reason;
                        JoinFailed?.Invoke(reason);
                        break;
                    }

                    case MsgType.PlayerState:
                    {
                        PlayerNet p = PlayerNet.Read(reader);
                        if (IsHost && peer.PlayerId >= 0) p.Id = peer.PlayerId;
                        PlayerStateReceived?.Invoke(p);
                        if (IsHost) Broadcast(MsgType.PlayerState, w => p.Write(w), p.Id);
                        break;
                    }

                    case MsgType.Door:
                    {
                        int netId = reader.ReadInt32();
                        bool open = reader.ReadBoolean();
                        DoorReceived?.Invoke(netId, open);
                        if (IsHost) Broadcast(MsgType.Door, w => { w.Write(netId); w.Write(open); });
                        break;
                    }

                    case MsgType.Light:
                    {
                        int netId = reader.ReadInt32();
                        bool on = reader.ReadBoolean();
                        LightReceived?.Invoke(netId, on);
                        if (IsHost) Broadcast(MsgType.Light, w => { w.Write(netId); w.Write(on); });
                        break;
                    }

                    case MsgType.Evidence:
                    {
                        int typeId = reader.ReadByte();
                        int playerId = reader.ReadInt32();
                        EvidenceReceived?.Invoke((EvidenceType)typeId, playerId);
                        if (IsHost) Broadcast(MsgType.Evidence, w => { w.Write((byte)typeId); w.Write(playerId); });
                        break;
                    }

                    case MsgType.Hunt:
                    {
                        bool active = reader.ReadBoolean();
                        int target = reader.ReadInt32();
                        HuntReceived?.Invoke(active, target);
                        if (IsHost) Broadcast(MsgType.Hunt, w => { w.Write(active); w.Write(target); });
                        break;
                    }

                    case MsgType.WorldEvent:
                    {
                        byte kind = reader.ReadByte();
                        int a = reader.ReadInt32();
                        int b = reader.ReadInt32();
                        WorldEventReceived?.Invoke(kind, a, b);
                        if (IsHost) Broadcast(MsgType.WorldEvent, w => { w.Write(kind); w.Write(a); w.Write(b); });
                        break;
                    }

                    case MsgType.Ghost:
                    {
                        Vector3 pos = new Vector3(reader.ReadSingle(), reader.ReadSingle(), reader.ReadSingle());
                        float yaw = reader.ReadSingle();
                        int state = reader.ReadByte();
                        bool manifesting = reader.ReadBoolean();
                        float activity = reader.ReadSingle();
                        GhostReceived?.Invoke(pos, yaw, state, manifesting, activity);
                        if (IsHost) Broadcast(MsgType.Ghost, w =>
                        {
                            w.Write(pos.x); w.Write(pos.y); w.Write(pos.z);
                            w.Write(yaw); w.Write((byte)state); w.Write(manifesting); w.Write(activity);
                        });
                        break;
                    }

                    case MsgType.Prop:
                    {
                        int netId = reader.ReadInt32();
                        Vector3 pos = new Vector3(reader.ReadSingle(), reader.ReadSingle(), reader.ReadSingle());
                        PropReceived?.Invoke(netId, pos);
                        if (IsHost) Broadcast(MsgType.Prop, w =>
                        {
                            w.Write(netId); w.Write(pos.x); w.Write(pos.y); w.Write(pos.z);
                        });
                        break;
                    }

                    case MsgType.Death:
                    {
                        int id = reader.ReadInt32();
                        string cause = NetProtocol.ReadStringSafe(reader);
                        DeathReceived?.Invoke(id, cause);
                        if (IsHost) Broadcast(MsgType.Death, w => { w.Write(id); NetProtocol.WriteString(w, cause); });
                        break;
                    }

                    case MsgType.ReviveStart:
                    {
                        int target = reader.ReadInt32();
                        int reviver = reader.ReadInt32();
                        ReviveStartReceived?.Invoke(target, reviver);
                        if (IsHost) Broadcast(MsgType.ReviveStart, w => { w.Write(target); w.Write(reviver); });
                        break;
                    }

                    case MsgType.Revive:
                    {
                        int id = reader.ReadInt32();
                        ReviveReceived?.Invoke(id);
                        if (IsHost) Broadcast(MsgType.Revive, w => w.Write(id));
                        break;
                    }

                    case MsgType.Chat:
                    {
                        string text = NetProtocol.ReadStringSafe(reader);
                        ChatReceived?.Invoke(text);
                        if (IsHost) Broadcast(MsgType.Chat, w => NetProtocol.WriteString(w, text));
                        break;
                    }

                    case MsgType.JournalMark:
                    {
                        EvidenceType evidence = (EvidenceType)reader.ReadByte();
                        int mark = reader.ReadByte();
                        JournalMarkReceived?.Invoke(evidence, mark);
                        if (IsHost) Broadcast(MsgType.JournalMark, w => { w.Write((byte)evidence); w.Write((byte)mark); });
                        break;
                    }

                    case MsgType.Identify:
                    {
                        string entityId = NetProtocol.ReadStringSafe(reader);
                        IdentifyReceived?.Invoke(entityId);
                        if (IsHost) Broadcast(MsgType.Identify, w => NetProtocol.WriteString(w, entityId));
                        break;
                    }

                    case MsgType.Breaker:
                    {
                        bool on = reader.ReadBoolean();
                        BreakerReceived?.Invoke(on);
                        if (IsHost) Broadcast(MsgType.Breaker, w => w.Write(on));
                        break;
                    }

                    case MsgType.Hidden:
                    {
                        int id = reader.ReadInt32();
                        bool hidden = reader.ReadBoolean();
                        HiddenReceived?.Invoke(id, hidden);
                        if (IsHost) Broadcast(MsgType.Hidden, w => { w.Write(id); w.Write(hidden); });
                        break;
                    }

                    case MsgType.Extract:
                    {
                        int id = reader.ReadInt32();
                        ExtractReceived?.Invoke(id);
                        if (IsHost) Broadcast(MsgType.Extract, w => w.Write(id));
                        break;
                    }

                    case MsgType.Leave:
                    {
                        if (IsHost && peer.PlayerId >= 0)
                        {
                            PeerLeft?.Invoke(peer.PlayerId);
                            peer.Dead = true;
                        }
                        break;
                    }

                    case MsgType.Ping:
                        SendRaw(peer, NetProtocol.Frame(MsgType.Ping, null));
                        break;
                }
            }
        }

        // ------------------------------------------------------------------ public senders

        public void SendPlayerState(PlayerNet state)
        {
            if (!Active) return;
            if (IsHost)
            {
                Broadcast(MsgType.PlayerState, w => state.Write(w), state.Id);
            }
            else
            {
                SendToHost(MsgType.PlayerState, w => state.Write(w));
            }
        }

        public void RequestDoor(int netId, bool open)
        {
            SendToHost(MsgType.Door, w => { w.Write(netId); w.Write(open); });
        }

        /// <summary>Alias used by the door and breaker interactables.</summary>
        public void SendDoorRequest(int netId, bool open)
        {
            RequestDoor(netId, open);
        }

        public void SendBreakerRequest()
        {
            RequestBreaker();
        }

        public void BroadcastDoor(int netId, bool open)
        {
            if (IsHost) Broadcast(MsgType.Door, w => { w.Write(netId); w.Write(open); });
        }

        public void BroadcastLight(int netId, bool on)
        {
            if (IsHost) Broadcast(MsgType.Light, w => { w.Write(netId); w.Write(on); });
        }

        public void RequestBreaker()
        {
            SendToHost(MsgType.Breaker, w => w.Write(true));
        }

        public void BroadcastBreaker(bool on)
        {
            if (IsHost) Broadcast(MsgType.Breaker, w => w.Write(on));
        }

        public void RequestEvidence(EvidenceType type)
        {
            SendToHost(MsgType.Evidence, w => { w.Write((byte)type); w.Write(LocalPlayerId); });
        }

        public void BroadcastEvidence(EvidenceType type, int playerId)
        {
            if (IsHost) Broadcast(MsgType.Evidence, w => { w.Write((byte)type); w.Write(playerId); });
        }

        public void BroadcastHunt(bool active, int targetId)
        {
            if (IsHost) Broadcast(MsgType.Hunt, w => { w.Write(active); w.Write(targetId); });
        }

        public void BroadcastEvent(byte kind, int a, int b)
        {
            if (IsHost) Broadcast(MsgType.WorldEvent, w => { w.Write(kind); w.Write(a); w.Write(b); });
        }

        public void BroadcastGhost(Vector3 position, float yaw, int state, bool manifesting, float activity)
        {
            if (!IsHost) return;
            Broadcast(MsgType.Ghost, w =>
            {
                w.Write(position.x); w.Write(position.y); w.Write(position.z);
                w.Write(yaw); w.Write((byte)state); w.Write(manifesting); w.Write(activity);
            });
        }

        public void BroadcastProp(int netId, Vector3 position)
        {
            if (IsHost) Broadcast(MsgType.Prop, w => { w.Write(netId); w.Write(position.x); w.Write(position.y); w.Write(position.z); });
        }

        public void BroadcastDeath(int playerId, string cause)
        {
            if (IsHost) Broadcast(MsgType.Death, w => { w.Write(playerId); NetProtocol.WriteString(w, cause); });
        }

        public void RequestDeath(int playerId, string cause)
        {
            SendToHost(MsgType.Death, w => { w.Write(playerId); NetProtocol.WriteString(w, cause); });
        }

        public void BroadcastRevive(int playerId)
        {
            if (IsHost) Broadcast(MsgType.Revive, w => w.Write(playerId));
        }

        public void BroadcastReviveStart(int targetId, int reviverId)
        {
            if (IsHost) Broadcast(MsgType.ReviveStart, w => { w.Write(targetId); w.Write(reviverId); });
        }

        public void BroadcastHidden(int playerId, bool hidden)
        {
            if (IsHost) Broadcast(MsgType.Hidden, w => { w.Write(playerId); w.Write(hidden); });
            else SendToHost(MsgType.Hidden, w => { w.Write(playerId); w.Write(hidden); });
        }

        public void BroadcastChat(string text)
        {
            if (IsHost) Broadcast(MsgType.Chat, w => NetProtocol.WriteString(w, text));
            else SendToHost(MsgType.Chat, w => NetProtocol.WriteString(w, text));
        }

        public void RequestJournalMark(EvidenceType type, int mark)
        {
            SendToHost(MsgType.JournalMark, w => { w.Write((byte)type); w.Write((byte)mark); });
        }

        public void BroadcastJournalMark(EvidenceType type, int mark)
        {
            if (IsHost) Broadcast(MsgType.JournalMark, w => { w.Write((byte)type); w.Write((byte)mark); });
        }

        public void RequestIdentify(string entityId)
        {
            SendToHost(MsgType.Identify, w => NetProtocol.WriteString(w, entityId));
        }

        public void BroadcastIdentify(string entityId)
        {
            if (IsHost) Broadcast(MsgType.Identify, w => NetProtocol.WriteString(w, entityId));
        }

        public void BroadcastExtract(int playerId)
        {
            if (IsHost) Broadcast(MsgType.Extract, w => w.Write(playerId));
            else SendToHost(MsgType.Extract, w => w.Write(playerId));
        }

        // ------------------------------------------------------------------ LAN discovery

        private void StartDiscovery()
        {
            try
            {
                _discovery = new UdpClient();
                _discovery.Client.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, true);
                _discovery.Client.Bind(new IPEndPoint(IPAddress.Any, GameInfo.DiscoveryPort));
                _discovery.EnableBroadcast = true;
            }
            catch (Exception e)
            {
                Debug.LogWarning("[TILL DIE] discovery host unavailable: " + e.Message);
                return;
            }

            _discoveryThread = new Thread(() =>
            {
                IPEndPoint remote = new IPEndPoint(IPAddress.Any, 0);
                while (_running)
                {
                    try
                    {
                        byte[] data = _discovery.Receive(ref remote);
                        string text = Encoding.UTF8.GetString(data);
                        if (!text.StartsWith(NetProtocol.DiscoveryMagic)) continue;
                        string reply = NetProtocol.ResponseMagic + "|" + (PlayerName ?? "Host") + "|" +
                                       (_peers.Count + 1) + "|" + MapId + "|" + PlayerName;
                        byte[] payload = Encoding.UTF8.GetBytes(reply);
                        _discovery.Send(payload, payload.Length, remote);
                    }
                    catch (Exception)
                    {
                        if (!_running) return;
                        Thread.Sleep(120);
                    }
                }
            });
            _discoveryThread.IsBackground = true;
            _discoveryThread.Start();
        }

        /// <summary>Broadcast a discovery probe and collect hosts that answer within the timeout.</summary>
        public void ScanForHosts(float timeoutSeconds)
        {
            DiscoveredHosts.Clear();
            byte[] probe = Encoding.UTF8.GetBytes(NetProtocol.DiscoveryMagic);
            try
            {
                using (UdpClient client = new UdpClient())
                {
                    client.EnableBroadcast = true;
                    client.Client.ReceiveTimeout = (int)(timeoutSeconds * 1000f);
                    client.Send(probe, probe.Length, new IPEndPoint(IPAddress.Broadcast, GameInfo.DiscoveryPort));

                    DateTime deadline = DateTime.UtcNow.AddSeconds(timeoutSeconds);
                    while (DateTime.UtcNow < deadline)
                    {
                        IPEndPoint remote = new IPEndPoint(IPAddress.Any, 0);
                        try
                        {
                            byte[] data = client.Receive(ref remote);
                            string text = Encoding.UTF8.GetString(data);
                            if (!text.StartsWith(NetProtocol.ResponseMagic)) continue;
                            string[] parts = text.Split('|');
                            LanHost host = new LanHost
                            {
                                Address = remote.Address.ToString(),
                                Name = parts.Length > 1 ? parts[1] : "Host",
                                Players = parts.Length > 2 ? ParseInt(parts[2]) : 1,
                                MapName = parts.Length > 3 ? parts[3] : "location",
                                Port = GameInfo.GamePort
                            };
                            _hostsFound.Enqueue(host);
                        }
                        catch (SocketException)
                        {
                            break;
                        }
                    }
                }
            }
            catch (Exception e)
            {
                Status = "scan failed: " + e.Message;
            }
        }

        private static int ParseInt(string text)
        {
            int value;
            return int.TryParse(text, out value) ? value : 1;
        }

        public string LocalAddressHint()
        {
            try
            {
                IPHostEntry entry = Dns.GetHostEntry(Dns.GetHostName());
                for (int i = 0; i < entry.AddressList.Length; i++)
                {
                    if (entry.AddressList[i].AddressFamily == AddressFamily.InterNetwork)
                        return entry.AddressList[i].ToString();
                }
            }
            catch (Exception) { }
            return "127.0.0.1";
        }
    }
}
