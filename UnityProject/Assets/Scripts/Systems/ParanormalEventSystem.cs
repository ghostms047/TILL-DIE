using System.Collections.Generic;
using TillDie.AI;
using TillDie.Core;
using TillDie.Data;
using TillDie.Player;
using TillDie.World;
using UnityEngine;

namespace TillDie.Systems
{
    public sealed class Marking
    {
        public Vector3 Position;
        public int RoomIndex;
        public string Text;
        public string EntityId;
        public bool Erased;
        public float CreatedTime;
    }

    /// <summary>
    /// Every unexplained sound, moved prop and dead lamp comes from here. Events are weighted by the
    /// entity's authored EventBias, so a Hushling produces whispers and a Null Tenant produces
    /// electrical faults, and players can use that to narrow the entity down.
    /// </summary>
    public sealed class ParanormalEventSystem
    {
        public readonly List<Marking> Markings = new List<Marking>();

        public float LastReactionTime = -99f;
        public Vector3 LastReactionPosition;
        public float InterferenceUntil;
        public float LastEventTime = -99f;
        public int TotalEvents;

        private GhostController _ghost;
        private float _tickTimer;
        private float _eventTimer = 18f;
        private readonly List<FakeFigure> _fakes = new List<FakeFigure>();

        private sealed class FakeFigure
        {
            public GameObject Object;
            public float ExpireTime;
        }

        public void Bind(GhostController ghost)
        {
            _ghost = ghost;
        }

        public void Tick(float dt)
        {
            if (Game.Session == null || _ghost == null) return;

            for (int i = _fakes.Count - 1; i >= 0; i--)
            {
                if (Time.time > _fakes[i].ExpireTime || _fakes[i].Object == null)
                {
                    if (_fakes[i].Object != null) Object.Destroy(_fakes[i].Object);
                    _fakes.RemoveAt(i);
                }
            }

            _tickTimer -= dt;
            if (_tickTimer > 0f) return;
            _tickTimer = 1f;

            float bias = _ghost.Definition.Events.Ambient;
            float interval = Mathf.Lerp(30f, 11f, _ghost.Activity) / Mathf.Max(0.2f, bias);
            interval *= 1f / Mathf.Max(0.5f, DifficultySettings.Current.HuntFrequency);

            _eventTimer -= 1f;
            if (_eventTimer <= 0f)
            {
                _eventTimer = interval * Random.Range(0.7f, 1.4f);
                TriggerAmbient(_ghost.RoomIndex);
            }
        }

        // ------------------------------------------------------------------ triggered events

        public void TriggerAmbient(int roomIndex)
        {
            if (Game.Session == null || _ghost == null) return;

            EventBias bias = _ghost.Definition.Events;
            float total = bias.Audio + bias.Electrical + bias.Movement + bias.Manifest + bias.Aggressive + 2f;
            float roll = Random.value * total;

            if (roll < bias.Audio) WhisperEvent(roomIndex);
            else if (roll < bias.Audio + bias.Electrical) ElectricalEvent(roomIndex);
            else if (roll < bias.Audio + bias.Electrical + bias.Movement) MovementEvent(roomIndex);
            else if (roll < bias.Audio + bias.Electrical + bias.Movement + bias.Manifest) ShadowEvent(roomIndex);
            else if (roll < total - 2f) FootstepEvent(roomIndex);
            else TemperatureEvent(roomIndex);

            TotalEvents++;
            LastEventTime = Time.time;
        }

        public void TriggerInteraction(GhostController ghost)
        {
            if (Game.Session == null) return;
            int room = ghost.RoomIndex;
            switch (Random.Range(0, 4))
            {
                case 0: MovementEvent(room); break;
                case 1: ElectricalEvent(room); break;
                case 2: TelekinesisEvent(room); break;
                default: WhisperEvent(room); break;
            }
            TotalEvents++;
            LastEventTime = Time.time;
            ghost.RaiseActivity(0.04f);
        }

