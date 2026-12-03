using TillDie.Data;
using TillDie.Net;
using TillDie.Player;
using TillDie.Progression;
using TillDie.Systems;
using UnityEngine;

namespace TillDie.Core
{
    public sealed partial class GameSession
    {
        private float _stateSendTimer;

        /// <summary>
        /// Creates the session and wires every network message the host or client needs. Called by the
        /// menu after hosting or after a successful JoinAccept.
        /// </summary>
        public static GameSession Create(string mapId, string entityId, int difficulty, int seed, bool server,
            string playerName, int localPlayerId)
        {
            GameSession session = new GameSession();
            session.HookNetwork();
            session.Begin(mapId, entityId, difficulty, seed, server, playerName, localPlayerId);
            Game.Session = session;
            return session;
        }

        private void HookNetwork()
        {
            NetTransport net = Game.Net;
            if (net == null) return;

            net.PlayerStateReceived += OnPlayerState;
            net.DoorReceived += OnDoorState;
            net.LightReceived += OnLightState;
            net.EvidenceReceived += OnRemoteEvidence;
            net.HuntReceived += OnRemoteHunt;
            net.GhostReceived += OnRemoteGhost;
            net.PropReceived += OnRemoteProp;
            net.DeathReceived += OnRemoteDeath;
            net.ReviveReceived += OnRemoteRevive;
            net.ReviveStartReceived += OnRemoteReviveStart;
            net.BreakerReceived += OnRemoteBreaker;
            net.HiddenReceived += OnRemoteHidden;
            net.JournalMarkReceived += OnRemoteJournalMark;
            net.IdentifyReceived += OnRemoteIdentify;
            net.PeerJoined += OnPeerJoined;
            net.PeerLeft += OnPeerLeft;
            net.WorldEventReceived += OnWorldEvent;
        }

        private void UnhookNetwork()
        {
            NetTransport net = Game.Net;
            if (net == null) return;

            net.PlayerStateReceived -= OnPlayerState;
            net.DoorReceived -= OnDoorState;
            net.LightReceived -= OnLightState;
            net.EvidenceReceived -= OnRemoteEvidence;
            net.HuntReceived -= OnRemoteHunt;
            net.GhostReceived -= OnRemoteGhost;
            net.PropReceived -= OnRemoteProp;
            net.DeathReceived -= OnRemoteDeath;
            net.ReviveReceived -= OnRemoteRevive;
            net.ReviveStartReceived -= OnRemoteReviveStart;
            net.BreakerReceived -= OnRemoteBreaker;
            net.HiddenReceived -= OnRemoteHidden;
            net.JournalMarkReceived -= OnRemoteJournalMark;
            net.IdentifyReceived -= OnRemoteIdentify;
            net.PeerJoined -= OnPeerJoined;
            net.PeerLeft -= OnPeerLeft;
            net.WorldEventReceived -= OnWorldEvent;
        }

        private void SendNetworkState()
        {
            if (Game.Net == null || !Game.Net.Active) return;
            PlayerRig local = LocalPlayer;
            if (local == null) return;

            _stateSendTimer += 0.1f;
            if (_stateSendTimer < 0.1f) return;
            _stateSendTimer = 0f;

            PlayerNet state = new PlayerNet
            {
                Id = local.PlayerId,
                Name = local.DisplayName,
                Position = local.transform.position,
                Yaw = local.Yaw,
                Pitch = local.Pitch,
                Sanity = local.Sanity != null ? local.Sanity.Value : 100f,
                Crouching = local.IsCrouching,
                Sprinting = local.IsSprinting,
                Alive = local.IsAlive,
                Hidden = local.IsHidden,
                Held = local.Inventory != null ? local.Inventory.ActiveSlot : -1
            };
            Game.Net.SendPlayerState(state);

            if (IsServer && Ghost != null)
            {
                Game.Net.BroadcastGhost(Ghost.transform.position, Ghost.transform.eulerAngles.y,
                    (int)Ghost.State, Ghost.IsManifesting, Ghost.Activity);
            }
        }

        // ------------------------------------------------------------------ received

        private void OnPlayerState(PlayerNet state)
        {
            PlayerRig rig = FindPlayer(state.Id);
            if (rig == null)
            {
                if (state.Id == LocalPlayerId) return;
                rig = CreatePlayer(state.Id, state.Name, false, state.Position);
                Game.UI?.OnPeerJoined(state.Name);
            }
            if (rig.IsLocal) return;

            rig.SetRemoteState(state.Position, state.Yaw, state.Alive);
            if (rig.Sanity != null) rig.Sanity.Value = state.Sanity;
            rig.IsCrouching = state.Crouching;
        }

