using System;
using System.Collections.Generic;
using TillDie.AI;
using TillDie.Data;
using TillDie.Player;
using TillDie.Progression;
using TillDie.Systems;
using TillDie.World;
using UnityEngine;

namespace TillDie.Core
{
    public struct WardPoint
    {
        public Vector3 Position;
        public float Radius;

        public WardPoint(Vector3 position, float radius)
        {
            Position = position;
            Radius = radius;
        }
    }

    /// <summary>
    /// One investigation from arrival to extraction. The host simulates and every client mirrors.
    /// </summary>
    public sealed partial class GameSession
    {
        public bool Active;
        public bool IsServer;
        public bool SinglePlayer;
        public int Seed;
        public System.Random Rng;

        public MapDefinition Map;
        public EntityDefinition Entity;
        public GeneratedWorld World;
        public Transform WorldRoot;
        public NavGrid Nav;
        public GhostController Ghost;

        public Room[] Rooms = new Room[0];
        public Door[] Doors = new Door[0];
        public LightFixture[] Lights = new LightFixture[0];
        public MovableProp[] Props = new MovableProp[0];
        public HidingSpot[] HidingSpots = new HidingSpot[0];
        public BreakerBox Breaker;
        public ExtractionZone Extraction;

        public readonly List<PlayerRig> Players = new List<PlayerRig>();
        public readonly EvidenceSystem Evidence = new EvidenceSystem();
        public readonly JournalSystem Journal = new JournalSystem();
        public readonly ParanormalEventSystem Events = new ParanormalEventSystem();
        public readonly HuntSystem Hunt = new HuntSystem();
        public readonly ObjectiveSystem Objectives = new ObjectiveSystem();
        public readonly List<WardPoint> Wards = new List<WardPoint>();
        public readonly HashSet<int> Cursed = new HashSet<int>();

        public int GhostRoomIndex;
        public Vector3 GhostRoomCenter;
        public bool PowerOn = true;
        public float Elapsed;
        public bool Extracted;
        public bool TeamIdentified;
        public bool IdentificationCorrect;
        public int HuntsSurvived;
        public int Deaths;
        public int LocalPlayerId;
        public string LocalPlayerName = "Investigator";
        public DifficultyTier Difficulty = DifficultyTier.Normal;

        public static List<EquipmentId> Loadout = new List<EquipmentId>
        {
            EquipmentId.FieldMeter,
            EquipmentId.ThermalProbe,
            EquipmentId.SpiritRadio,
            EquipmentId.Camera
        };

        private float[] _roomTemperature = new float[0];
        private float _tick;
        private float _netTimer;
        private float _endTimer = -1f;
        private bool _ending;
        private GameObject _ghostObject;

        public int AliveCount
        {
            get
            {
                int count = 0;
                for (int i = 0; i < Players.Count; i++)
                {
                    if (Players[i] != null && Players[i].IsAlive) count++;
                }
                return count;
            }
        }

        public PlayerRig LocalPlayer
        {
            get
            {
                for (int i = 0; i < Players.Count; i++)
                {
                    if (Players[i] != null && Players[i].IsLocal) return Players[i];
                }
                return null;
            }
        }

        public string EntityName { get { return Entity != null ? Entity.Name : "Unknown"; } }

        // ------------------------------------------------------------------ lifecycle

