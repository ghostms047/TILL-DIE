using System.Collections.Generic;

namespace TillDie.Data
{
    /// <summary>
    /// The twelve original evidence categories used by the TILL DIE deduction loop.
    /// Every category is produced by real ghost state, never by a cosmetic dice roll that
    /// ignores the simulation.
    /// </summary>
    public enum EvidenceType
    {
        Electromagnetic = 0,
        Thermal = 1,
        Audio = 2,
        Visual = 3,
        Script = 4,
        Ultraviolet = 5,
        Reaction = 6,
        Motion = 7,
        Radio = 8,
        Telekinesis = 9,
        Digital = 10,
        Residual = 11
    }

    /// <summary>
    /// How reliably an entity produces a given kind of evidence.
    /// </summary>
    public enum Presence
    {
        /// <summary>Entity can never produce this evidence. The journal uses this to eliminate it.</summary>
        Absent = 0,
        /// <summary>Only under narrow conditions (hunt, low sanity, a specific state).</summary>
        Rare = 1,
        /// <summary>Requires the entity be active/interacting right now.</summary>
        Conditional = 2,
        /// <summary>Only while the entity is performing one of its signature behaviours.</summary>
        Behaviour = 3,
        /// <summary>Normally suppressed; surfaces when the player is close to uncovering the truth.</summary>
        Hidden = 4,
        /// <summary>Produced whenever the entity is present in the room.</summary>
        Guaranteed = 5
    }

    public sealed class EvidenceInfo
    {
        public EvidenceType Type;
        public string Name;
        public string ShortName;
        public string Description;
        public string Equipment;
        public string ConfirmVerb;

        public EvidenceInfo(EvidenceType type, string name, string shortName, string description, string equipment, string confirmVerb)
        {
            Type = type;
            Name = name;
            ShortName = shortName;
            Description = description;
            Equipment = equipment;
            ConfirmVerb = confirmVerb;
        }
    }

    public static class EvidenceCatalog
    {
        public const int Count = 12;

        public static readonly EvidenceType[] All =
        {
            EvidenceType.Electromagnetic,
            EvidenceType.Thermal,
            EvidenceType.Audio,
            EvidenceType.Visual,
            EvidenceType.Script,
            EvidenceType.Ultraviolet,
            EvidenceType.Reaction,
            EvidenceType.Motion,
            EvidenceType.Radio,
            EvidenceType.Telekinesis,
            EvidenceType.Digital,
            EvidenceType.Residual
        };

        private static readonly Dictionary<EvidenceType, EvidenceInfo> Map = new Dictionary<EvidenceType, EvidenceInfo>
        {
            { EvidenceType.Electromagnetic, new EvidenceInfo(EvidenceType.Electromagnetic, "Electromagnetic Anomaly", "EMF",
                "A field reading that climbs when nothing electrical is running. Sustained level 4 or 5 is not a fault.",
                "Field Meter", "FIELD READING LOGGED") },

            { EvidenceType.Thermal, new EvidenceInfo(EvidenceType.Thermal, "Thermal Anomaly", "THERMAL",
                "A pocket of air that refuses to match the rest of the room, cold or unnaturally warm.",
                "Thermal Probe", "THERMAL SHIFT LOGGED") },

            { EvidenceType.Audio, new EvidenceInfo(EvidenceType.Audio, "Paranormal Audio", "AUDIO",
                "Voices, sobbing or breathing with no throat behind them, caught in the open air.",
                "Spirit Radio", "VOCAL CAPTURE LOGGED") },

            { EvidenceType.Visual, new EvidenceInfo(EvidenceType.Visual, "Visual Manifestation", "VISUAL",
                "A shape that holds long enough to be seen by a human eye rather than guessed at.",
                "Camera", "MANIFESTATION CAPTURED") },

            { EvidenceType.Script, new EvidenceInfo(EvidenceType.Script, "Writing / Markings", "SCRIPT",
                "Words or sigils that appear on a surface after the air moves.",
                "Chalk Kit", "MARKING LOGGED") },

            { EvidenceType.Ultraviolet, new EvidenceInfo(EvidenceType.Ultraviolet, "Ultraviolet Trace", "UV",
                "Residue only a UV beam reveals: handprints, drag trails, dried spill.",
                "UV Torch", "TRACE LOGGED") },

            { EvidenceType.Reaction, new EvidenceInfo(EvidenceType.Reaction, "Environmental Reaction", "REACTION",
                "The building itself answering: a door that moves, a lamp that dies in a pattern.",
                "Video Camera", "REACTION LOGGED") },

            { EvidenceType.Motion, new EvidenceInfo(EvidenceType.Motion, "Motion Anomaly", "MOTION",
                "A tripwire sensor firing at empty air, again and again, on a rhythm.",
                "Motion Sensor", "MOTION LOGGED") },

            { EvidenceType.Radio, new EvidenceInfo(EvidenceType.Radio, "Radio Response", "RADIO",
                "Intelligent answers on a dead band. Ask, wait, and it replies.",
                "Spirit Radio", "RESPONSE LOGGED") },

            { EvidenceType.Telekinesis, new EvidenceInfo(EvidenceType.Telekinesis, "Object Manipulation", "TELEKIN",
                "Furniture moved with nobody near it, and a camera that saw the whole thing.",
                "Video Camera", "DISPLACEMENT LOGGED") },

            { EvidenceType.Digital, new EvidenceInfo(EvidenceType.Digital, "Digital Interference", "DIGITAL",
                "Sensor snow, dropped frames and dead pixels that cluster around one spot.",
                "Camera", "INTERFERENCE LOGGED") },

            { EvidenceType.Residual, new EvidenceInfo(EvidenceType.Residual, "Residual Imprint", "RESIDUAL",
                "An echo of an old moment pressed into the room, replayed without intent.",
                "Field Recorder", "IMPRINT LOGGED") }
        };

        public static EvidenceInfo Info(EvidenceType type)
        {
            EvidenceInfo info;
            return Map.TryGetValue(type, out info) ? info : Map[EvidenceType.Electromagnetic];
        }

        public static string Name(EvidenceType type) { return Info(type).Name; }
        public static string ShortName(EvidenceType type) { return Info(type).ShortName; }

        public static string PresenceLabel(Presence p)
        {
            switch (p)
            {
                case Presence.Guaranteed: return "RELIABLE";
                case Presence.Conditional: return "CONDITIONAL";
                case Presence.Behaviour: return "BEHAVIOURAL";
                case Presence.Hidden: return "SUPPRESSED";
                case Presence.Rare: return "RARE";
                default: return "ABSENT";
            }
        }
    }
}
