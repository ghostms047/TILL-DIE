using TillDie.Data;

namespace TillDie.Data
{
    public static partial class EntityDatabase
    {
        // ---------------------------------------------------------------------------------
        // 1. MIRRORVEIL
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildMirrorveil()
        {
            return new EntityDefinition
            {
                Id = "mirrorveil",
                Name = "Mirrorveil",
                Archetype = "Reflective Predator",
                Threat = 3,
                Description = "It has no body of its own and borrows the shape of whoever looks at it. Every " +
                              "window, puddle and dark pane in the building is a door it can use, which is why " +
                              "it always seems to arrive from the last place you checked.",
                Strengths = new[] { "Travels between reflections instantly", "Switches target mid-hunt", "Hard to see directly" },
                Weaknesses = new[] { "Cannot cross a room with no reflective surface", "Loses interest if nobody looks at it" },
                PreferredAreas = new[] { "bath", "hall", "mirror", "lobby" },
                Ability = AbilityKind.MirrorStep,
                AbilityText = "Mirror Step — relocates to the nearest reflective surface, preferring the one behind a watched player.",
                RareBehaviour = "Shows itself in a reflection directly behind a player, then is absent from the next reflection they check.",
                HiddenBehaviour = "If every light in its favourite room is switched on it refuses to manifest there and becomes far more aggressive elsewhere.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.45f, 0.78f),
                    Curiosity = new FloatRange(0.50f, 0.82f),
                    Mobility = new FloatRange(0.42f, 0.72f),
                    Territoriality = new FloatRange(0.18f, 0.40f),
                    Intelligence = new FloatRange(0.62f, 0.88f),
                    Patience = new FloatRange(0.38f, 0.66f),
                    Visibility = new FloatRange(0.10f, 0.30f),
                    InteractionRate = new FloatRange(0.40f, 0.62f),
                    HuntTendency = new FloatRange(0.50f, 0.80f),
                    PrefersIsolated = new FloatRange(0.55f, 0.82f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.55f, HuntSpeed = 3.35f, HuntDuration = 40f, HuntCooldown = 88f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = true,
                    ReactsToEquipment = false, SpeedRamps = true, SwitchesTarget = true, SeesThroughWalls = false
                },
                Events = new EventBias { Ambient = 1.0f, Audio = 0.9f, Electrical = 0.7f, Movement = 0.8f, Manifest = 1.4f, Aggressive = 0.9f }
            }
            .Ev(EvidenceType.Visual, Presence.Guaranteed)
            .Ev(EvidenceType.Digital, Presence.Conditional)
            .Ev(EvidenceType.Thermal, Presence.Conditional);
        }

        // ---------------------------------------------------------------------------------
        // 2. HUSHLING
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildHushling()
        {
            return new EntityDefinition
            {
                Id = "hushling",
                Name = "Hushling",
                Archetype = "Whisperer",
                Threat = 3,
                Description = "Small enough to fit under furniture and quiet enough that teams argue about whether " +
                              "it is there at all. It collects the words people say when they think nobody is " +
                              "listening and gives them back later in a voice that is almost right.",
                Strengths = new[] { "Makes almost no hunting noise", "Very fast in short bursts", "Ignores protective equipment" },
                Weaknesses = new[] { "Drawn to loud rooms and cannot resist a shouted name", "Slow to leave a room it has settled in" },
                PreferredAreas = new[] { "bed", "closet", "nurs", "store" },
                Ability = AbilityKind.Silence,
                AbilityText = "Hush — mutes its own footsteps and breathing, and silences nearby equipment for six seconds.",
                RareBehaviour = "Repeats the exact last sentence a player spoke before the log started, in that player's own voice.",
                HiddenBehaviour = "During a hunt it never opens doors; it waits behind them for someone to walk through.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.35f, 0.62f),
                    Curiosity = new FloatRange(0.62f, 0.92f),
                    Mobility = new FloatRange(0.68f, 0.95f),
                    Territoriality = new FloatRange(0.45f, 0.72f),
                    Intelligence = new FloatRange(0.40f, 0.62f),
                    Patience = new FloatRange(0.22f, 0.45f),
                    Visibility = new FloatRange(0.18f, 0.38f),
                    InteractionRate = new FloatRange(0.65f, 0.92f),
                    HuntTendency = new FloatRange(0.42f, 0.68f),
                    PrefersIsolated = new FloatRange(0.20f, 0.42f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.9f, HuntSpeed = 3.95f, HuntDuration = 34f, HuntCooldown = 100f,
                    LocksDoors = false, FailsLights = false, ChecksHidingSpots = false,
                    ReactsToEquipment = false, SpeedRamps = false, SwitchesTarget = false, SeesThroughWalls = false,
                    HearingRadius = 20f, SightRadius = 11f
                },
                Events = new EventBias { Ambient = 1.3f, Audio = 1.8f, Electrical = 0.3f, Movement = 0.5f, Manifest = 0.5f, Aggressive = 0.4f }
            }
            .Ev(EvidenceType.Audio, Presence.Guaranteed)
            .Ev(EvidenceType.Radio, Presence.Guaranteed)
            .Ev(EvidenceType.Motion, Presence.Rare);
        }