        private void OnDoorState(int netId, bool open)
        {
            if (netId < 0 || netId >= Doors.Length || Doors[netId] == null) return;
            Doors[netId].SetOpen(open, true);
        }

        private void OnLightState(int netId, bool on)
        {
            if (netId < 0 || netId >= Lights.Length || Lights[netId] == null) return;
            Lights[netId].SetOn(on, false);
        }

        private void OnRemoteEvidence(EvidenceType type, int playerId)
        {
            if (IsServer) return; // host already applied it
            if (Evidence.Record(type, playerId, 1f))
            {
                Journal.AutoConfirm(type);
                Game.Toast("Evidence logged: " + EvidenceCatalog.Name(type));
            }
        }

        private void OnRemoteHunt(bool active, int targetId)
        {
            Hunt.Active = active;
            if (active)
            {
                Journal.Note("A hunt has begun.");
                if (Game.Audio != null) Game.Audio.PlayHuntStart();
            }
            else
            {
                Journal.Note("The hunt has ended.");
                if (Game.Audio != null) Game.Audio.PlayHuntEnd();
            }
        }

        private void OnRemoteGhost(Vector3 position, float yaw, int state, bool manifesting, float activity)
        {
            if (Ghost == null || IsServer) return;
            Ghost.ApplyRemoteState(position, yaw, state, manifesting, activity);
        }

        private void OnRemoteProp(int netId, Vector3 position)
        {
            if (netId < 0 || netId >= Props.Length || Props[netId] == null) return;
            Props[netId].transform.position = position;
        }

        private void OnRemoteDeath(int playerId, string cause)
        {
            PlayerRig rig = FindPlayer(playerId);
            if (rig == null || rig.Life == null || rig.Life.Dead) return;
            rig.Life.Die(cause, false);
        }

        private void OnRemoteRevive(int playerId)
        {
            PlayerRig rig = FindPlayer(playerId);
            if (rig != null && rig.Life != null) rig.Life.Revive(false);
        }

        private void OnRemoteReviveStart(int targetId, int reviverId)
        {
            PlayerRig target = FindPlayer(targetId);
            PlayerRig reviver = FindPlayer(reviverId);
            if (target != null && target.Life != null)
            {
                target.Life.BeingRevived = true;
                target.Life.Reviver = reviver;
            }
        }

        private void OnRemoteBreaker(bool on)
        {
            SetPower(on, false);
        }

        private void OnRemoteHidden(int playerId, bool hidden)
        {
            PlayerRig rig = FindPlayer(playerId);
            if (rig == null || rig.IsLocal) return;
            rig.IsHidden = hidden;
            if (rig.Controller != null) rig.Controller.enabled = !hidden;
        }

        private void OnRemoteJournalMark(EvidenceType type, int mark)
        {
            Journal.Marks[type] = (EvidenceMark)mark;
        }

        private void OnRemoteIdentify(string entityId)
        {
            TeamIdentified = true;
            IdentificationCorrect = Entity != null && Entity.Id == entityId;
            Journal.SubmittedEntityId = entityId;
            Journal.SubmittedEntityName = EntityDatabase.ById(entityId).Name;
            Journal.Correct = IdentificationCorrect;
            Game.Toast("The team has identified the entity");
        }

        private void OnPeerJoined(int playerId, string name)
        {
            if (FindPlayer(playerId) != null) return;
            CreatePlayer(playerId, name, false, SpawnPointFor(playerId));
            Game.Toast(name + " joined the investigation");
        }

        private void OnPeerLeft(int playerId)
        {
            PlayerRig rig = FindPlayer(playerId);
            if (rig == null) return;
            Players.Remove(rig);
            if (rig.gameObject != null) UnityEngine.Object.Destroy(rig.gameObject);
            Game.Toast("A teammate disconnected");
        }

        private void OnWorldEvent(byte kind, int a, int b)
        {
            if (IsServer) return;
            if (kind == 200)
            {
                // Host announced the end of the contract.
                ClientFinish(a == 1);
            }
            else if (kind == 210)
            {
                // Door seal state.
                if (a >= 0 && a < Doors.Length && Doors[a] != null) Doors[a].SetLocked(b == 1);
            }
        }

        private void ClientFinish(bool extracted)
        {
            if (!Active) return;
            Active = false;
            Extracted = extracted;
            ContractResult result = new ContractResult(
                extracted,
                TeamIdentified && IdentificationCorrect,
                Evidence.Count,
                3,
                Deaths,
                Elapsed,
                Objectives.OptionalTimedComplete,
                !Objectives.OptionalNoDeaths,
                Difficulty);
            if (Game.Audio != null) Game.Audio.StopAmbience();
            Game.UI?.ShowResults(this, result, 0);
        }
    }
}