        public void Begin(string mapId, string entityId, int difficulty, int seed, bool server, string playerName, int localPlayerId)
        {
            Seed = seed;
            Rng = new System.Random(seed);
            IsServer = server;
            LocalPlayerId = localPlayerId;
            LocalPlayerName = playerName;
            Difficulty = (DifficultyTier)Mathf.Clamp(difficulty, 0, 3);
            Active = true;

            Map = MapDatabase.ById(mapId);
            Entity = EntityDatabase.ById(entityId);
            if (Entity == null) Entity = EntityDatabase.All[0];

            Game.Session = this;

            World = MapGenerator.Generate(Map, Entity, seed, null);
            WorldRoot = World.Root;
            Nav = World.Nav;
            Rooms = World.Rooms;
            Doors = World.Doors;
            Lights = World.Lights;
            Props = World.Props;
            HidingSpots = World.HidingSpots;
            Breaker = World.Breaker;
            Extraction = World.Extraction;
            GhostRoomIndex = World.GhostRoomIndex;
            GhostRoomCenter = World.GhostRoomCenter;

            _roomTemperature = new float[Rooms.Length];
            for (int i = 0; i < _roomTemperature.Length; i++) _roomTemperature[i] = 17.5f + (float)Rng.NextDouble() * 3f;

            // The entity exists on every machine. Only the host simulates it; clients mirror it.
            GameObject ghostGo = new GameObject("Entity_" + Entity.Id);
            _ghostObject = ghostGo;
            Ghost = ghostGo.AddComponent<GhostController>();
            if (server)
            {
                Ghost.Initialize(Entity, Nav, World, Rng, GhostRoomIndex);
                Events.Bind(Ghost);
                Hunt.Bind(Ghost);
                Evidence.OnRecorded += OnEvidenceRecorded;
            }
            else
            {
                Ghost.InitializeClient(Entity, World, GhostRoomIndex);
            }

            // Doors start closed, so their tiles must be blocked from the first frame.
            for (int i = 0; i < Doors.Length; i++)
            {
                if (Doors[i] != null) Nav.SetDoorBlocked(Doors[i].Tile.x, Doors[i].Tile.y, true);
            }

            Objectives.Build();

            // Local player plus any already known peers.
            CreatePlayer(localPlayerId, playerName, true, SpawnPointFor(localPlayerId));

            if (server)
            {
                for (int i = 0; i < StartPeers.Count; i++)
                {
                    CreatePlayer(StartPeers[i].Id, StartPeers[i].Name, false, SpawnPointFor(StartPeers[i].Id));
                }
            }

            SetPower(true, false);
            if (Game.Audio != null) Game.Audio.PlayAmbience(Map.Ambience);
            Game.UI?.OnSessionStarted(this);

            Debug.Log("[TILL DIE] Investigation started: " + Map.DisplayName + " / " + Entity.Name + " (seed " + seed + ")");
        }

        public sealed class PeerSpawn
        {
            public int Id;
            public string Name;
        }

        public readonly List<PeerSpawn> StartPeers = new List<PeerSpawn>();

        private Vector3 SpawnPointFor(int playerId)
        {
            Vector3 basePoint = World != null ? World.PlayerSpawn : Vector3.zero;
            float angle = playerId * 1.7f;
            Vector3 offset = new Vector3(Mathf.Cos(angle), 0f, Mathf.Sin(angle)) * (0.9f + playerId * 0.35f);
            Vector3 candidate = basePoint + offset;
            if (Nav != null)
            {
                Vector2Int cell = Nav.ToTile(candidate);
                if (!Nav.IsWalkable(cell)) candidate = Nav.ToWorld(Nav.NearestWalkable(cell));
            }
            return new Vector3(candidate.x, 0.1f, candidate.z);
        }

        public PlayerRig CreatePlayer(int id, string name, bool local, Vector3 position)
        {
            GameObject go = new GameObject("Player_" + id);
            go.transform.position = position;

            PlayerRig rig = go.AddComponent<PlayerRig>();
            rig.Setup(id, name, local, !local);

            rig.Inventory = new PlayerInventory();
            rig.Inventory.Bind(rig);
            rig.Inventory.Build(Loadout);

            rig.Interaction = new InteractionSystem();
            rig.Interaction.Bind(rig);

            rig.Life = new PlayerLife();
            rig.Life.Bind(rig);

            rig.Sanity = new SanitySystem();
            rig.Sanity.Bind(rig);

            Players.Add(rig);
            return rig;
        }

        public PlayerRig FindPlayer(int id)
        {
            for (int i = 0; i < Players.Count; i++)
            {
                if (Players[i] != null && Players[i].PlayerId == id) return Players[i];
            }
            return null;
        }

