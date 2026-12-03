using System.Collections.Generic;
using TillDie.Core;
using TillDie.Data;
using TillDie.Player;
using TillDie.World;
using UnityEngine;

namespace TillDie.AI
{
    public enum GhostState
    {
        Dormant = 0,
        Roaming = 1,
        Investigating = 2,
        Watching = 3,
        Interacting = 4,
        Manifesting = 5,
        Disturbing = 6,
        Chasing = 7,
        Hunting = 8,
        Searching = 9,
        Retreating = 10,
        SwitchingTarget = 11,
        Returning = 12
    }

    /// <summary>
    /// Host-authoritative ghost brain. Behaviour is a real state machine driven by distance, noise,
    /// light, sanity, hiding, equipment use, time and the entity's rolled personality. Every state has
    /// a different movement pattern, so a player can identify an entity by how it behaves.
    /// </summary>
    public sealed class GhostController : MonoBehaviour
    {
        public EntityDefinition Definition;
        public GhostTraits Traits;
        public GhostState State = GhostState.Dormant;
        public PlayerRig Target;
        public int RoomIndex;
        public int HomeRoomIndex;
        public float Activity;
        public bool IsManifesting;
        public bool IsHunting;
        public float SilenceTimer;
        public float SpeedBonus;
        public float LastInteractionTime = -99f;
        public GhostAbilities Abilities;
        public GhostVisuals Visuals;

        private NavGrid _nav;
        private GeneratedWorld _world;
        private System.Random _rng;
        private List<Vector2Int> _path;
        private int _pathIndex;
        private Vector3 _goal;
        private bool _hasGoal;
        private float _stateTimer;
        private float _thinkTimer;
        private float _manifestTimer;
        private float _activityTarget = 0.2f;
        private float _huntPressure;
        private float _lastKillTime = -99f;
        private float _attackCooldown;
        private Vector3 _remoteGoal;
        private bool _remoteManifesting;
        private float _remoteActivity;

        public PlayerRig CurrentTarget { get { return Target; } }
        public bool IsAggressive { get { return Traits != null && Traits.Aggression > 0.6f; } }

        public void Initialize(EntityDefinition definition, NavGrid nav, GeneratedWorld world, System.Random rng, int homeRoom)
        {
            Definition = definition;
            _nav = nav;
            _world = world;
            _rng = rng;
            Traits = GhostTraits.Roll(definition, rng);
            HomeRoomIndex = homeRoom;
            RoomIndex = homeRoom;

            Visuals = gameObject.AddComponent<GhostVisuals>();
            Visuals.Build(definition);
            Visuals.ForceHide();

            Abilities = new GhostAbilities();
            Abilities.Bind(this);

            Vector3 home = world != null && world.GhostRoomCenter != Vector3.zero
                ? world.GhostRoomCenter
                : transform.position;
            transform.position = new Vector3(home.x, 0f, home.z);

            SetState(GhostState.Dormant);
            _stateTimer = 6f + (float)rng.NextDouble() * 12f;
            Activity = 0.15f;

            Debug.Log("[TILL DIE] Entity is " + definition.Name + " | " + Traits.DebugSummary());
        }

        /// <summary>Client-side entity: same body, no simulation. State arrives over the network.</summary>
        public void InitializeClient(EntityDefinition definition, GeneratedWorld world, int homeRoom)
        {
            Definition = definition;
            _world = world;
            HomeRoomIndex = homeRoom;
            RoomIndex = homeRoom;
            Traits = GhostTraits.Roll(definition, new System.Random(7));

            Visuals = gameObject.AddComponent<GhostVisuals>();
            Visuals.Build(definition);
            Visuals.ForceHide();

            Vector3 home = world != null && world.GhostRoomCenter != Vector3.zero
                ? world.GhostRoomCenter
                : transform.position;
            transform.position = new Vector3(home.x, 0f, home.z);
            _remoteGoal = transform.position;
            Activity = 0.2f;
        }

        // ------------------------------------------------------------------ public control

        public void SetState(GhostState state)
        {
            if (State == state) return;
            State = state;
            _stateTimer = 0f;
            _thinkTimer = 0f;

            if (state == GhostState.Roaming || state == GhostState.Investigating || state == GhostState.Searching)
            {
                if (!_hasGoal) PickRoamGoal();
            }
            if (state != GhostState.Hunting && state != GhostState.Chasing && state != GhostState.Manifesting)
            {
                if (Visuals != null) Visuals.ForceHide();
                IsManifesting = false;
            }
        }