        // ---------------------------------------------------------------------------------
        // 3. CINDER MONK
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildCinderMonk()
        {
            return new EntityDefinition
            {
                Id = "cindermonk",
                Name = "Cinder Monk",
                Archetype = "Ember Ascetic",
                Threat = 4,
                Description = "A tall, stooped figure wrapped in burnt cloth that never stops smouldering. Where other " +
                              "presences pull warmth out of a room this one pours it in, and it drinks batteries dry " +
                              "as if they were offerings.",
                Strengths = new[] { "Inverted thermal readings confuse teams", "Drains equipment batteries at range", "Will not be warded while burning" },
                Weaknesses = new[] { "Extremely slow while it is smouldering", "Its own heat scorches the marks it leaves, making writing obvious" },
                PreferredAreas = new[] { "kitchen", "boiler", "furnace", "chapel" },
                Ability = AbilityKind.HeatDrain,
                AbilityText = "Ember Draught — raises room temperature and drains 4% of every nearby powered item every three seconds.",
                RareBehaviour = "Stands perfectly still in a doorway with both palms pressed together until someone walks through it.",
                HiddenBehaviour = "If a player's sanity is above ninety it refuses to hunt at all, preferring to follow them and smother their light.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.55f, 0.80f),
                    Curiosity = new FloatRange(0.25f, 0.50f),
                    Mobility = new FloatRange(0.18f, 0.38f),
                    Territoriality = new FloatRange(0.65f, 0.90f),
                    Intelligence = new FloatRange(0.55f, 0.78f),
                    Patience = new FloatRange(0.70f, 0.95f),
                    Visibility = new FloatRange(0.45f, 0.72f),
                    InteractionRate = new FloatRange(0.30f, 0.52f),
                    HuntTendency = new FloatRange(0.60f, 0.85f),
                    PrefersIsolated = new FloatRange(0.30f, 0.55f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.15f, HuntSpeed = 2.75f, HuntDuration = 62f, HuntCooldown = 110f,
                    LocksDoors = false, FailsLights = true, ChecksHidingSpots = true,
                    ReactsToEquipment = true, SpeedRamps = true, SwitchesTarget = false, SeesThroughWalls = false,
                    CanBeWarded = false, HearingRadius = 11f, SightRadius = 18f
                },
                Events = new EventBias { Ambient = 0.9f, Audio = 0.5f, Electrical = 1.5f, Movement = 0.5f, Manifest = 1.1f, Aggressive = 1.1f }
            }
            .Ev(EvidenceType.Thermal, Presence.Guaranteed)
            .Ev(EvidenceType.Electromagnetic, Presence.Guaranteed)
            .Ev(EvidenceType.Script, Presence.Conditional);
        }

