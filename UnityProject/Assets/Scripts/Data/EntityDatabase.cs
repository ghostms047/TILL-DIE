using System.Collections.Generic;

namespace TillDie.Data
{
    /// <summary>
    /// The full authored roster. Every entity is registered here exactly once; the list is built
    /// lazily and is immutable afterwards.
    /// </summary>
    public static partial class EntityDatabase
    {
        public const int EntityCount = 18;

        private static List<EntityDefinition> _all;

        public static List<EntityDefinition> All
        {
            get
            {
                if (_all == null) _all = BuildAll();
                return _all;
            }
        }

        private static List<EntityDefinition> BuildAll()
        {
            List<EntityDefinition> list = new List<EntityDefinition>(EntityCount)
            {
                BuildMirrorveil(),
                BuildHushling(),
                BuildCinderMonk(),
                BuildSumpwalker(),
                BuildGreyWarden(),
                BuildTallowman(),
                BuildNinthGuest(),
                BuildKelpwife(),
                BuildLedgerwraith(),
                BuildPaleCourier(),
                BuildIronsmith(),
                BuildVeilchild(),
                BuildSallowChoir(),
                BuildNullTenant(),
                BuildThornwidow(),
                BuildGlassSaint(),
                BuildHollowRegistrar(),
                BuildRedmatron()
            };

            for (int i = 0; i < list.Count; i++)
            {
                if (list[i].Required.Count != 3)
                {
                    UnityEngine.Debug.LogWarning("[TILL DIE] Entity '" + list[i].Id + "' has " +
                                                 list[i].Required.Count + " required evidence types; expected 3.");
                }
            }

            return list;
        }

        public static EntityDefinition ById(string id)
        {
            List<EntityDefinition> list = All;
            for (int i = 0; i < list.Count; i++)
            {
                if (list[i].Id == id) return list[i];
            }
            return list[0];
        }

        public static EntityDefinition Roll(System.Random rng)
        {
            List<EntityDefinition> list = All;
            return list[rng.Next(list.Count)];
        }

        /// <summary>Difficulty filters the roster: Nightmare can pick anything, Easy avoids threat 5.</summary>
        public static EntityDefinition RollForDifficulty(System.Random rng, int difficultyTier)
        {
            List<EntityDefinition> list = All;
            List<EntityDefinition> pool = new List<EntityDefinition>(list.Count);
            for (int i = 0; i < list.Count; i++)
            {
                if (difficultyTier <= 1 && list[i].Threat >= 5) continue;
                if (difficultyTier == 2 && list[i].Threat >= 5 && rng.NextDouble() < 0.6) continue;
                pool.Add(list[i]);
            }
            if (pool.Count == 0) pool = list;
            return pool[rng.Next(pool.Count)];
        }

        /// <summary>Entities whose evidence profile is compatible with a confirmed set. Used by the journal UI.</summary>
        public static List<EntityDefinition> CompatibleWith(HashSet<EvidenceType> confirmed, HashSet<EvidenceType> impossible)
        {
            List<EntityDefinition> result = new List<EntityDefinition>();
            List<EntityDefinition> list = All;
            for (int i = 0; i < list.Count; i++)
            {
                EntityDefinition e = list[i];
                bool ok = true;
                foreach (EvidenceType t in confirmed)
                {
                    if (e.GetPresence(t) == Presence.Absent) { ok = false; break; }
                }
                if (ok)
                {
                    foreach (EvidenceType t in impossible)
                    {
                        if (e.GetPresence(t) != Presence.Absent) { ok = false; break; }
                    }
                }
                if (ok) result.Add(e);
            }
            return result;
        }
    }
}
