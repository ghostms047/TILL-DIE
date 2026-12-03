using TillDie.Data;
using UnityEngine;

namespace TillDie.AI
{
    /// <summary>
    /// The values rolled at the start of an investigation. Two contracts against the same entity are
    /// different because these are re-rolled every time: aggression, curiosity, speed, patience and
    /// preferred victim all move inside the entity's authored range.
    /// </summary>
    public sealed class GhostTraits
    {
        public float Aggression;
        public float Curiosity;
        public float Mobility;
        public float Territoriality;
        public float Intelligence;
        public float Patience;
        public float Visibility;
        public float InteractionRate;
        public float HuntTendency;
        public float PrefersIsolated;

        public static GhostTraits Roll(EntityDefinition def, System.Random rng)
        {
            PersonalityProfile p = def.Personality;
            return new GhostTraits
            {
                Aggression = p.Aggression.Roll(rng),
                Curiosity = p.Curiosity.Roll(rng),
                Mobility = p.Mobility.Roll(rng),
                Territoriality = p.Territoriality.Roll(rng),
                Intelligence = p.Intelligence.Roll(rng),
                Patience = p.Patience.Roll(rng),
                Visibility = p.Visibility.Roll(rng),
                InteractionRate = p.InteractionRate.Roll(rng),
                HuntTendency = p.HuntTendency.Roll(rng),
                PrefersIsolated = p.PrefersIsolated.Roll(rng)
            };
        }

        public float RoamSpeed(EntityDefinition def, float difficultyMultiplier)
        {
            return def.Hunt.RoamSpeed * Mathf.Lerp(0.8f, 1.25f, Mobility) * difficultyMultiplier;
        }

        public float HuntSpeed(EntityDefinition def, float difficultyMultiplier)
        {
            return def.Hunt.HuntSpeed * Mathf.Lerp(0.85f, 1.18f, Mobility) * difficultyMultiplier;
        }

        public string DebugSummary()
        {
            return string.Format("AGG {0:0.00} CUR {1:0.00} MOB {2:0.00} TER {3:0.00} INT {4:0.00} PAT {5:0.00} VIS {6:0.00} IRA {7:0.00} HUN {8:0.00} ISO {9:0.00}",
                Aggression, Curiosity, Mobility, Territoriality, Intelligence, Patience, Visibility, InteractionRate, HuntTendency, PrefersIsolated);
        }
    }
}
