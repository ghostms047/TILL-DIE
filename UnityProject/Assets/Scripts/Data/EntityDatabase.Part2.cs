namespace TillDie.Data
{
    public static partial class EntityDatabase
    {
        // ---------------------------------------------------------------------------------
        // 7. THE NINTH GUEST
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildNinthGuest()
        {
            return new EntityDefinition
            {
                Id = "ninthguest",
                Name = "The Ninth Guest",
                Archetype = "Mimic",
                Threat = 5,
                Description = "It has learned that teams trust voices more than they trust their own eyes. It repeats " +
                              "callouts, requests and reassurances in a teammate's exact tone, always from just around " +
                              "a corner, always a half-second too late.",
                Strengths = new[] { "Imitates teammate voices with unsettling accuracy", "Punishes splitting up", "Impossible to identify by sound alone" },
                Weaknesses = new[] { "Cannot imitate a voice it has not heard in the building", "Static gives it away on radio" },
                PreferredAreas = new[] { "dining", "lounge", "lobby", "bar" },
                Ability = AbilityKind.VoiceMimic,
                AbilityText = "Borrowed Voice — plays a teammate callout from another room to pull players apart.",
                RareBehaviour = "Speaks with the voice of a player who has already been extracted, then appears where that player died.",
                HiddenBehaviour = "While two or more players stand together it will not hunt; it waits for one to break away.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.60f, 0.88f),
                    Curiosity = new FloatRange(0.55f, 0.80f),
                    Mobility = new FloatRange(0.50f, 0.75f),
                    Territoriality = new FloatRange(0.15f, 0.35f),
                    Intelligence = new FloatRange(0.80f, 0.98f),
                    Patience = new FloatRange(0.45f, 0.70f),
                    Visibility = new FloatRange(0.15f, 0.35f),
                    InteractionRate = new FloatRange(0.55f, 0.80f),
                    HuntTendency = new FloatRange(0.62f, 0.88f),
                    PrefersIsolated = new FloatRange(0.85f, 1.0f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.70f, HuntSpeed = 3.45f, HuntDuration = 44f, HuntCooldown = 80f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = true,
                    ReactsToEquipment = false, SpeedRamps = true, SwitchesTarget = true, SeesThroughWalls = false,
                    HearingRadius = 18f, SightRadius = 15f
                },
                Events = new EventBias { Ambient = 0.9f, Audio = 1.7f, Electrical = 0.6f, Movement = 0.7f, Manifest = 0.6f, Aggressive = 1.3f }
            }
            .Ev(EvidenceType.Radio, Presence.Guaranteed)
            .Ev(EvidenceType.Visual, Presence.Conditional)
            .Ev(EvidenceType.Motion, Presence.Guaranteed);
        }

        // ---------------------------------------------------------------------------------
        // 8. KELPWIFE
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildKelpwife()
        {
            return new EntityDefinition
            {
                Id = "kelpwife",
                Name = "Kelpwife",
                Archetype = "Drowned Widow",
                Threat = 3,
                Description = "She stands in the corner of wet rooms with her hair over her face and simply waits. " +
                              "Standing near her is like standing in cold water up to the chest: breathing gets " +
                              "harder, thoughts get slower, and the room starts to feel further away.",
                Strengths = new[] { "Drains sanity quickly at close range", "Hides in plain sight among clutter", "Ignores flashlight deterrents" },
                Weaknesses = new[] { "Will not leave a damp room", "Ward-based protection is unusually effective" },
                PreferredAreas = new[] { "wash", "pool", "bath", "laundry" },
                Ability = AbilityKind.Drown,
                AbilityText = "Undertow — within six metres of her, sanity drains four times faster and audio pitches down.",
                RareBehaviour = "Water begins to rise in her room; anyone who stays hears a lullaby in their own name.",
                HiddenBehaviour = "Her hunts never begin while a player is holding a lit strong flashlight pointed at her room.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.40f, 0.65f),
                    Curiosity = new FloatRange(0.25f, 0.50f),
                    Mobility = new FloatRange(0.15f, 0.35f),
                    Territoriality = new FloatRange(0.72f, 0.95f),
                    Intelligence = new FloatRange(0.45f, 0.68f),
                    Patience = new FloatRange(0.75f, 0.95f),
                    Visibility = new FloatRange(0.50f, 0.78f),
                    InteractionRate = new FloatRange(0.35f, 0.58f),
                    HuntTendency = new FloatRange(0.38f, 0.60f),
                    PrefersIsolated = new FloatRange(0.55f, 0.80f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.10f, HuntSpeed = 3.10f, HuntDuration = 55f, HuntCooldown = 92f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = false,
                    ReactsToEquipment = true, SpeedRamps = false, SwitchesTarget = false, SeesThroughWalls = false,
                    HearingRadius = 12f, SightRadius = 13f
                },
                Events = new EventBias { Ambient = 1.3f, Audio = 1.5f, Electrical = 0.5f, Movement = 0.6f, Manifest = 1.0f, Aggressive = 0.6f }
            }
            .Ev(EvidenceType.Thermal, Presence.Guaranteed)
            .Ev(EvidenceType.Audio, Presence.Guaranteed)
            .Ev(EvidenceType.Residual, Presence.Conditional);
        }

        // ---------------------------------------------------------------------------------
        // 9. LEDGERWRAITH
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildLedgerwraith()
        {
            return new EntityDefinition
            {
                Id = "ledgerwraith",
                Name = "Ledgerwraith",
                Archetype = "Record Keeper",
                Threat = 2,
                Description = "It carries an invisible ledger and treats every room as an unfinished account. " +
                              "Doors, lamps and furniture get moved into neat rows; anything out of place is " +
                              "corrected the moment nobody is looking.",
                Strengths = new[] { "Reorganises rooms into patterns, which is a loud clue", "Repeats old sounds exactly" },
                Weaknesses = new[] { "Cannot stand disorder, so a trashed room makes it predictable", "Slow to commit to a hunt" },
                PreferredAreas = new[] { "office", "study", "archive", "reception" },
                Ability = AbilityKind.ScriptCurse,
                AbilityText = "Account — marks a player's name on a surface; that player is its preferred target for the next two hunts.",
                RareBehaviour = "Rearranges every chair in a room to face the same direction, then scratches a tally on the wall.",
                HiddenBehaviour = "Counts aloud between hunts; the count is always the number of seconds until the next one.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.25f, 0.48f),
                    Curiosity = new FloatRange(0.45f, 0.70f),
                    Mobility = new FloatRange(0.30f, 0.55f),
                    Territoriality = new FloatRange(0.50f, 0.72f),
                    Intelligence = new FloatRange(0.72f, 0.92f),
                    Patience = new FloatRange(0.70f, 0.92f),
                    Visibility = new FloatRange(0.25f, 0.45f),
                    InteractionRate = new FloatRange(0.72f, 0.95f),
                    HuntTendency = new FloatRange(0.28f, 0.50f),
                    PrefersIsolated = new FloatRange(0.30f, 0.55f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.35f, HuntSpeed = 2.95f, HuntDuration = 48f, HuntCooldown = 105f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = true,
                    ReactsToEquipment = false, SpeedRamps = false, SwitchesTarget = true, SeesThroughWalls = false,
                    HearingRadius = 14f, SightRadius = 16f
                },
                Events = new EventBias { Ambient = 1.5f, Audio = 1.1f, Electrical = 0.7f, Movement = 1.7f, Manifest = 0.7f, Aggressive = 0.5f }
            }
            .Ev(EvidenceType.Script, Presence.Guaranteed)
            .Ev(EvidenceType.Residual, Presence.Guaranteed)
            .Ev(EvidenceType.Thermal, Presence.Conditional);
        }

        // ---------------------------------------------------------------------------------
        // 10. PALE COURIER
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildPaleCourier()
        {
            return new EntityDefinition
            {
                Id = "palecourier",
                Name = "Pale Courier",
                Archetype = "Deliverer",
                Threat = 3,
                Description = "It does not stalk so much as deliver. Objects appear at your feet: a dropped torch, " +
                              "a key you had not found, a shoe from the other side of the building. It is only " +
                              "ever seen at the edge of a light cone, leaving.",
                Strengths = new[] { "Relocates objects constantly, ruining equipment layouts", "Extremely hard to corner" },
                Weaknesses = new[] { "Always teleports away from a watched position", "Leaves an interference trail behind every jump" },
                PreferredAreas = new[] { "store", "mail", "loading", "foyer" },
                Ability = AbilityKind.Blink,
                AbilityText = "Delivery — teleports a small object to a player, and itself to a room two doors away.",
                RareBehaviour = "Brings back an item that was destroyed earlier in the session and leaves it in the extraction zone.",
                HiddenBehaviour = "It never hunts a player it has delivered to in the last minute; the delivery itself is the warning.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.35f, 0.60f),
                    Curiosity = new FloatRange(0.65f, 0.90f),
                    Mobility = new FloatRange(0.85f, 1.0f),
                    Territoriality = new FloatRange(0.05f, 0.25f),
                    Intelligence = new FloatRange(0.60f, 0.85f),
                    Patience = new FloatRange(0.20f, 0.45f),
                    Visibility = new FloatRange(0.20f, 0.40f),
                    InteractionRate = new FloatRange(0.78f, 1.0f),
                    HuntTendency = new FloatRange(0.40f, 0.62f),
                    PrefersIsolated = new FloatRange(0.35f, 0.60f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 2.10f, HuntSpeed = 3.55f, HuntDuration = 36f, HuntCooldown = 90f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = false,
                    ReactsToEquipment = true, SpeedRamps = true, SwitchesTarget = true, SeesThroughWalls = false,
                    HearingRadius = 16f, SightRadius = 12f
                },
                Events = new EventBias { Ambient = 1.0f, Audio = 0.8f, Electrical = 1.1f, Movement = 1.9f, Manifest = 0.5f, Aggressive = 0.6f }
            }
            .Ev(EvidenceType.Telekinesis, Presence.Guaranteed)
            .Ev(EvidenceType.Motion, Presence.Guaranteed)
            .Ev(EvidenceType.Digital, Presence.Conditional);
        }

        // ---------------------------------------------------------------------------------
        // 11. IRONSMITH
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildIronsmith()
        {
            return new EntityDefinition
            {
                Id = "ironsmith",
                Name = "Ironsmith",
                Archetype = "Chainbound",
                Threat = 4,
                Description = "You hear it before you see it: a dragging chain and a hammer striking metal with no " +
                              "metal in sight. It builds speed the longer a hunt runs and it does not care which " +
                              "room it wrecks on the way.",
                Strengths = new[] { "Accelerates continuously during a hunt", "Destroys cover and hiding furniture", "Very loud, very fast" },
                Weaknesses = new[] { "Cannot be silent, so its approach is always audible", "Slows sharply in narrow corridors" },
                PreferredAreas = new[] { "workshop", "garage", "basement", "boiler" },
                Ability = AbilityKind.MetalRush,
                AbilityText = "Iron Rush — gains 8% hunt speed every five seconds, uncapped, and smashes props it passes.",
                RareBehaviour = "Hammering grows rhythmic and stops exactly when a player enters the room, replaced by breathing.",
                HiddenBehaviour = "It refuses to hunt in rooms with no destructible props and will drag furniture there first.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.75f, 0.95f),
                    Curiosity = new FloatRange(0.25f, 0.45f),
                    Mobility = new FloatRange(0.45f, 0.65f),
                    Territoriality = new FloatRange(0.40f, 0.62f),
                    Intelligence = new FloatRange(0.25f, 0.45f),
                    Patience = new FloatRange(0.15f, 0.35f),
                    Visibility = new FloatRange(0.55f, 0.80f),
                    InteractionRate = new FloatRange(0.55f, 0.80f),
                    HuntTendency = new FloatRange(0.75f, 0.95f),
                    PrefersIsolated = new FloatRange(0.20f, 0.42f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.60f, HuntSpeed = 3.10f, HuntDuration = 70f, HuntCooldown = 70f,
                    LocksDoors = false, FailsLights = true, ChecksHidingSpots = true,
                    ReactsToEquipment = false, SpeedRamps = true, SwitchesTarget = false, SeesThroughWalls = false,
                    HearingRadius = 22f, SightRadius = 14f
                },
                Events = new EventBias { Ambient = 1.4f, Audio = 1.6f, Electrical = 0.8f, Movement = 1.5f, Manifest = 0.6f, Aggressive = 1.6f }
            }
            .Ev(EvidenceType.Electromagnetic, Presence.Guaranteed)
            .Ev(EvidenceType.Reaction, Presence.Guaranteed)
            .Ev(EvidenceType.Telekinesis, Presence.Conditional);
        }

        // ---------------------------------------------------------------------------------
        // 12. VEILCHILD
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildVeilchild()
        {
            return new EntityDefinition
            {
                Id = "veilchild",
                Name = "Veilchild",
                Archetype = "Twofold",
                Threat = 4,
                Description = "Two small figures that are never in the same place twice. Photograph one and the other " +
                              "is already standing somewhere new. Teams consistently report seeing it in two rooms at " +
                              "the same moment, and they are usually right.",
                Strengths = new[] { "Manifests in two places at once", "Motion sensors cannot keep up with it", "Confuses photographs" },
                Weaknesses = new[] { "Both halves are slow when separated by more than eight metres", "UV residue stays in both places" },
                PreferredAreas = new[] { "nurs", "play", "bed", "attic" },
                Ability = AbilityKind.TwinSplit,
                AbilityText = "Twofold — spawns a second manifestation; the real body is whichever one you are not looking at.",
                RareBehaviour = "Both halves stand facing each other across a room, and neither moves until a player steps between them.",
                HiddenBehaviour = "It hunts only when both halves are within sight of two different players at once.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.50f, 0.75f),
                    Curiosity = new FloatRange(0.70f, 0.92f),
                    Mobility = new FloatRange(0.55f, 0.80f),
                    Territoriality = new FloatRange(0.35f, 0.58f),
                    Intelligence = new FloatRange(0.50f, 0.72f),
                    Patience = new FloatRange(0.30f, 0.52f),
                    Visibility = new FloatRange(0.65f, 0.88f),
                    InteractionRate = new FloatRange(0.60f, 0.85f),
                    HuntTendency = new FloatRange(0.50f, 0.72f),
                    PrefersIsolated = new FloatRange(0.20f, 0.45f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.5f, HuntSpeed = 3.25f, HuntDuration = 45f, HuntCooldown = 88f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = false,
                    ReactsToEquipment = true, SpeedRamps = false, SwitchesTarget = true, SeesThroughWalls = false,
                    HearingRadius = 15f, SightRadius = 15f
                },
                Events = new EventBias { Ambient = 1.2f, Audio = 1.0f, Electrical = 0.9f, Movement = 1.2f, Manifest = 1.8f, Aggressive = 0.8f }
            }
            .Ev(EvidenceType.Visual, Presence.Guaranteed)
            .Ev(EvidenceType.Ultraviolet, Presence.Conditional)
            .Ev(EvidenceType.Motion, Presence.Guaranteed);
        }
    }
}