        public void SetTarget(PlayerRig player) { Target = player; }

        public void RaiseActivity(float amount)
        {
            Activity = Mathf.Clamp01(Activity + amount);
            _activityTarget = Mathf.Clamp01(_activityTarget + amount * 0.7f);
        }

        public void NoticeEquipment()
        {
            RaiseActivity(0.12f);
            if (Target == null) Target = Game.Session != null ? Game.Session.NearestAlivePlayer(transform.position) : null;
            if (Definition != null && Definition.Hunt.ReactsToEquipment && _rng.NextDouble() < 0.5)
            {
                SetState(GhostState.Investigating);
                if (Target != null) GoTo(Target.transform.position);
            }
        }

        public void ForceManifestation(float seconds)
        {
            ManifestBriefly(seconds);
            RaiseActivity(0.3f);
        }

        public void ManifestBriefly(float seconds)
        {
            if (Visuals != null) Visuals.Manifest(seconds);
            IsManifesting = true;
            _manifestTimer = seconds;
        }

        public void TeleportTo(Vector3 position)
        {
            Vector2Int cell = _nav != null ? _nav.ToTile(position) : Vector2Int.zero;
            Vector3 world = _nav != null ? _nav.ToWorld(_nav.NearestWalkable(cell)) : position;
            transform.position = new Vector3(world.x, 0f, world.z);
            _path = null;
        }

        public void TeleportNear(Vector3 position, float radius)
        {
            if (_nav == null) return;
            Vector2Int centre = _nav.ToTile(position);
            for (int i = 0; i < 24; i++)
            {
                int dx = _rng.Next(-Mathf.RoundToInt(radius), Mathf.RoundToInt(radius) + 1);
                int dy = _rng.Next(-Mathf.RoundToInt(radius), Mathf.RoundToInt(radius) + 1);
                Vector2Int candidate = new Vector2Int(centre.x + dx, centre.y + dy);
                if (!_nav.IsWalkable(candidate)) continue;
                transform.position = _nav.ToWorld(candidate);
                _path = null;
                return;
            }
        }

        public Vector3 RandomWalkablePointFar(float minDistance, float maxDistance)
        {
            if (_nav == null) return transform.position;
            for (int i = 0; i < 40; i++)
            {
                Vector2Int cell = new Vector2Int(_rng.Next(0, _nav.Width), _rng.Next(0, _nav.Height));
                if (!_nav.IsWalkable(cell)) continue;
                Vector3 world = _nav.ToWorld(cell);
                float d = Vector3.Distance(world, transform.position);
                if (d < minDistance || d > maxDistance) continue;
                return world;
            }
            return _nav.ToWorld(new Vector2Int(_nav.Width / 2, _nav.Height / 2));
        }

        public void GoTo(Vector3 worldPosition)
        {
            if (_nav == null) return;
            _goal = new Vector3(worldPosition.x, 0f, worldPosition.z);
            _hasGoal = true;
            _path = new List<Vector2Int>(_nav.FindPath(_nav.ToTile(transform.position), _nav.ToTile(_goal)));
            _pathIndex = 0;
            if (_path == null || _path.Count == 0)
            {
                _hasGoal = false;
            }
        }

        public bool IsObserved()
        {
            if (Game.Session == null) return false;
            Camera cam = Camera.main;
            if (cam == null) return false;
            Vector3 eye = cam.transform.position;
            Vector3 toGhost = (transform.position + Vector3.up * 1.2f) - eye;
            float distance = toGhost.magnitude;
            if (distance > 22f) return false;
            float angle = Vector3.Angle(cam.transform.forward, toGhost);
            if (angle > 42f) return false;
            int mask = ~(1 << 8);
            return !Physics.Linecast(eye, transform.position + Vector3.up * 1.2f, mask, QueryTriggerInteraction.Ignore);
        }

        /// <summary>Client-side mirror of host-authoritative ghost state.</summary>
        public void ApplyRemoteState(Vector3 position, float yaw, int state, bool manifesting, float activity)
        {
            _remoteGoal = position;
            _remoteManifesting = manifesting;
            _remoteActivity = activity;
            State = (GhostState)state;
            IsHunting = State == GhostState.Hunting;
            transform.rotation = Quaternion.Euler(0f, yaw, 0f);
            if (Visuals != null)
            {
                if (manifesting) Visuals.Manifest(0.5f);
                else Visuals.ForceHide();
            }
        }

