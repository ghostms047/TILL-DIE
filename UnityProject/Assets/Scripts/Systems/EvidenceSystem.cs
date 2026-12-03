using System;
using System.Collections.Generic;
using TillDie.AI;
using TillDie.Core;
using TillDie.Data;
using UnityEngine;

namespace TillDie.Systems
{
    /// <summary>
    /// Records confirmed evidence for the session. The host owns the truth; clients receive the result.
    /// </summary>
    public sealed class EvidenceSystem
    {
        public readonly HashSet<EvidenceType> Confirmed = new HashSet<EvidenceType>();
        public readonly Dictionary<EvidenceType, int> FoundBy = new Dictionary<EvidenceType, int>();

        public event Action<EvidenceType, int> OnRecorded;

        public bool Has(EvidenceType type) { return Confirmed.Contains(type); }

        public int Count { get { return Confirmed.Count; } }

        public void Reset()
        {
            Confirmed.Clear();
            FoundBy.Clear();
        }

        public bool Record(EvidenceType type, int playerId, float strength)
        {
            if (Confirmed.Contains(type)) return false;
            Confirmed.Add(type);
            FoundBy[type] = playerId;
            if (OnRecorded != null) OnRecorded(type, playerId);
            return true;
        }
    }

    /// <summary>
    /// The single source of truth for "is this evidence actually present right now". Every detector in
    /// the game asks this, so an entity's authored evidence profile is enforced by the simulation
    /// rather than by a description in the journal.
    /// </summary>
    public static class EvidenceProbe
    {
        private static readonly System.Random Rng = new System.Random(1337);

        /// <summary>Returns 0..1 strength, or a negative value when there is nothing to find.</summary>
        public static float Evaluate(GhostController ghost, EvidenceType type, Vector3 origin, float maxDistance, float clarity)
        {
            if (ghost == null || Game.Session == null) return -1f;

            Presence presence = ghost.Definition.GetPresence(type);
            if (presence == Presence.Absent) return -1f;

            float distance = Vector3.Distance(origin, ghost.transform.position);
            if (distance > maxDistance) return -1f;

            float near = Mathf.InverseLerp(maxDistance, 1.2f, distance);
            float strength = Mathf.Clamp01(0.35f + near * 0.65f) * clarity;

            switch (presence)
            {
                case Presence.Guaranteed:
                    // Present whenever the entity is in the area and not dormant.
                    return ghost.Activity > 0.12f ? strength : -1f;

                case Presence.Conditional:
                    // Requires the entity to actually be doing something: interacting, manifesting or hunting.
                    if (ghost.IsHunting || ghost.IsManifesting) return strength;
                    if (ghost.Activity > 0.55f && ghost.State != GhostState.Dormant && ghost.State != GhostState.Roaming)
                        return strength * 0.9f;
                    return -1f;

                case Presence.Behaviour:
                    // Only while the entity is performing its signature state.
                    if (ghost.State == GhostState.Interacting || ghost.State == GhostState.Disturbing ||
                        ghost.State == GhostState.Manifesting || ghost.IsHunting)
                        return strength;
                    return -1f;

                case Presence.Rare:
                    if (ghost.IsHunting) return strength * 0.8f;
                    return Rng.NextDouble() < 0.16 * clarity ? strength * 0.7f : -1f;

                case Presence.Hidden:
                    // Suppressed until the observer is compromised: low sanity, or a hunt is running.
                    if (ghost.IsHunting) return strength * 0.85f;
                    Player.PlayerRig local = Player.PlayerRig.Local;
                    if (local != null && local.Sanity != null && local.Sanity.Value < 45f) return strength * 0.75f;
                    return -1f;
            }

            return -1f;
        }

        public static float EvaluateAtGhostRoom(GhostController ghost, EvidenceType type, float clarity)
        {
            if (ghost == null) return -1f;
            return Evaluate(ghost, type, ghost.transform.position, 3f, clarity);
        }

        /// <summary>Entities react to being scanned: a photographed or measured entity becomes annoyed.</summary>
        public static void NotifyScanned(GhostController ghost, EvidenceType type)
        {
            if (ghost == null) return;
            switch (type)
            {
                case EvidenceType.Visual:
                case EvidenceType.Digital:
                    if (ghost.Definition.Ability == AbilityKind.WaxMark) ghost.RaiseActivity(0.25f);
                    break;
                case EvidenceType.Ultraviolet:
                case EvidenceType.Electromagnetic:
                    ghost.NoticeEquipment();
                    break;
                case EvidenceType.Radio:
                    ghost.RaiseActivity(0.12f);
                    break;
            }
        }
    }
}
