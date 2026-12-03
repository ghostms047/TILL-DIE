namespace TillDie.Data
{
    public static partial class EntityDatabase
    {
        // ---------------------------------------------------------------------------------
        // 13. SALLOW CHOIR
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildSallowChoir()
        {
            return new EntityDefinition
            {
                Id = "sallowchoir",
                Name = "Sallow Choir",
                Archetype = "Congregation",
                Threat = 3,
                Description = "Not one voice but nine, always slightly out of time with each other. It sings old " +
                              "hymns with the words replaced by descriptions of what the team is doing, and it is " +
                              "more accurate than anyone finds comfortable.",
                Strengths = new[] { "Narrates player actions in real time", "Overwhelms directional audio", "Multiple voices mask its footsteps" },
                Weaknesses = new[] { "Goes silent in complete darkness and loses track of players", "Very predictable when recorded" },
                PreferredAreas = new[] { "chapel", "hall", "auditor", "dining" },
                Ability = AbilityKind.ChoirEcho,
                AbilityText = "Chorus — plays a layered vocal loop that pins the player's audio direction, hiding its true approach.",
                RareBehaviour = "Sings a verse naming every player in the building, in the order they will be targeted.",
                HiddenBehaviour = "It will not hunt while a recorder is running near it; it stops and listens instead.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.42f, 0.66f),
                    Curiosity = new FloatRange(0.58f, 0.82f),
                    Mobility = new FloatRange(0.30f, 0.52f),
                    Territoriality = new FloatRange(0.42f, 0.65f),
                    Intelligence = new FloatRange(0.62f, 0.85f),
                    Patience = new FloatRange(0.55f, 0.78f),
                    Visibility = new FloatRange(0.30f, 0.52f),
                    InteractionRate = new FloatRange(0.70f, 0.92f),
                    HuntTendency = new FloatRange(0.40f, 0.62f),
                    PrefersIsolated = new FloatRange(0.45f, 0.70f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.30f, HuntSpeed = 3.15f, HuntDuration = 50f, HuntCooldown = 96f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = false,
                    ReactsToEquipment = true, SpeedRamps = false, SwitchesTarget = true, SeesThroughWalls = false,
                    HearingRadius = 24f, SightRadius = 12f
                },
                Events = new EventBias { Ambient = 1.6f, Audio = 2.0f, Electrical = 0.4f, Movement = 0.4f, Manifest = 0.6f, Aggressive = 0.7f }
            }
            .Ev(EvidenceType.Audio, Presence.Guaranteed)
            .Ev(EvidenceType.Residual, Presence.Guaranteed)
            .Ev(EvidenceType.Radio, Presence.Conditional);
        }

        // ---------------------------------------------------------------------------------
        // 14. NULL TENANT
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildNullTenant()
        {
            return new EntityDefinition
            {
                Id = "nulltenant",
                Name = "Null Tenant",
                Archetype = "Interference",
                Threat = 4,
                Description = "It does not appear; it subtracts. Lamps die in a line, cameras record white noise, and " +
                              "the breaker box flips itself. When the building goes fully dark, it is already standing " +
                              "in the room with you.",
                Strengths = new[] { "Kills lights and power across the whole map", "Deletes recordings", "Invisible in darkness to the naked eye" },
                Weaknesses = new[] { "Cannot hide its own electrical signature", "Weak in rooms with independent battery lighting" },
                PreferredAreas = new[] { "base", "utility", "generator", "server" },
                Ability = AbilityKind.Blackout,
                AbilityText = "Null — drops the building's lights, then hunts with a speed bonus while the darkness lasts.",
                RareBehaviour = "Every digital device in the building shows the same frozen frame of the player holding it.",
                HiddenBehaviour = "Its hunts are always preceded by exactly one light dying, walking from the breaker box toward the target.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.58f, 0.85f),
                    Curiosity = new FloatRange(0.30f, 0.55f),
                    Mobility = new FloatRange(0.40f, 0.62f),
                    Territoriality = new FloatRange(0.55f, 0.78f),
                    Intelligence = new FloatRange(0.78f, 0.96f),
                    Patience = new FloatRange(0.40f, 0.62f),
                    Visibility = new FloatRange(0.05f, 0.22f),
                    InteractionRate = new FloatRange(0.45f, 0.70f),
                    HuntTendency = new FloatRange(0.60f, 0.85f),
                    PrefersIsolated = new FloatRange(0.50f, 0.75f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.40f, HuntSpeed = 3.30f, HuntDuration = 55f, HuntCooldown = 82f,
                    LocksDoors = true, FailsLights = true, ChecksHidingSpots = true,
                    ReactsToEquipment = true, SpeedRamps = false, SwitchesTarget = true, SeesThroughWalls = false,
                    HearingRadius = 15f, SightRadius = 17f
                },
                Events = new EventBias { Ambient = 1.8f, Audio = 1.0f, Electrical = 2.0f, Movement = 0.6f, Manifest = 0.4f, Aggressive = 1.2f }
            }
            .Ev(EvidenceType.Digital, Presence.Guaranteed)
            .Ev(EvidenceType.Reaction, Presence.Guaranteed)
            .Ev(EvidenceType.Electromagnetic, Presence.Conditional);
        }

        // ---------------------------------------------------------------------------------
        // 15. THORNWIDOW
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildThornwidow()
        {
            return new EntityDefinition
            {
                Id = "thornwidow",
                Name = "Thornwidow",
                Archetype = "Ceiling Hunter",
                Threat = 5,
                Description = "It travels above the light, along beams and pipework, and drops without warning. The only " +
                              "reliable warning is a soft clicking that stops the moment you look up.",
                Strengths = new[] { "Attacks from above, ignoring floor routes", "Extremely fast closing burst", "Silent until the last two metres" },
                Weaknesses = new[] { "Rarely manifests long enough to be seen plainly", "Vulnerable in tall open rooms with no ceiling clutter" },
                PreferredAreas = new[] { "attic", "warehouse", "boiler", "corridor" },
                Ability = AbilityKind.CeilingDash,
                AbilityText = "Drop — moves along ceiling paths, then closes the last six metres in under a second.",
                RareBehaviour = "Hangs motionless directly above a player for a full minute; walking away is the only way to notice.",
                HiddenBehaviour = "While any player is crouching it cannot sense them at all, and will hunt the standing player instead.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.72f, 0.95f),
                    Curiosity = new FloatRange(0.35f, 0.58f),
                    Mobility = new FloatRange(0.78f, 0.98f),
                    Territoriality = new FloatRange(0.20f, 0.42f),
                    Intelligence = new FloatRange(0.45f, 0.68f),
                    Patience = new FloatRange(0.10f, 0.30f),
                    Visibility = new FloatRange(0.10f, 0.28f),
                    InteractionRate = new FloatRange(0.40f, 0.65f),
                    HuntTendency = new FloatRange(0.72f, 0.95f),
                    PrefersIsolated = new FloatRange(0.60f, 0.88f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.85f, HuntSpeed = 4.10f, HuntDuration = 30f, HuntCooldown = 95f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = false,
                    ReactsToEquipment = false, SpeedRamps = true, SwitchesTarget = true, SeesThroughWalls = false,
                    HearingRadius = 12f, SightRadius = 18f
                },
                Events = new EventBias { Ambient = 0.9f, Audio = 0.9f, Electrical = 0.5f, Movement = 1.3f, Manifest = 0.3f, Aggressive = 1.7f }
            }
            .Ev(EvidenceType.Motion, Presence.Guaranteed)
            .Ev(EvidenceType.Telekinesis, Presence.Guaranteed)
            .Ev(EvidenceType.Visual, Presence.Rare);
        }

        // ---------------------------------------------------------------------------------
        // 16. GLASS SAINT
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildGlassSaint()
        {
            return new EntityDefinition
            {
                Id = "glasssaint",
                Name = "Glass Saint",
                Archetype = "Observed",
                Threat = 4,
                Description = "It is only ever motionless. Every photograph of it is identical: hands folded, head " +
                              "lowered, standing in a doorway. Watch it and it will not move. Look away, and it is " +
                              "already closer.",
                Strengths = new[] { "Impossible to track by eye", "Moves only when unobserved", "Cannot be warded while being watched" },
                Weaknesses = new[] { "Completely frozen while in direct line of sight", "Its footprints appear while it stands still" },
                PreferredAreas = new[] { "chapel", "reception", "lobby", "ward" },
                Ability = AbilityKind.Freeze,
                AbilityText = "Stillness — freezes entirely under direct observation, then teleports up to nine metres when sight is broken.",
                RareBehaviour = "Appears in a room with every player at once, hands folded, and never moves for the rest of the session.",
                HiddenBehaviour = "During a hunt it will not advance while any player's flashlight is pointed at it, even from across the map.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.62f, 0.88f),
                    Curiosity = new FloatRange(0.35f, 0.58f),
                    Mobility = new FloatRange(0.50f, 0.72f),
                    Territoriality = new FloatRange(0.30f, 0.52f),
                    Intelligence = new FloatRange(0.68f, 0.90f),
                    Patience = new FloatRange(0.80f, 1.0f),
                    Visibility = new FloatRange(0.70f, 0.95f),
                    InteractionRate = new FloatRange(0.25f, 0.45f),
                    HuntTendency = new FloatRange(0.55f, 0.78f),
                    PrefersIsolated = new FloatRange(0.40f, 0.65f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.20f, HuntSpeed = 3.60f, HuntDuration = 44f, HuntCooldown = 86f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = true,
                    ReactsToEquipment = true, SpeedRamps = false, SwitchesTarget = false, SeesThroughWalls = false,
                    HearingRadius = 10f, SightRadius = 22f
                },
                Events = new EventBias { Ambient = 0.8f, Audio = 0.6f, Electrical = 0.7f, Movement = 0.4f, Manifest = 1.9f, Aggressive = 1.0f }
            }
            .Ev(EvidenceType.Visual, Presence.Guaranteed)
            .Ev(EvidenceType.Thermal, Presence.Guaranteed)
            .Ev(EvidenceType.Script, Presence.Hidden);
        }

        // ---------------------------------------------------------------------------------
        // 17. HOLLOW REGISTRAR
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildHollowRegistrar()
        {
            return new EntityDefinition
            {
                Id = "hollowregistrar",
                Name = "Hollow Registrar",
                Archetype = "Clerk of Names",
                Threat = 3,
                Description = "It wants a name and it will take one from the room. Whatever it writes becomes true: " +
                              "a name on a door means that person will be found behind it, and a name on a list means " +
                              "that person will be hunted next.",
                Strengths = new[] { "Curse-marking forces target priority", "Writes on surfaces the team is not watching", "Very hard to eliminate by behaviour alone" },
                Weaknesses = new[] { "Its markings can be erased with the chalk kit", "Uncursed players are ignored for whole hunts" },
                PreferredAreas = new[] { "office", "archive", "reception", "study" },
                Ability = AbilityKind.ScriptCurse,
                AbilityText = "Enrolment — writes a player's name; that player becomes the hunt target for two hunts unless the mark is erased.",
                RareBehaviour = "Writes the name of the entity on a wall, then crosses out the team's guesses one by one.",
                HiddenBehaviour = "If no player has been cursed it becomes progressively slower, as if starved of attention.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.38f, 0.60f),
                    Curiosity = new FloatRange(0.50f, 0.75f),
                    Mobility = new FloatRange(0.28f, 0.50f),
                    Territoriality = new FloatRange(0.55f, 0.78f),
                    Intelligence = new FloatRange(0.80f, 0.98f),
                    Patience = new FloatRange(0.60f, 0.85f),
                    Visibility = new FloatRange(0.35f, 0.58f),
                    InteractionRate = new FloatRange(0.60f, 0.85f),
                    HuntTendency = new FloatRange(0.42f, 0.65f),
                    PrefersIsolated = new FloatRange(0.45f, 0.70f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.30f, HuntSpeed = 3.05f, HuntDuration = 48f, HuntCooldown = 94f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = true,
                    ReactsToEquipment = false, SpeedRamps = false, SwitchesTarget = false, SeesThroughWalls = false,
                    HearingRadius = 13f, SightRadius = 16f
                },
                Events = new EventBias { Ambient = 1.2f, Audio = 0.9f, Electrical = 0.8f, Movement = 1.1f, Manifest = 0.8f, Aggressive = 0.8f }
            }
            .Ev(EvidenceType.Script, Presence.Guaranteed)
            .Ev(EvidenceType.Residual, Presence.Conditional)
            .Ev(EvidenceType.Thermal, Presence.Guaranteed);
        }

        // ---------------------------------------------------------------------------------
        // 18. REDMATRON
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildRedmatron()
        {
            return new EntityDefinition
            {
                Id = "redmatron",
                Name = "Redmatron",
                Archetype = "Warden of the House",
                Threat = 5,
                Description = "The oldest thing in the building, and the only one that behaves like it owns the place. " +
                              "It does not need to chase: it simply walks, and the building closes around whoever it " +
                              "has decided to keep.",
                Strengths = new[] { "Ignores wards and protective equipment", "All three of its signals are unmistakable", "Walks through locked doors" },
                Weaknesses = new[] { "Slow, deliberate, and always audible", "Refuses to hunt a team that stays together for the first ten minutes" },
                PreferredAreas = new[] { "master", "hall", "chapel", "lobby" },
                Ability = AbilityKind.WardBreak,
                AbilityText = "Matron's Claim — destroys wards and drains sanity on contact, then keeps the entire team on one target list.",
                RareBehaviour = "Extinguishes every light in the building at once, then walks a slow circuit of the whole map without hunting.",
                HiddenBehaviour = "It only hunts players who have confirmed three pieces of evidence; confident teams become its prey.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.80f, 1.0f),
                    Curiosity = new FloatRange(0.20f, 0.40f),
                    Mobility = new FloatRange(0.25f, 0.45f),
                    Territoriality = new FloatRange(0.70f, 0.95f),
                    Intelligence = new FloatRange(0.85f, 1.0f),
                    Patience = new FloatRange(0.85f, 1.0f),
                    Visibility = new FloatRange(0.75f, 0.95f),
                    InteractionRate = new FloatRange(0.35f, 0.55f),
                    HuntTendency = new FloatRange(0.80f, 1.0f),
                    PrefersIsolated = new FloatRange(0.10f, 0.30f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.05f, HuntSpeed = 3.00f, HuntDuration = 80f, HuntCooldown = 60f,
                    LocksDoors = true, FailsLights = true, ChecksHidingSpots = true,
                    ReactsToEquipment = true, SpeedRamps = false, SwitchesTarget = true, SeesThroughWalls = true,
                    CanBeWarded = false, HearingRadius = 30f, SightRadius = 24f
                },
                Events = new EventBias { Ambient = 1.5f, Audio = 1.2f, Electrical = 1.5f, Movement = 1.3f, Manifest = 1.4f, Aggressive = 2.0f }
            }
            .Ev(EvidenceType.Electromagnetic, Presence.Guaranteed)
            .Ev(EvidenceType.Telekinesis, Presence.Guaranteed)
            .Ev(EvidenceType.Visual, Presence.Guaranteed);
        }
    }
}