        private void UpdateRemoteAuthority()
        {
            transform.position = Vector3.Lerp(transform.position, _remoteGoal,
                Mathf.Clamp01(Time.deltaTime * 6f));
            if (_remoteManifesting && Visuals != null) Visuals.Manifest(0.5f);
            Activity = Mathf.Lerp(Activity, _remoteActivity, Time.deltaTime * 2f);
        }

        public bool IsVisibleTo(PlayerRig player)
        {
            if (player == null || Visuals == null) return false;
            if (!Visuals.Visible) return false;
            Vector3 eye = player.EyePosition;
            Vector3 toGhost = (transform.position + Vector3.up * 1.2f) - eye;
            if (toGhost.magnitude > 20f) return false;
            if (Vector3.Angle(player.LookDirection, toGhost) > 55f) return false;
            int mask = ~(1 << 8);
            return !Physics.Linecast(eye, transform.position + Vector3.up * 1.2f, mask, QueryTriggerInteraction.Ignore);
        }

        // ------------------------------------------------------------------ main loop

        private void Update()
        {
            if (Game.Session == null || Definition == null) return;

            // Clients do not simulate the entity: the host owns its behaviour and streams the result.
            if (!Game.Session.IsServer)
            {
                UpdateRemoteAuthority();
                return;
            }

            float dt = Time.deltaTime;

            if (SilenceTimer > 0f) SilenceTimer -= dt;
            if (_attackCooldown > 0f) _attackCooldown -= dt;
            if (_manifestTimer > 0f)
            {
                _manifestTimer -= dt;
                if (_manifestTimer <= 0f)
                {
                    IsManifesting = false;
                    if (Visuals != null) Visuals.ForceHide();
                }
            }

            UpdateActivity(dt);

            _thinkTimer -= dt;
            if (_thinkTimer <= 0f)
            {
                _thinkTimer = 0.28f;
                Think();
            }

            UpdateRoom();
            UpdateMovement(dt);
            Abilities.Tick(dt);

            if (IsHunting) TickHunt(dt);
            else TickAmbientTension(dt);
        }

        private void UpdateActivity(float dt)
        {
            float nearby = 0f;
            if (Game.Session != null)
            {
                var players = Game.Session.Players;
                for (int i = 0; i < players.Count; i++)
                {
                    PlayerRig p = players[i];
                    if (p == null || !p.IsAlive) continue;
                    float d = Vector3.Distance(p.transform.position, transform.position);
                    if (d < 12f) nearby += (12f - d) / 12f;
                }
            }

            float target = 0.12f + nearby * 0.36f + Traits.Aggression * 0.18f;
            if (IsHunting) target = 1f;
            else if (IsManifesting) target += 0.2f;

            _activityTarget = Mathf.Lerp(_activityTarget, Mathf.Clamp01(target), dt * 0.35f);
            Activity = Mathf.Lerp(Activity, _activityTarget, dt * 0.5f);
        }

        private void UpdateRoom()
        {
            if (Game.Session == null || Game.Session.Rooms == null) return;
            Vector2Int cell = _nav != null ? _nav.ToTile(transform.position) : Vector2Int.zero;
            for (int i = 0; i < Game.Session.Rooms.Length; i++)
            {
                if (Game.Session.Rooms[i].Bounds.Contains(cell)) { RoomIndex = i; return; }
            }
        }