        // ---------------------------------------------------------------------------------
        // 4. SUMPWALKER
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildSumpwalker()
        {
            return new EntityDefinition
            {
                Id = "sumpwalker",
                Name = "Sumpwalker",
                Archetype = "Drowned Custodian",
                Threat = 2,
                Description = "It walks a slow circuit of one wing and leaves wet footprints that stop in the middle " +
                              "of a hallway. Ask it to leave and it may simply push a chair across the floor to " +
                              "tell you where it thinks you belong.",
                Strengths = new[] { "Bound to one wing, making its territory easy to confirm", "Very hard to lose once it has noticed you" },
                Weaknesses = new[] { "Will not chase far past its boundary", "Its drag-marks are obvious under UV" },
                PreferredAreas = new[] { "wash", "cellar", "base", "utility" },
                Ability = AbilityKind.NoiseTrack,
                AbilityText = "Wet Pull — tracks the loudest player exactly, and never loses a trail that has fresh footprints on it.",
                RareBehaviour = "Fills a room's floor with water that vanishes when the door is opened again.",
                HiddenBehaviour = "Its territory boundary silently locks once a hunt begins, trapping anyone inside with it.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.30f, 0.55f),
                    Curiosity = new FloatRange(0.20f, 0.42f),
                    Mobility = new FloatRange(0.22f, 0.45f),
                    Territoriality = new FloatRange(0.80f, 0.98f),
                    Intelligence = new FloatRange(0.30f, 0.52f),
                    Patience = new FloatRange(0.65f, 0.90f),
                    Visibility = new FloatRange(0.30f, 0.55f),
                    InteractionRate = new FloatRange(0.45f, 0.70f),
                    HuntTendency = new FloatRange(0.35f, 0.58f),
                    PrefersIsolated = new FloatRange(0.15f, 0.35f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.25f, HuntSpeed = 3.05f, HuntDuration = 50f, HuntCooldown = 95f,
                    LocksDoors = true, FailsLights = false, ChecksHidingSpots = false,
                    ReactsToEquipment = true, SpeedRamps = false, SwitchesTarget = false, SeesThroughWalls = false,
                    HearingRadius = 26f, SightRadius = 9f
                },
                Events = new EventBias { Ambient = 1.2f, Audio = 1.2f, Electrical = 0.6f, Movement = 1.4f, Manifest = 0.6f, Aggressive = 0.7f }
            }
            .Ev(EvidenceType.Audio, Presence.Conditional)
            .Ev(EvidenceType.Reaction, Presence.Guaranteed)
            .Ev(EvidenceType.Telekinesis, Presence.Guaranteed);
        }

        // ---------------------------------------------------------------------------------
        // 5. GREY WARDEN
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildGreyWarden()
        {
            return new EntityDefinition
            {
                Id = "greywarden",
                Name = "Grey Warden",
                Archetype = "Threshold Keeper",
                Threat = 4,
                Description = "A uniformed silhouette that treats every doorway like a checkpoint. It does not wander; " +
                              "it patrols. Doors shut behind it and stay shut, and it is always already standing in the " +
                              "room you were about to enter.",
                Strengths = new[] { "Seals doorways during hunts", "Checks hiding places methodically", "Perfect recall of where players were last seen" },
                Weaknesses = new[] { "Cannot pass a doorway it has not closed itself", "Predictable patrol rhythm gives it away" },
                PreferredAreas = new[] { "corridor", "entry", "office", "ward" },
                Ability = AbilityKind.LockDown,
                AbilityText = "Seal — closes and locks every door in its current wing for the length of a hunt.",
                RareBehaviour = "Closes every door on the floor in a single sequence, one after another, audible from anywhere.",
                HiddenBehaviour = "It cannot enter a room whose door is already open; it will stand outside and wait instead.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.55f, 0.82f),
                    Curiosity = new FloatRange(0.35f, 0.55f),
                    Mobility = new FloatRange(0.40f, 0.62f),
                    Territoriality = new FloatRange(0.50f, 0.75f),
                    Intelligence = new FloatRange(0.75f, 0.95f),
                    Patience = new FloatRange(0.55f, 0.78f),
                    Visibility = new FloatRange(0.40f, 0.65f),
                    InteractionRate = new FloatRange(0.50f, 0.75f),
                    HuntTendency = new FloatRange(0.55f, 0.82f),
                    PrefersIsolated = new FloatRange(0.35f, 0.60f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.45f, HuntSpeed = 3.20f, HuntDuration = 52f, HuntCooldown = 85f,
                    LocksDoors = true, FailsLights = false, ChecksHidingSpots = true,
                    ReactsToEquipment = true, SpeedRamps = false, SwitchesTarget = true, SeesThroughWalls = false,
                    HearingRadius = 15f, SightRadius = 20f
                },
                Events = new EventBias { Ambient = 1.0f, Audio = 0.7f, Electrical = 1.0f, Movement = 1.8f, Manifest = 0.8f, Aggressive = 1.0f }
            }
            .Ev(EvidenceType.Reaction, Presence.Guaranteed)
            .Ev(EvidenceType.Digital, Presence.Conditional)
            .Ev(EvidenceType.Electromagnetic, Presence.Guaranteed);
        }

