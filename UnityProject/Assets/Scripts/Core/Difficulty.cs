using UnityEngine;

namespace TillDie.Core
{
    public enum DifficultyTier
    {
        Easy = 0,
        Normal = 1,
        Hard = 2,
        Nightmare = 3
    }

    /// <summary>
    /// Difficulty is not a label: it changes sanity drain, ghost speed, hunt cadence, how often
    /// equipment misfires, how readable evidence is, and what the contract pays.
    /// </summary>
    public sealed class DifficultySettings
    {
        public DifficultyTier Tier;
        public string Name;
        public string Description;
        public float SanityDrain = 1f;
        public float GhostSpeed = 1f;
        public float HuntFrequency = 1f;
        public float EvidenceClarity = 1f;
        public float EquipmentFault = 1f;
        public float RewardMultiplier = 1f;
        public float XpMultiplier = 1f;
        public bool JournalAutoEliminates = true;
        public float HintLevel = 1f;

        public static DifficultySettings For(DifficultyTier tier)
        {
            switch (tier)
            {
                case DifficultyTier.Easy:
                    return new DifficultySettings
                    {
                        Tier = tier,
                        Name = "Easy",
                        Description = "Slower entities, forgiving sanity, obvious evidence.",
                        SanityDrain = 0.62f, GhostSpeed = 0.88f, HuntFrequency = 0.65f,
                        EvidenceClarity = 1.45f, EquipmentFault = 0.5f,
                        RewardMultiplier = 0.7f, XpMultiplier = 0.75f,
                        JournalAutoEliminates = true, HintLevel = 1.4f
                    };
                case DifficultyTier.Hard:
                    return new DifficultySettings
                    {
                        Tier = tier,
                        Name = "Hard",
                        Description = "Less evidence, more aggressive AI, unreliable equipment.",
                        SanityDrain = 1.30f, GhostSpeed = 1.10f, HuntFrequency = 1.35f,
                        EvidenceClarity = 0.72f, EquipmentFault = 1.5f,
                        RewardMultiplier = 1.75f, XpMultiplier = 1.6f,
                        JournalAutoEliminates = true, HintLevel = 0.7f
                    };
                case DifficultyTier.Nightmare:
                    return new DifficultySettings
                    {
                        Tier = tier,
                        Name = "Nightmare",
                        Description = "Minimal evidence, unpredictable behaviour, lethal hunts.",
                        SanityDrain = 1.65f, GhostSpeed = 1.22f, HuntFrequency = 1.7f,
                        EvidenceClarity = 0.5f, EquipmentFault = 2.1f,
                        RewardMultiplier = 3f, XpMultiplier = 2.4f,
                        JournalAutoEliminates = false, HintLevel = 0.35f
                    };
                default:
                    return new DifficultySettings
                    {
                        Tier = DifficultyTier.Normal,
                        Name = "Normal",
                        Description = "Balanced investigation.",
                        SanityDrain = 1f, GhostSpeed = 1f, HuntFrequency = 1f,
                        EvidenceClarity = 1f, EquipmentFault = 1f,
                        RewardMultiplier = 1f, XpMultiplier = 1f,
                        JournalAutoEliminates = true, HintLevel = 1f
                    };
            }
        }

        public static DifficultySettings Current
        {
            get { return For(GameSettings.Difficulty); }
        }

        public static string[] AllNames()
        {
            return new[] { "Easy", "Normal", "Hard", "Nightmare" };
        }
    }
}