        public void Stop()
        {
            if (!Active) return;
            Active = false;

            if (Game.Audio != null)
            {
                Game.Audio.StopAmbience();
                Game.Audio.SetSilence(0f);
            }

            for (int i = 0; i < Players.Count; i++)
            {
                if (Players[i] != null) UnityEngine.Object.Destroy(Players[i].gameObject);
            }
            Players.Clear();

            if (_ghostObject != null) UnityEngine.Object.Destroy(_ghostObject);
            _ghostObject = null;
            Ghost = null;

            if (WorldRoot != null) UnityEngine.Object.Destroy(WorldRoot.gameObject);
            WorldRoot = null;

            Events.Cleanup();
            Wards.Clear();
            Cursed.Clear();
            UnhookNetwork();
            if (Game.Net != null) Game.Net.Leave();
        }

        // ------------------------------------------------------------------ tick

        public void Tick(float dt)
        {
            if (!Active) return;

            Elapsed += dt;

            if (IsServer)
            {
                Events.Tick(dt);
                Hunt.Tick(dt);
                TickTemperature(dt);
                TickWards();
            }

            Objectives.Tick(dt);

            _tick += dt;
            if (_tick > 0.25f)
            {
                _tick = 0f;
                Game.UI?.RefreshHud(this);
            }

            if (IsServer)
            {
                _netTimer -= dt;
                if (_netTimer <= 0f)
                {
                    _netTimer = 0.1f;
                    SendNetworkState();
                }

                if (AliveCount == 0 && !_ending)
                {
                    _endTimer += dt;
                    if (_endTimer > 3f) EndContract(false);
                }
                else
                {
                    _endTimer = 0f;
                }

                if (Elapsed > Objectives.TimeLimit && !_ending) EndContract(false);
            }

            if (Input.GetKeyDown(KeyCode.Escape) && Game.UI != null)
            {
                Game.UI.TogglePause();
            }
        }

        private void TickTemperature(float dt)
        {
            for (int i = 0; i < _roomTemperature.Length; i++)
            {
                float target = 18.5f;
                if (i == GhostRoomIndex && Ghost != null) target -= 3f + Ghost.Activity * 8f;
                _roomTemperature[i] = Mathf.Lerp(_roomTemperature[i], target, dt * 0.12f);
            }
        }

        private void TickWards()
        {
            if (Ghost == null || Wards.Count == 0) return;
            for (int i = 0; i < Wards.Count; i++)
            {
                WardPoint ward = Wards[i];
                if (Vector3.Distance(ward.Position, Ghost.transform.position) > ward.Radius) continue;

                if (!Ghost.Definition.Hunt.CanBeWarded) continue;

                Hunt.Soothe(50f);
                if (Ghost.IsHunting) Hunt.Stop();
                Ghost.RaiseActivity(-0.35f);
                Ghost.SetState(GhostState.Retreating);
                Ghost.GoTo(GhostRoomCenter);
                Journal.Note("The ward pushed it back.");
                break;
            }
        }

        // ------------------------------------------------------------------ player events

        public void ReportNoise(Vector3 position, float loudness)
        {
            if (!IsServer || Ghost == null) return;
            Ghost.HearNoise(position, loudness);
        }

        public void OnPlayerDied(PlayerRig player)
        {
            Deaths++;
            Journal.Note(player.DisplayName + " was reached by the entity.");
            if (IsServer && Game.Net != null) Game.Net.BroadcastDeath(player.PlayerId, player.Life.Cause);
            Game.UI?.OnPlayerDied(player);
        }

        public void BeginHunt(PlayerRig target)
        {
            if (Game.Net != null && IsServer) Game.Net.BroadcastHunt(true, target != null ? target.PlayerId : -1);
            Journal.Note("A hunt has begun.");
        }

        public void EndHunt()
        {
            HuntsSurvived++;
            if (Game.Net != null && IsServer) Game.Net.BroadcastHunt(false, -1);
            Journal.Note("The hunt has ended.");
        }

        public void CompleteExtraction()
        {
            if (Extracted || _ending) return;
            Extracted = true;
            if (Game.Net != null) Game.Net.BroadcastExtract(LocalPlayerId);
            EndContract(true);
        }

        // ------------------------------------------------------------------ evidence