        private void Think()
        {
            GameSession session = Game.Session;
            if (session == null) return;

            bool huntActive = session.Hunt != null && session.Hunt.Active;
            if (huntActive && !IsHunting)
            {
                EnterHunt();
                return;
            }
            if (!huntActive && IsHunting)
            {
                ExitHunt();
                return;
            }

            if (IsHunting)
            {
                ThinkHunt();
                return;
            }

            _stateTimer += 0.28f;

            // Freeze-type entities simply stop while watched.
            if (Definition.Ability == AbilityKind.Freeze && State != GhostState.Dormant && IsObserved())
            {
                if (State != GhostState.Watching) SetState(GhostState.Watching);
                return;
            }

            switch (State)
            {
                case GhostState.Dormant:
                    if (PlayerNearby(9f) || _stateTimer > 20f - Traits.Curiosity * 12f) SetState(GhostState.Roaming);
                    break;

                case GhostState.Roaming:
                    if (PlayerNearby(6f) && _rng.NextDouble() < 0.5)
                    {
                        SetTarget(session.NearestAlivePlayer(transform.position));
                        SetState(GhostState.Watching);
                    }
                    else if (!_hasGoal || ReachedGoal())
                    {
                        float roll = (float)_rng.NextDouble();
                        if (roll < 0.28f * Traits.InteractionRate) SetState(GhostState.Interacting);
                        else if (roll < 0.42f * Traits.Visibility) { SetState(GhostState.Manifesting); ManifestBriefly(4f + Traits.Visibility * 3f); }
                        else if (roll < 0.52f) SetState(GhostState.Disturbing);
                        else if (roll < 0.58f && session.Events != null) { session.Events.TriggerAmbient(RoomIndex); PickRoamGoal(); }
                        else PickRoamGoal();
                    }
                    break;

                case GhostState.Investigating:
                    if (ReachedGoal() || _stateTimer > 12f)
                    {
                        if (_rng.NextDouble() < 0.45) SetState(GhostState.Interacting);
                        else { SetState(GhostState.Roaming); PickRoamGoal(); }
                    }
                    break;

                case GhostState.Watching:
                {
                    PlayerRig nearest = session.NearestAlivePlayer(transform.position);
                    SetTarget(nearest);
                    if (nearest != null)
                    {
                        float distance = Vector3.Distance(nearest.transform.position, transform.position);
                        if (distance > 13f) { GoTo(nearest.transform.position); }
                        Vector3 look = nearest.transform.position - transform.position;
                        look.y = 0f;
                        if (look.sqrMagnitude > 0.01f)
                            transform.rotation = Quaternion.Slerp(transform.rotation, Quaternion.LookRotation(look), 0.25f);
                        nearest.Sanity.Add(-0.35f * 0.28f);
                    }
                    if (_stateTimer > 6f + Traits.Patience * 6f)
                    {
                        if (_rng.NextDouble() < 0.3 + Traits.Aggression * 0.4) { SetState(GhostState.Manifesting); ManifestBriefly(2.5f); }
                        else SetState(GhostState.Roaming);
                    }
                    break;
                }

                case GhostState.Interacting:
                    if (_stateTimer < 0.4f && session.Events != null) session.Events.TriggerInteraction(this);
                    LastInteractionTime = Time.time;
                    if (_stateTimer > 2.4f)
                    {
                        if (_rng.NextDouble() < 0.35 + Traits.Aggression * 0.3) { SetState(GhostState.Manifesting); ManifestBriefly(3f); }
                        else { SetState(GhostState.Roaming); PickRoamGoal(); }
                    }
                    break;

                case GhostState.Manifesting:
                    if (IsManifesting && _rng.NextDouble() < 0.02) RaiseActivity(0.02f);
                    if (_stateTimer > 4.5f)
                    {
                        SetState(GhostState.Roaming);
                        PickRoamGoal();
                    }
                    break;

                case GhostState.Disturbing:
                    if (_stateTimer < 1.2f && session.Events != null) session.Events.TriggerDisturbance(this);
                    if (_stateTimer > 3.5f) { SetState(GhostState.Roaming); PickRoamGoal(); }
                    break;

                case GhostState.Chasing:
                    TickChase();
                    break;

                case GhostState.SwitchingTarget:
                    if (_stateTimer > 0.6f)
                    {
                        SetTarget(session.PickHuntTarget());
                        SetState(GhostState.Chasing);
                    }
                    break;

                case GhostState.Retreating:
                case GhostState.Returning:
                    if (!_hasGoal) GoTo(_world != null ? _world.GhostRoomCenter : transform.position);
                    if (ReachedGoal() || _stateTimer > 16f) SetState(GhostState.Roaming);
                    break;
            }
        }

