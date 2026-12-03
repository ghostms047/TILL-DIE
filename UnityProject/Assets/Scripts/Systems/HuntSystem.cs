using TillDie.AI;
using TillDie.Core;
using TillDie.Player;
using UnityEngine;

namespace TillDie.Systems
{
    /// <summary>
    /// Decides when the entity is allowed to hunt, for how long, and under which entity-specific
    /// precondition. Hunts are not on a metronome: pressure builds from activity, proximity and
    /// confirmed evidence, then a personality-weighted roll decides.
    /// </summary>
    public sealed class HuntSystem
    {
        public bool Active;
        public float HuntTimeLeft;
        public float Cooldown;
        public float Grace;
        public int HuntCount;
        public float TimeSinceHunt;
        public PlayerRig CurrentTarget;

        private GhostController _ghost;
        private float _rollTimer;
        private float _durationRoll;

        public void Bind(GhostController ghost)
        {
            _ghost = ghost;
            DifficultySettings diff = DifficultySettings.Current;
            Grace = Mathf.Lerp(65f, 32f, 1f / Mathf.Max(1f, diff.HuntFrequency)) / Mathf.Max(0.5f, diff.HuntFrequency);
            Cooldown = 20f;
        }

        public int SecondsUntilPossible
        {
            get { return Mathf.Max(0, Mathf.CeilToInt(Mathf.Max(Grace, Cooldown))); }
        }

        public void Tick(float dt)
        {
            if (Game.Session == null || _ghost == null) return;

            if (Active)
            {
                HuntTimeLeft -= dt;
                if (_ghost != null && _ghost.CurrentTarget != null && _ghost.CurrentTarget.IsAlive)
                {
                    CurrentTarget = _ghost.CurrentTarget;
                }
                if (HuntTimeLeft <= 0f) Stop();
                return;
            }

            TimeSinceHunt += dt;
            if (Grace > 0f) Grace -= dt;
            if (Cooldown > 0f) Cooldown -= dt;
            if (Grace > 0f) return;

            _rollTimer -= dt;
            if (_rollTimer > 0f) return;
            _rollTimer = 1f;

            if (!CanStart()) return;

            float chancePerSecond = _ghost.Traits.HuntTendency * 0.055f * DifficultySettings.Current.HuntFrequency;
            chancePerSecond *= Mathf.Lerp(0.4f, 1.9f, _ghost.Activity);
            if (Random.value < chancePerSecond) Start();
        }

        private bool CanStart()
        {
            if (_ghost == null || Game.Session == null) return false;
            if (_ghost.Activity < 0.42f) return false;
            if (Game.Session.AliveCount == 0) return false;
            if (Game.Session.Evidence != null && Game.Session.Evidence.Count >= 3 && Game.Session.TeamIdentified) return false;

            // --- entity-specific hunt preconditions -------------------------------------
            switch (_ghost.Definition.Id)
            {
                case "ninthguest":
                    // The mimic only commits when somebody has wandered off.
                    return Game.Session.HasIsolatedPlayer(9f);

                case "redmatron":
                    // The matron waits until the team is confident before hunting them.
                    return Game.Session.Evidence != null && Game.Session.Evidence.Count >= 3;

                case "sumpwalker":
                    // The drowned custodian never leaves its wing to start a hunt.
                    return _ghost.RoomIndex == _ghost.HomeRoomIndex;

                case "glasssaint":
                    // It will not begin while it is being watched.
                    return !_ghost.IsObserved();

                case "hushling":
                    // Noise is the trigger; quiet teams are safe for longer.
                    return Game.Session.LoudestPlayer() != null;
            }

            return true;
        }

        public void Start()
        {
            if (Active || _ghost == null || Game.Session == null) return;

            Active = true;
            HuntCount++;
            TimeSinceHunt = 0f;
            _durationRoll = _ghost.Definition.Hunt.HuntDuration * Random.Range(0.85f, 1.15f);
            HuntTimeLeft = _durationRoll;
            CurrentTarget = Game.Session.PickHuntTarget();
            _ghost.SetTarget(CurrentTarget);
            Cooldown = _ghost.Definition.Hunt.HuntCooldown / Mathf.Max(0.5f, DifficultySettings.Current.HuntFrequency);
            Grace = 0f;

            Game.Session.BeginHunt(CurrentTarget);
            if (Game.Audio != null) Game.Audio.PlayHuntStart();
            Game.Toast("The entity is hunting");
        }

        public void Stop()
        {
            if (!Active) return;
            Active = false;
            HuntTimeLeft = 0f;
            CurrentTarget = null;
            Cooldown = Mathf.Max(Cooldown, _ghost != null ? _ghost.Definition.Hunt.HuntCooldown * 0.6f : 45f);
            Game.Session.EndHunt();
            if (Game.Audio != null) Game.Audio.PlayHuntEnd();
        }

        /// <summary>Called when the team does something that should calm the entity down.</summary>
        public void Soothe(float seconds)
        {
            if (Active) HuntTimeLeft = Mathf.Min(HuntTimeLeft, 2f);
            Cooldown = Mathf.Max(Cooldown, seconds);
        }
    }
}