        public void SubmitEvidence(EvidenceType type, PlayerRig player)
        {
            if (!Active) return;
            int playerId = player != null ? player.PlayerId : LocalPlayerId;

            if (!IsServer)
            {
                if (Game.Net != null) Game.Net.RequestEvidence(type);
                return;
            }
            if (Evidence.Record(type, playerId, 1f))
            {
                Journal.AutoConfirm(type);
                if (Game.Net != null) Game.Net.BroadcastEvidence(type, playerId);
                Game.Toast("Evidence logged: " + EvidenceCatalog.Name(type));
                if (Game.Audio != null) Game.Audio.PlayUISoft();
            }
        }

        private void OnEvidenceRecorded(EvidenceType type, int playerId)
        {
            Journal.Note(EvidenceCatalog.Name(type) + " confirmed.");
        }

        public void SubmitEvidencePlacement(Equipment.EquipmentItem item)
        {
            if (item == null || item.Definition == null) return;
            Journal.Note(item.Definition.Name + " deployed.");
        }

        // ------------------------------------------------------------------ entity behaviour hooks

        public void SetPower(bool on, bool networked)
        {
            PowerOn = on;
            for (int i = 0; i < Lights.Length; i++)
            {
                if (Lights[i] == null) continue;
                if (on) Lights[i].SetOn(true, false);
                else Lights[i].FailFor(9999f);
            }
            if (Game.Net != null)
            {
                if (networked && IsServer) Game.Net.BroadcastBreaker(on);
            }
            Game.Toast(on ? "Power restored" : "The lights have gone out");
        }

        public void LockDoorsNear(Vector3 position, float radius, bool locked)
        {
            for (int i = 0; i < Doors.Length; i++)
            {
                if (Doors[i] == null) continue;
                if (Vector3.Distance(Doors[i].transform.position, position) > radius) continue;
                Doors[i].SetLocked(locked);
                if (locked) Doors[i].SetOpen(false, false);
                if (Game.Net != null && IsServer)
                {
                    Game.Net.BroadcastDoor(Doors[i].NetId, Doors[i].IsOpen);
                    Game.Net.BroadcastEvent(210, Doors[i].NetId, locked ? 1 : 0);
                }
            }
        }

        public void DrainBatteries(Vector3 center, float radius, float amount)
        {
            for (int i = 0; i < Players.Count; i++)
            {
                PlayerRig p = Players[i];
                if (p == null || p.Inventory == null) continue;
                for (int s = 0; s < p.Inventory.Slots.Length; s++)
                {
                    var item = p.Inventory.Slots[s];
                    if (item == null) continue;
                    if (Vector3.Distance(item.transform.position, center) < radius)
                        item.Battery = Mathf.Max(0f, item.Battery - amount);
                }
                if (p.TorchBattery > 0f && Vector3.Distance(p.transform.position, center) < radius)
                    p.TorchBattery = Mathf.Max(0f, p.TorchBattery - amount * 0.4f);
            }
        }

        public void ThrowProps(Vector3 center, float radius, int count)
        {
            int thrown = 0;
            for (int i = 0; i < Props.Length && thrown < count; i++)
            {
                MovableProp prop = Props[i];
                if (prop == null) continue;
                if (Vector3.Distance(prop.transform.position, center) > radius) continue;
                prop.Displace(new Vector3(Rng.Next(-80, 80) / 100f, 0.2f, Rng.Next(-80, 80) / 100f), true);
                thrown++;
            }
        }

        public void SpawnMarking(Vector3 position, EntityDefinition entity)
        {
            if (entity == null) return;
            if (entity.GetPresence(EvidenceType.Script) == Presence.Absent) return;

            string[] texts = { "TURN BACK", "NINE", "IT SEES", "STAY", "LEAVE HER", "DO NOT DIG", "WE ARE HERE" };
            Marking marking = new Marking
            {
                Position = position + Vector3.up * 0.9f,
                RoomIndex = GhostRoomIndex,
                Text = texts[Rng.Next(texts.Length)],
                EntityId = entity.Id,
                CreatedTime = Time.time
            };
            Events.Markings.Add(marking);

            if (WorldRoot != null)
            {
                GameObject go = new GameObject("Marking");
                go.transform.SetParent(WorldRoot, false);
                go.transform.position = marking.Position + Vector3.forward * 0.4f;
                GameObject text = World.Geo.Box(go.transform, "Scrawl", Vector3.zero,
                    new Vector3(0.7f, 0.25f, 0.02f),
                    MaterialLibrary.Unlit(new Color(0.55f, 0.48f, 0.35f)), false);
                if (text != null) text.transform.rotation = Quaternion.Euler(0f, 0f, 12f);
            }
        }