        private void PickRoamGoal()
        {
            GameSession session = Game.Session;
            if (session == null || _nav == null) return;

            bool stayHome = Traits.Territoriality > 0.65f && _rng.NextDouble() < Traits.Territoriality;
            Vector3 point;
            if (stayHome && session.Rooms != null && RoomIndex < session.Rooms.Length && session.Rooms[RoomIndex].Cells.Count > 0)
            {
                Room room = session.Rooms[RoomIndex];
                Vector2Int cell = room.Cells[_rng.Next(room.Cells.Count)];
                point = _nav.ToWorld(cell);
            }
            else if (_world != null && _world.GhostAnchors != null && _world.GhostAnchors.Length > 0 && _rng.NextDouble() < 0.4)
            {
                point = _world.GhostAnchors[_rng.Next(_world.GhostAnchors.Length)];
            }
            else
            {
                point = RandomWalkablePointFar(3f, 26f);
            }

            GoTo(point);
        }

        private bool ReachedGoal()
        {
            if (!_hasGoal) return true;
            Vector3 flat = _goal - transform.position;
            flat.y = 0f;
            return flat.magnitude < 0.7f;
        }

        private void UpdateMovement(float dt)
        {
            if (_nav == null) return;

            float speed;
            switch (State)
            {
                case GhostState.Hunting: speed = Traits.HuntSpeed(Definition, DifficultySettings.Current.GhostSpeed); break;
                case GhostState.Chasing: speed = Traits.RoamSpeed(Definition, 1f) * 1.35f; break;
                case GhostState.Watching: speed = Traits.RoamSpeed(Definition, 1f) * 0.8f; break;
                case GhostState.Dormant: speed = 0f; break;
                case GhostState.Searching: speed = Traits.HuntSpeed(Definition, 1f) * 0.75f; break;
                default: speed = Traits.RoamSpeed(Definition, 1f); break;
            }

            speed *= 1f + SpeedBonus;
            if (Definition.Ability == AbilityKind.CeilingDash && IsHunting) speed *= 1.15f;

            if (State == GhostState.Freeze && IsObserved()) speed = 0f;
            if (Definition.Ability == AbilityKind.Freeze && IsObserved()) speed = 0f;

            if (speed <= 0f || !_hasGoal || _path == null) return;

            if (_pathIndex >= _path.Count) { _hasGoal = false; _path = null; return; }

            Vector3 waypoint = _nav.ToWorld(_path[_pathIndex]);
            Vector3 delta = waypoint - transform.position;
            delta.y = 0f;
            float step = speed * dt;

            if (delta.magnitude <= step)
            {
                transform.position = new Vector3(waypoint.x, 0f, waypoint.z);
                _pathIndex++;
                if (_pathIndex >= _path.Count) { _hasGoal = false; _path = null; }
                return;
            }

            Vector3 move = delta.normalized * step;
            transform.position += new Vector3(move.x, 0f, move.z);
            transform.rotation = Quaternion.Slerp(transform.rotation, Quaternion.LookRotation(delta.normalized), dt * 7f);
        }

        // ------------------------------------------------------------------ hunts

        private void EnterHunt()
        {
            IsHunting = true;
            _huntPressure = 1f;
            SpeedBonus = 0f;
            SetTarget(Game.Session != null ? Game.Session.PickHuntTarget() : null);
            SetState(GhostState.Hunting);
            if (Definition.Hunt.LocksDoors && Game.Session != null)
            {
                Game.Session.LockDoorsNear(transform.position, 40f, true);
            }
            if (Definition.Hunt.FailsLights && Game.Session != null)
            {
                Game.Session.SetPower(false, true);
            }
            if (Game.Audio != null) Game.Audio.PlayHuntStart();
            ManifestBriefly(2f);
        }

        private void ExitHunt()
        {
            IsHunting = false;
            SpeedBonus = 0f;
            if (Game.Session != null) Game.Session.LockDoorsNear(transform.position, 60f, false);
            if (Visuals != null) Visuals.ForceHide();
            IsManifesting = false;
            SetState(GhostState.Returning);
            if (Game.Audio != null) Game.Audio.PlayHuntEnd();
        }

