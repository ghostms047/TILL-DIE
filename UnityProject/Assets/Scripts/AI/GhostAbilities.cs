using TillDie.Core;
using TillDie.Data;
using TillDie.Player;
using UnityEngine;

namespace TillDie.AI
{
    /// <summary>
    /// One ability per entity, fired on its own cadence. Every branch changes the simulation: it moves
    /// the ghost, blinds equipment, drains batteries, locks doors, marks players or kills the lights.
    /// </summary>
    public sealed class GhostAbilities
    {
        private GhostController _ghost;
        private float _cooldown = 8f;

        public void Bind(GhostController ghost)
        {
            _ghost = ghost;
            _cooldown = 6f + Random.Range(0f, 6f);
        }

        public void Tick(float dt)
        {
            if (_ghost == null || Game.Session == null || _ghost.Definition == null) return;

            _cooldown -= dt;
            if (_cooldown > 0f) return;

            float baseCooldown = Mathf.Lerp(26f, 11f, _ghost.Traits.InteractionRate);
            if (_ghost.IsHunting) baseCooldown *= 0.55f;
            _cooldown = baseCooldown * Random.Range(0.8f, 1.25f);

            // A dormant entity does not use abilities at all.
            if (_ghost.State == GhostState.Dormant) return;
            if (_ghost.Definition.Ability == AbilityKind.None) return;

            Execute(_ghost.Definition.Ability);
        }

        private void Execute(AbilityKind ability)
        {
            GameSession session = Game.Session;
            PlayerRig target = _ghost.Target;

            switch (ability)
            {
                case AbilityKind.MirrorStep:
                {
                    PlayerRig subject = target != null ? target : session.RandomAlivePlayer();
                    if (subject == null) return;
                    Vector3 behind = subject.transform.position - subject.transform.forward * 2.4f;
                    _ghost.TeleportNear(behind, 4f);
                    _ghost.ManifestBriefly(2.4f);
                    _ghost.RaiseActivity(0.10f);
                    break;
                }

                case AbilityKind.Silence:
                {
                    _ghost.SilenceTimer = 8f;
                    if (Game.Audio != null) Game.Audio.SetSilence(2.5f);
                    _ghost.ManifestBriefly(1.4f);
                    break;
                }

                case AbilityKind.HeatDrain:
                {
                    session.DrainBatteries(_ghost.transform.position, 9f, 7f);
                    session.HeatRoom(_ghost.RoomIndex, 5.5f);
                    if (Game.Audio != null) Game.Audio.PlayElectrical(_ghost.transform.position);
                    break;
                }

                case AbilityKind.NoiseTrack:
                {
                    PlayerRig loudest = session.LoudestPlayer();
                    if (loudest != null)
                    {
                        _ghost.SetTarget(loudest);
                        _ghost.SetState(GhostState.Investigating);
                        _ghost.GoTo(loudest.transform.position);
                    }
                    break;
                }

                case AbilityKind.LockDown:
                {
                    session.LockDoorsNear(_ghost.transform.position, 16f, true);
                    session.SetPower(session.PowerOn, true);
                    break;
                }

                case AbilityKind.WaxMark:
                {
                    session.SpawnMarking(_ghost.transform.position, _ghost.Definition);
                    _ghost.RaiseActivity(0.06f);
                    break;
                }

                case AbilityKind.VoiceMimic:
                {
                    PlayerRig victim = session.MostIsolatedPlayer();
                    if (victim == null) victim = target;
                    if (victim == null) return;
                    if (Game.Audio != null)
                    {
                        Vector3 away = victim.transform.position + victim.transform.forward * 6f;
                        Game.Audio.PlayMimicVoice(away, "callout");
                    }
                    // The mimic always arrives from a different room than the voice.
                    _ghost.GoTo(victim.transform.position);
                    break;
                }

                case AbilityKind.Drown:
                {
                    PlayerRig nearest = session.NearestAlivePlayer(_ghost.transform.position);
                    if (nearest != null && nearest.Sanity != null &&
                        Vector3.Distance(nearest.transform.position, _ghost.transform.position) < 7f)
                    {
                        nearest.Sanity.Add(-6f);
                        nearest.Shake(0.012f);
                        if (Game.Audio != null) Game.Audio.PlayDrown(nearest.EyePosition);
                    }
                    break;
                }

                case AbilityKind.ScriptCurse:
                {
                    PlayerRig victim = target != null ? target : session.RandomAlivePlayer();
                    if (victim == null) return;
                    session.CursePlayer(victim, _ghost.Definition);
                    session.SpawnMarking(_ghost.transform.position, _ghost.Definition);
                    break;
                }

                case AbilityKind.Blink:
                {
                    Vector3 jump = _ghost.RandomWalkablePointFar(10f, 22f);
                    _ghost.TeleportTo(jump);
                    _ghost.ManifestBriefly(1.2f);
                    break;
                }

                case AbilityKind.MetalRush:
                {
                    _ghost.SpeedBonus = Mathf.Min(1.4f, _ghost.SpeedBonus + 0.12f);
                    session.ThrowProps(_ghost.transform.position, 5f, 2);
                    if (Game.Audio != null) Game.Audio.PlayMetalImpact(_ghost.transform.position);
                    break;
                }

                case AbilityKind.TwinSplit:
                {
                    session.SpawnDecoy(_ghost);
                    _ghost.ManifestBriefly(3.5f);
                    break;
                }

                case AbilityKind.ChoirEcho:
                {
                    if (Game.Audio != null) Game.Audio.PlayChoir(_ghost.transform.position);
                    _ghost.ManifestBriefly(2.6f);
                    break;
                }

                case AbilityKind.Blackout:
                {
                    session.SetPower(false, true);
                    break;
                }

                case AbilityKind.CeilingDash:
                {
                    PlayerRig victim = target != null ? target : session.NearestAlivePlayer(_ghost.transform.position);
                    if (victim == null) return;
                    Vector3 above = victim.transform.position + victim.transform.forward * 1.8f;
                    _ghost.TeleportTo(above);
                    _ghost.ManifestBriefly(1.8f);
                    break;
                }

                case AbilityKind.Freeze:
                {
                    // The freeze is passive: the controller refuses to move while observed.
                    if (!_ghost.IsObserved()) _ghost.TeleportNear(_ghost.transform.position, 9f);
                    break;
                }

                case AbilityKind.WardBreak:
                {
                    session.DestroyWards(_ghost.transform.position, 14f);
                    session.SetPower(false, true);
                    session.LockDoorsNear(_ghost.transform.position, 20f, true);
                    break;
                }
            }
        }
    }
}
