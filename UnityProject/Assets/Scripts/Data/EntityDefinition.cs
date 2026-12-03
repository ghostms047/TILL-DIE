using System;
using System.Collections.Generic;

namespace TillDie.Data
{
    [Serializable]
    public struct FloatRange
    {
        public float Min;
        public float Max;

        public FloatRange(float min, float max)
        {
            Min = min;
            Max = max;
        }

        public float Roll(System.Random rng)
        {
            if (Max <= Min) return Min;
            return Min + (float)rng.NextDouble() * (Max - Min);
        }

        public float Mid { get { return (Min + Max) * 0.5f; } }
    }

    /// <summary>Every entity's signature behaviour is one of these, implemented in GhostAbilities.</summary>
    public enum AbilityKind
    {
        None = 0,
        MirrorStep,
        Silence,
        HeatDrain,
        NoiseTrack,
        LockDown,
        WaxMark,
        VoiceMimic,
        Drown,
        ScriptCurse,
        Blink,
        MetalRush,
        TwinSplit,
        ChoirEcho,
        Blackout,
        CeilingDash,
        Freeze,
        WardBreak
    }

    [Serializable]
    public sealed class PersonalityProfile
    {
        public FloatRange Aggression = new FloatRange(0.2f, 0.5f);
        public FloatRange Curiosity = new FloatRange(0.3f, 0.7f);
        public FloatRange Mobility = new FloatRange(0.3f, 0.6f);
        public FloatRange Territoriality = new FloatRange(0.3f, 0.7f);
        public FloatRange Intelligence = new FloatRange(0.3f, 0.7f);
        public FloatRange Patience = new FloatRange(0.3f, 0.7f);
        public FloatRange Visibility = new FloatRange(0.2f, 0.5f);
        public FloatRange InteractionRate = new FloatRange(0.3f, 0.7f);
        public FloatRange HuntTendency = new FloatRange(0.2f, 0.5f);
        public FloatRange PrefersIsolated = new FloatRange(0.2f, 0.6f);
    }

    [Serializable]
    public sealed class HuntProfile
    {
        public float RoamSpeed = 1.5f;
        public float HuntSpeed = 3.2f;
        public float HuntDuration = 42f;
        public float HuntCooldown = 95f;
        public bool LocksDoors;
        public bool FailsLights;
        public bool ChecksHidingSpots;
        public bool ReactsToEquipment;
        public bool SpeedRamps;
        public bool SwitchesTarget;
        public bool SeesThroughWalls;
        public bool CanBeWarded = true;
        public float HearingRadius = 14f;
        public float SightRadius = 16f;
    }

    [Serializable]
    public sealed class EventBias
    {
        public float Ambient = 1f;
        public float Audio = 1f;
        public float Electrical = 1f;
        public float Movement = 1f;
        public float Manifest = 1f;
        public float Aggressive = 1f;
    }

    /// <summary>
    /// Full authored description of one paranormal entity. Two investigations against the same
    /// entity differ because every numeric personality value is rolled inside its range.
    /// </summary>
    public sealed class EntityDefinition
    {
        public string Id;
        public string Name;
        public string Archetype;
        public string Description;
        public string[] Strengths = new string[0];
        public string[] Weaknesses = new string[0];
        public string[] PreferredAreas = new string[0];
        public int Threat = 2;

        public AbilityKind Ability = AbilityKind.None;
        public string AbilityText = "";
        public string RareBehaviour = "";
        public string HiddenBehaviour = "";

        public PersonalityProfile Personality = new PersonalityProfile();
        public HuntProfile Hunt = new HuntProfile();
        public EventBias Events = new EventBias();

        public readonly Dictionary<EvidenceType, Presence> Evidence = new Dictionary<EvidenceType, Presence>();
        public readonly List<EvidenceType> Required = new List<EvidenceType>();

        public EntityDefinition Ev(EvidenceType type, Presence presence)
        {
            Evidence[type] = presence;
            if (presence != Presence.Absent && Required.Count < 3 && !Required.Contains(type))
            {
                Required.Add(type);
            }
            return this;
        }

        public Presence GetPresence(EvidenceType type)
        {
            Presence p;
            return Evidence.TryGetValue(type, out p) ? p : Presence.Absent;
        }

        public bool MatchesArea(string roomName)
        {
            if (string.IsNullOrEmpty(roomName) || PreferredAreas.Length == 0) return false;
            string lower = roomName.ToLowerInvariant();
            for (int i = 0; i < PreferredAreas.Length; i++)
            {
                if (lower.Contains(PreferredAreas[i].ToLowerInvariant())) return true;
            }
            return false;
        }

        public string EvidenceSummary()
        {
            string s = "";
            for (int i = 0; i < Required.Count; i++)
            {
                if (i > 0) s += "  ·  ";
                s += EvidenceCatalog.ShortName(Required[i]);
            }
            return s;
        }
    }
}