        private void ThinkHunt()
        {
            GameSession session = Game.Session;
            if (session == null) return;

            if (Definition.Hunt.SwitchesTarget && _rng.NextDouble() < 0.18)
            {
                SetState(GhostState.SwitchingTarget);
                return;
            }

            PlayerRig target = Target;
            if (target == null || !target.IsAlive || target.IsHidden)
            {
                target = session.PickHuntTarget();
                SetTarget(target);
            }

            if (target == null)
            {
                SetState(GhostState.Searching);
                if (!_hasGoal) GoTo(session.GhostSpawnPoint());
                return;
            }

            if (target.IsHidden)
            {
                SetState(GhostState.Searching);
                if (Definition.Hunt.ChecksHidingSpots && target.HideSpot != null)
                {
                    GoTo(target.HideSpot.transform.position);
                    target.HideSpot.LastCheckTime = Time.time;
                }
                else
                {
                    GoTo(target.transform.position);
                }
                return;
            }

            SetState(GhostState.Hunting);
            // Slow, wandering searches for low-intelligence entities; direct pursuit for hunters.
            if (Traits.Intelligence > 0.55f || Definition.Hunt.SeesThroughWalls)
            {
                GoTo(target.transform.position);
            }
            else if (!_hasGoal || ReachedGoal())
            {
                Vector3 jitter = target.transform.position + new Vector3(
                    (float)(_rng.NextDouble() - 0.5) * 5f, 0f, (float)(_rng.NextDouble() - 0.5) * 5f);
                GoTo(jitter);
            }
        }

        private void TickHunt(float dt)
        {
            GameSession session = Game.Session;
            if (session == null) return;

            var players = session.Players;
            for (int i = 0; i < players.Count; i++)
            {
                PlayerRig p = players[i];
                if (p == null || !p.IsAlive) continue;

                float distance = Vector3.Distance(p.transform.position, transform.position);
                if (IsManifesting && distance < 13f) p.Sanity.Add(-0.6f * dt);

                if (p.IsHidden)
                {
                    if (Definition.Hunt.ChecksHidingSpots && distance < 1.4f && _attackCooldown <= 0f)
                    {
                        _attackCooldown = 1.2f;
                        p.ExitHiding();
                        p.Life.Die(Definition.Name, true);
                    }
                    continue;
                }

                if (distance < 1.25f && _attackCooldown <= 0f && Time.time - _lastKillTime > 0.6f)
                {
                    _attackCooldown = 1.5f;
                    _lastKillTime = Time.time;
                    p.Life.Die(Definition.Name, true);
                }
            }
        }

        private void TickChase()
        {
            GameSession session = Game.Session;
            if (session == null) return;
            PlayerRig target = Target;
            if (target == null || !target.IsAlive) { SetState(GhostState.Roaming); PickRoamGoal(); return; }

            if (!_hasGoal || ReachedGoal()) GoTo(target.transform.position);
            float distance = Vector3.Distance(target.transform.position, transform.position);
            if (distance < 1.6f)
            {
                target.Sanity.Add(-9f);
                target.Shake(0.02f);
                if (Game.Audio != null) Game.Audio.PlayGhostScream(target.EyePosition);
                SetState(GhostState.Retreating);
                GoTo(_world != null ? _world.GhostRoomCenter : transform.position);
            }
            if (_stateTimer > 10f) SetState(GhostState.Returning);
        }

        private void TickAmbientTension(float dt)
        {
            // Standing in the same room as an active entity slowly erodes sanity even when it is hidden.
            if (Activity < 0.35f || Game.Session == null) return;
            var players = Game.Session.Players;
            for (int i = 0; i < players.Count; i++)
            {
                PlayerRig p = players[i];
                if (p == null || !p.IsAlive) continue;
                if (Vector3.Distance(p.transform.position, transform.position) < 8f)
                {
                    p.Sanity.Add(-0.25f * dt * Activity);
                }
            }
        }

        private bool PlayerNearby(float radius)
        {
            if (Game.Session == null) return false;
            var players = Game.Session.Players;
            for (int i = 0; i < players.Count; i++)
            {
                PlayerRig p = players[i];
                if (p == null || !p.IsAlive) continue;
                if (Vector3.Distance(p.transform.position, transform.position) < radius) return true;
            }
            return false;
        }

        /// <summary>Called by the session when a player makes noise. Loud players pull the entity in.</summary>
        public void HearNoise(Vector3 position, float loudness)
        {
            if (Definition == null || loudness <= 0.12f) return;
            float distance = Vector3.Distance(position, transform.position);
            if (distance > Definition.Hunt.HearingRadius * 1.6f) return;
            if (State == GhostState.Dormant && loudness > 0.5f) SetState(GhostState.Investigating);
            if (State == GhostState.Roaming && _rng.NextDouble() < Traits.Curiosity * 0.6 + loudness * 0.3)
            {
                SetState(GhostState.Investigating);
            }
            if (State == GhostState.Investigating) GoTo(position);
            RaiseActivity(0.03f);
        }
    }
}