        // ---------------------------------------------------------------------------------
        // 6. TALLOWMAN
        // ---------------------------------------------------------------------------------
        private static EntityDefinition BuildTallowman()
        {
            return new EntityDefinition
            {
                Id = "tallowman",
                Name = "Tallowman",
                Archetype = "Waxbound",
                Threat = 2,
                Description = "Greasy, stooped, and always slightly too warm to the touch. It writes on walls with " +
                              "something that never fully dries, and it seems to enjoy being watched: the more " +
                              "attention you give it, the more it writes.",
                Strengths = new[] { "Leaves evidence that cannot be faked", "Becomes more active the longer a team observes it" },
                Weaknesses = new[] { "Very slow to start a hunt", "Its own residue betrays its position under UV" },
                PreferredAreas = new[] { "chapel", "study", "attic", "larder" },
                Ability = AbilityKind.WaxMark,
                AbilityText = "Tallow Script — writes a fresh marking on the nearest wall every time it is photographed.",
                RareBehaviour = "Leaves a full paragraph on one wall, in handwriting that matches a player's own notes.",
                HiddenBehaviour = "If nobody photographs it for five minutes it stops writing entirely and follows the team silently.",
                Personality = new PersonalityProfile
                {
                    Aggression = new FloatRange(0.22f, 0.45f),
                    Curiosity = new FloatRange(0.70f, 0.95f),
                    Mobility = new FloatRange(0.18f, 0.40f),
                    Territoriality = new FloatRange(0.55f, 0.80f),
                    Intelligence = new FloatRange(0.55f, 0.80f),
                    Patience = new FloatRange(0.78f, 0.98f),
                    Visibility = new FloatRange(0.55f, 0.80f),
                    InteractionRate = new FloatRange(0.70f, 0.92f),
                    HuntTendency = new FloatRange(0.22f, 0.42f),
                    PrefersIsolated = new FloatRange(0.10f, 0.30f)
                },
                Hunt = new HuntProfile
                {
                    RoamSpeed = 1.05f, HuntSpeed = 2.85f, HuntDuration = 46f, HuntCooldown = 120f,
                    LocksDoors = false, FailsLights = true, ChecksHidingSpots = false,
                    ReactsToEquipment = true, SpeedRamps = true, SwitchesTarget = false, SeesThroughWalls = false,
                    HearingRadius = 10f, SightRadius = 14f
                },
                Events = new EventBias { Ambient = 1.4f, Audio = 0.6f, Electrical = 0.8f, Movement = 0.9f, Manifest = 1.5f, Aggressive = 0.4f }
            }
            .Ev(EvidenceType.Script, Presence.Guaranteed)
            .Ev(EvidenceType.Ultraviolet, Presence.Guaranteed)
            .Ev(EvidenceType.Thermal, Presence.Conditional);
        }
    }
}