        public void TriggerDisturbance(GhostController ghost)
        {
            int room = ghost.RoomIndex;
            ElectricalEvent(room);
            MovementEvent(room);
            WhisperEvent(room);
            if (Random.value < 0.4f) ShadowEvent(room);
            TotalEvents += 3;
            LastEventTime = Time.time;
        }

        public void RequestHallucination(PlayerRig player)
        {
            if (player == null || Game.Session == null) return;
            // Hallucinations are player-specific: a fake figure behind them, or a burst of static.
            if (Random.value < 0.55f)
            {
                SpawnFakeFigure(player.transform.position - player.transform.forward * 4f + Vector3.up * 0.05f, 1.8f);
            }
            else if (Game.Audio != null)
            {
                Game.Audio.PlayWhisper(player.EyePosition, 0.9f);
            }
        }

        public void NotifyDoorToggled(Door door, bool open)
        {
            LastReactionTime = Time.time;
            LastReactionPosition = door.transform.position;
        }

        public void NotifyPropMoved(MovableProp prop)
        {
            LastReactionTime = Time.time;
            LastReactionPosition = prop.transform.position;
        }

        public bool HasMarkingNear(Vector3 position, float radius)
        {
            for (int i = 0; i < Markings.Count; i++)
            {
                if (Markings[i].Erased) continue;
                if (Vector3.Distance(Markings[i].Position, position) < radius) return true;
            }
            return false;
        }

        public Marking NearestMarking(Vector3 position, float radius)
        {
            Marking best = null;
            float bestDistance = radius;
            for (int i = 0; i < Markings.Count; i++)
            {
                if (Markings[i].Erased) continue;
                float d = Vector3.Distance(Markings[i].Position, position);
                if (d < bestDistance)
                {
                    bestDistance = d;
                    best = Markings[i];
                }
            }
            return best;
        }

        public void EraseNearestMarking(Vector3 position, float radius)
        {
            Marking m = NearestMarking(position, radius);
            if (m != null) m.Erased = true;
        }

        // ------------------------------------------------------------------ individual events

        private void WhisperEvent(int roomIndex)
        {
            Vector3 pos = RoomPoint(roomIndex);
            if (Game.Audio != null) Game.Audio.PlayWhisper(pos, 0.8f);
            MarkReaction(pos);
        }

        private void FootstepEvent(int roomIndex)
        {
            Vector3 pos = RoomPoint(roomIndex);
            if (Game.Audio != null) Game.Audio.PlayDistantFootsteps(pos);
            MarkReaction(pos);
        }

        private void MovementEvent(int roomIndex)
        {
            if (Game.Session == null) return;
            Door[] doors = Game.Session.Doors;
            if (doors != null && doors.Length > 0)
            {
                List<Door> near = new List<Door>();
                Vector3 centre = RoomPoint(roomIndex);
                for (int i = 0; i < doors.Length; i++)
                {
                    if (doors[i] == null || doors[i].Locked) continue;
                    if (Vector3.Distance(doors[i].transform.position, centre) < 14f) near.Add(doors[i]);
                }
                if (near.Count > 0)
                {
                    Door door = near[Random.Range(0, near.Count)];
                    if (Game.Session.IsServer)
                    {
                        door.SetOpen(!door.IsOpen, false);
                        if (Game.Net != null) Game.Net.BroadcastDoor(door.NetId, door.IsOpen);
                    }
                    MarkReaction(door.transform.position);
                    return;
                }
            }
            TelekinesisEvent(roomIndex);
        }

        private void TelekinesisEvent(int roomIndex)
        {
            if (Game.Session == null) return;
            MovableProp[] props = Game.Session.Props;
            if (props == null || props.Length == 0) return;
            Vector3 centre = RoomPoint(roomIndex);
            List<MovableProp> candidates = new List<MovableProp>();
            for (int i = 0; i < props.Length; i++)
            {
                if (props[i] == null) continue;
                if (Vector3.Distance(props[i].transform.position, centre) < 12f) candidates.Add(props[i]);
            }
            if (candidates.Count == 0) return;

            MovableProp prop = candidates[Random.Range(0, candidates.Count)];
            Vector3 push = new Vector3(Random.Range(-0.6f, 0.6f), 0.15f, Random.Range(-0.6f, 0.6f));
            if (Game.Session.IsServer)
            {
                prop.Displace(push, true);
                if (Game.Net != null) Game.Net.BroadcastProp(prop.NetId, prop.transform.position);
            }
            MarkReaction(prop.transform.position);
        }