        public void CursePlayer(PlayerRig player, EntityDefinition entity)
        {
            if (player == null) return;
            Cursed.Add(player.PlayerId);
            Journal.Note(player.DisplayName + " has been named in the writing.");
            Game.Toast("Something wrote your name");
        }

        public void SpawnDecoy(GhostController ghost)
        {
            if (ghost == null || WorldRoot == null) return;
            Vector3 offset = new Vector3(Rng.Next(-7, 7), 0f, Rng.Next(-7, 7));
            Vector3 position = ghost.transform.position + offset;
            GameObject go = new GameObject("Decoy");
            go.transform.SetParent(WorldRoot, false);
            go.transform.position = position;
            GameObject body = GameObject.CreatePrimitive(PrimitiveType.Capsule);
            body.transform.SetParent(go.transform, false);
            body.transform.localPosition = new Vector3(0f, 0.9f, 0f);
            body.transform.localScale = new Vector3(0.5f, 0.85f, 0.5f);
            Renderer r = body.GetComponent<Renderer>();
            if (r != null) r.sharedMaterial = MaterialLibrary.Get(SurfaceKind.Fabric, new Color(0.06f, 0.06f, 0.08f));
            Collider c = body.GetComponent<Collider>();
            if (c != null) UnityEngine.Object.Destroy(c);
            UnityEngine.Object.Destroy(go, 7f);
        }

        public void DestroyWards(Vector3 center, float radius)
        {
            for (int i = Wards.Count - 1; i >= 0; i--)
            {
                if (Vector3.Distance(Wards[i].Position, center) <= radius) Wards.RemoveAt(i);
            }
            Journal.Note("The wards were torn away.");
        }

        public void AddWard(WardPoint ward) { Wards.Add(ward); }

        public void RemoveWardNear(Vector3 position)
        {
            for (int i = Wards.Count - 1; i >= 0; i--)
            {
                if (Vector3.Distance(Wards[i].Position, position) < 1.2f) Wards.RemoveAt(i);
            }
        }

        public void HeatRoom(int roomIndex, float amount)
        {
            if (roomIndex < 0 || roomIndex >= _roomTemperature.Length) return;
            _roomTemperature[roomIndex] += amount;
        }

        public void ChillRoom(int roomIndex, float amount)
        {
            if (roomIndex < 0 || roomIndex >= _roomTemperature.Length) return;
            _roomTemperature[roomIndex] -= amount;
        }

        public float RoomTemperature(int roomIndex)
        {
            if (_roomTemperature.Length == 0) return 18f;
            if (roomIndex < 0 || roomIndex >= _roomTemperature.Length) return _roomTemperature[0];
            return _roomTemperature[roomIndex];
        }

        // ------------------------------------------------------------------ targeting helpers

        public PlayerRig NearestAlivePlayer(Vector3 position)
        {
            PlayerRig best = null;
            float bestDistance = float.MaxValue;
            for (int i = 0; i < Players.Count; i++)
            {
                PlayerRig p = Players[i];
                if (p == null || !p.IsAlive) continue;
                float d = Vector3.Distance(p.transform.position, position);
                if (d < bestDistance) { bestDistance = d; best = p; }
            }
            return best;
        }

        public PlayerRig RandomAlivePlayer()
        {
            List<PlayerRig> alive = new List<PlayerRig>();
            for (int i = 0; i < Players.Count; i++)
            {
                if (Players[i] != null && Players[i].IsAlive) alive.Add(Players[i]);
            }
            if (alive.Count == 0) return null;
            return alive[Rng.Next(alive.Count)];
        }