        private void ElectricalEvent(int roomIndex)
        {
            if (Game.Session == null) return;
            LightFixture[] lights = Game.Session.Lights;
            if (lights == null || lights.Length == 0) return;

            Vector3 centre = RoomPoint(roomIndex);
            int affected = 0;
            for (int i = 0; i < lights.Length; i++)
            {
                if (lights[i] == null) continue;
                if (Vector3.Distance(lights[i].transform.position, centre) > 11f) continue;
                if (Random.value < 0.6f)
                {
                    if (Random.value < 0.4f)
                    {
                        lights[i].FailFor(3.5f);
                        if (Game.Net != null && Game.Session.IsServer) Game.Net.BroadcastLight(lights[i].NetId, false);
                    }
                    else lights[i].Flicker(2.5f);
                    affected++;
                    MarkReaction(lights[i].transform.position);
                }
            }
            if (affected == 0 && Game.Audio != null) Game.Audio.PlayElectrical(centre);
        }

        private void TemperatureEvent(int roomIndex)
        {
            if (Game.Session == null) return;
            if (Random.value < 0.5f) Game.Session.ChillRoom(roomIndex, 7f);
            else Game.Session.HeatRoom(roomIndex, 6f);
            MarkReaction(RoomPoint(roomIndex));
        }

        private void ShadowEvent(int roomIndex)
        {
            Vector3 pos = RoomPoint(roomIndex);
            if (Game.Audio != null) Game.Audio.PlayShadowRush(pos);
            SpawnFakeFigure(pos, 1.6f);
            MarkReaction(pos);
        }

        private void SpawnFakeFigure(Vector3 position, float duration)
        {
            Transform root = Game.Session != null ? Game.Session.WorldRoot : null;
            GameObject go = new GameObject("ShadowFigure");
            go.transform.SetParent(root, false);
            go.transform.position = position;

            GameObject body = GameObject.CreatePrimitive(PrimitiveType.Capsule);
            body.transform.SetParent(go.transform, false);
            body.transform.localPosition = new Vector3(0f, 0.9f, 0f);
            body.transform.localScale = new Vector3(0.45f, 0.9f, 0.45f);
            Renderer r = body.GetComponent<Renderer>();
            if (r != null) r.sharedMaterial = MaterialLibrary.Get(SurfaceKind.Fabric, new Color(0.02f, 0.02f, 0.03f));
            Collider c = body.GetComponent<Collider>();
            if (c != null) Object.Destroy(c);

            FakeFigure fake = new FakeFigure { Object = go, ExpireTime = Time.time + duration };
            _fakes.Add(fake);
        }

        private void MarkReaction(Vector3 position)
        {
            LastReactionTime = Time.time;
            LastReactionPosition = position;
        }

        public void ForceInterference(float seconds)
        {
            InterferenceUntil = Time.time + seconds;
        }

        public bool Interfering { get { return Time.time < InterferenceUntil; } }

        private static Vector3 RoomPoint(int roomIndex)
        {
            if (Game.Session != null && Game.Session.Rooms != null && Game.Session.Rooms.Length > 0)
            {
                if (roomIndex < 0 || roomIndex >= Game.Session.Rooms.Length) roomIndex = 0;
                return Game.Session.Rooms[roomIndex].Center;
            }
            return Vector3.zero;
        }

        public void Cleanup()
        {
            for (int i = 0; i < _fakes.Count; i++)
            {
                if (_fakes[i].Object != null) Object.Destroy(_fakes[i].Object);
            }
            _fakes.Clear();
            Markings.Clear();
        }
    }
}