        public PlayerRig LoudestPlayer()
        {
            PlayerRig best = null;
            float bestNoise = 0.2f;
            for (int i = 0; i < Players.Count; i++)
            {
                PlayerRig p = Players[i];
                if (p == null || !p.IsAlive) continue;
                if (p.NoiseLevel > bestNoise) { bestNoise = p.NoiseLevel; best = p; }
            }
            return best;
        }

        public PlayerRig MostIsolatedPlayer()
        {
            PlayerRig best = null;
            float bestScore = -1f;
            for (int i = 0; i < Players.Count; i++)
            {
                PlayerRig p = Players[i];
                if (p == null || !p.IsAlive) continue;
                float nearest = 999f;
                for (int j = 0; j < Players.Count; j++)
                {
                    PlayerRig other = Players[j];
                    if (other == null || other == p || !other.IsAlive) continue;
                    nearest = Mathf.Min(nearest, Vector3.Distance(p.transform.position, other.transform.position));
                }
                if (nearest > bestScore) { bestScore = nearest; best = p; }
            }
            return best;
        }

        public bool HasIsolatedPlayer(float radius)
        {
            PlayerRig p = MostIsolatedPlayer();
            if (p == null) return false;
            if (Players.Count == 1) return true;
            return Vector3.Distance(p.transform.position, NearestOther(p)) > radius;
        }

        private Vector3 NearestOther(PlayerRig player)
        {
            Vector3 best = player.transform.position;
            float distance = float.MaxValue;
            for (int i = 0; i < Players.Count; i++)
            {
                PlayerRig other = Players[i];
                if (other == null || other == player || !other.IsAlive) continue;
                float d = Vector3.Distance(other.transform.position, player.transform.position);
                if (d < distance) { distance = d; best = other.transform.position; }
            }
            return best;
        }

        /// <summary>Weighted by isolation, sanity, cursing and proximity — different entities feel different here.</summary>
        public PlayerRig PickHuntTarget()
        {
            if (Players.Count == 0 || Ghost == null) return null;
            PlayerRig best = null;
            float bestScore = -1f;

            for (int i = 0; i < Players.Count; i++)
            {
                PlayerRig p = Players[i];
                if (p == null || !p.IsAlive) continue;

                float nearestOther = Players.Count > 1 ? Vector3.Distance(p.transform.position, NearestOther(p)) : 20f;
                float isolation = Mathf.Clamp01(nearestOther / 14f);
                float insanity = 1f - Mathf.Clamp01(p.Sanity != null ? p.Sanity.Value / 100f : 0f);
                float curse = Cursed.Contains(p.PlayerId) ? 1f : 0f;
                float proximity = Mathf.Clamp01(1f - Vector3.Distance(p.transform.position, Ghost.transform.position) / 24f);

                float score = isolation * Ghost.Traits.PrefersIsolated
                              + insanity * 0.35f
                              + curse * 0.8f
                              + proximity * (1f - Ghost.Traits.PrefersIsolated) * 0.6f
                              + (float)Rng.NextDouble() * 0.25f;

                if (score > bestScore) { bestScore = score; best = p; }
            }
            return best;
        }

        public Vector3 GhostSpawnPoint()
        {
            return GhostRoomCenter;
        }

        public void OnIdentified(string entityId)
        {
            TeamIdentified = true;
            IdentificationCorrect = Entity != null && Entity.Id == entityId;
            Journal.Note(IdentificationCorrect
                ? "The team named it correctly."
                : "The team named the wrong entity.");
            if (IsServer && Game.Net != null) Game.Net.BroadcastIdentify(entityId);
        }

        // ------------------------------------------------------------------ end of contract

        private void EndContract(bool extracted)
        {
            if (_ending) return;
            _ending = true;
            if (Game.Net != null && Game.Net.IsHost) Game.Net.BroadcastEvent(200, extracted ? 1 : 0, 0);

            Journal.Note(extracted ? "The team extracted." : "The contract was lost.");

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

            int money = ProgressionSystem.ApplyContract(result);

            if (Game.Audio != null) Game.Audio.StopAmbience();
            Game.UI?.ShowResults(this, result, money);

            Active = false;
            if (Game.Net != null && Game.Net.IsHost) Game.Net.Leave();
        }

        public void ForceFinish(bool extracted)
        {
            EndContract(extracted);
        }
    }
}
