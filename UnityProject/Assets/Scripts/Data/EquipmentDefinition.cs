using System.Collections.Generic;

namespace TillDie.Data
{
    public enum EquipmentId
    {
        FieldMeter = 0,
        ThermalProbe = 1,
        SpiritRadio = 2,
        UvTorch = 3,
        Camera = 4,
        VideoCamera = 5,
        MotionSensor = 6,
        FieldRecorder = 7,
        ChalkKit = 8,
        ParanormalSensor = 9,
        Flashlight = 10,
        StrongLight = 11,
        Ward = 12,
        Emitter = 13
    }

    public enum EquipmentCategory
    {
        Detector = 0,
        Light = 1,
        Camera = 2,
        Recorder = 3,
        Deployable = 4,
        Support = 5
    }

    public sealed class EquipmentDefinition
    {
        public EquipmentId Id;
        public string Name;
        public string Description;
        public EquipmentCategory Category;
        public float Battery;          // 0 means no battery (passive)
        public float DrainPerSecond;   // when active
        public float PassiveDrain;     // when left on the floor
        public int UnlockLevel = 1;
        public int Price;
        public EvidenceType? Produces;
        public bool Deployable;
        public bool EmitsLight;
        public float LightRange = 12f;

        public EquipmentDefinition(EquipmentId id, string name, string description, EquipmentCategory category,
            float battery, float drain, int unlockLevel, int price, EvidenceType? produces)
        {
            Id = id; Name = name; Description = description; Category = category;
            Battery = battery; DrainPerSecond = drain; UnlockLevel = unlockLevel; Price = price; Produces = produces;
        }
    }

    public static class EquipmentCatalog
    {
        public static readonly List<EquipmentDefinition> All = new List<EquipmentDefinition>
        {
            new EquipmentDefinition(EquipmentId.Flashlight, "Hand Torch", "A weak but reliable beam. Batteries last, which is the whole point.", EquipmentCategory.Light, 100f, 0.42f, 1, 0, null)
                { EmitsLight = true, LightRange = 11f },

            new EquipmentDefinition(EquipmentId.FieldMeter, "Field Meter", "Five-bar electromagnetic meter. Bars four and five mean something is standing close.", EquipmentCategory.Detector, 100f, 0.55f, 1, 0, EvidenceType.Electromagnetic),

            new EquipmentDefinition(EquipmentId.ThermalProbe, "Thermal Probe", "Contactless thermometer with a slow refresh. Readings that stay below eight degrees are not weather.", EquipmentCategory.Detector, 100f, 0.35f, 1, 0, EvidenceType.Thermal),

            new EquipmentDefinition(EquipmentId.SpiritRadio, "Spirit Radio", "Sweeps dead bands. Ask a question, wait, and listen for an answer that is not a sweep.", EquipmentCategory.Recorder, 100f, 0.62f, 1, 0, EvidenceType.Radio)
                { Deployable = true },

            new EquipmentDefinition(EquipmentId.UvTorch, "UV Torch", "Reveals residue the eye cannot see: handprints, drag marks, old spill.", EquipmentCategory.Light, 80f, 0.70f, 1, 0, EvidenceType.Ultraviolet)
                { EmitsLight = true, LightRange = 6f },

            new EquipmentDefinition(EquipmentId.Camera, "Still Camera", "Photographs what is actually in front of you. Flash frightens some entities into hiding.", EquipmentCategory.Camera, 90f, 0.25f, 1, 0, EvidenceType.Visual),

            new EquipmentDefinition(EquipmentId.VideoCamera, "Video Camera", "Records movement, and records the building moving things. Heavy on battery when recording.", EquipmentCategory.Camera, 100f, 0.85f, 2, 350, EvidenceType.Reaction),

            new EquipmentDefinition(EquipmentId.FieldRecorder, "Field Recorder", "Captures residual sound. Play it back somewhere quiet and you will hear the room instead.", EquipmentCategory.Recorder, 100f, 0.30f, 2, 300, EvidenceType.Residual)
                { Deployable = true },

            new EquipmentDefinition(EquipmentId.ChalkKit, "Chalk Kit", "Marks a surface and copies whatever is written there. Also erases curses.", EquipmentCategory.Support, 0f, 0f, 2, 250, EvidenceType.Script),

            new EquipmentDefinition(EquipmentId.MotionSensor, "Motion Sensor", "A tripwire for empty air. If it fires on a rhythm, write it down.", EquipmentCategory.Deployable, 100f, 0.18f, 3, 420, EvidenceType.Motion)
                { Deployable = true },

            new EquipmentDefinition(EquipmentId.ParanormalSensor, "Paranormal Sensor", "Reads the pressure a presence puts on a room. Points toward it, badly.", EquipmentCategory.Detector, 100f, 0.60f, 3, 480, null),

            new EquipmentDefinition(EquipmentId.StrongLight, "Strong Torch", "A dense beam that most entities dislike being pointed at. Burns battery fast.", EquipmentCategory.Light, 100f, 1.55f, 4, 600, null)
                { EmitsLight = true, LightRange = 20f },

            new EquipmentDefinition(EquipmentId.Ward, "Ward", "A consecrated plate. Costs nothing but must be re-placed, and some entities do not care.", EquipmentCategory.Support, 0f, 0f, 5, 700, null)
                { Deployable = true },

            new EquipmentDefinition(EquipmentId.Emitter, "Resonance Emitter", "Experimental. Broadcasts a frequency that forces manifestations, at a price.", EquipmentCategory.Support, 100f, 2.20f, 7, 1200, null)
                { EmitsLight = true, LightRange = 4f, Deployable = true }
        };

        public static EquipmentDefinition Get(EquipmentId id)
        {
            for (int i = 0; i < All.Count; i++)
            {
                if (All[i].Id == id) return All[i];
            }
            return All[0];
        }

        public static string Name(EquipmentId id) { return Get(id).Name; }

        public static EquipmentId? ForEvidence(EvidenceType type)
        {
            for (int i = 0; i < All.Count; i++)
            {
                if (All[i].Produces.HasValue && All[i].Produces.Value == type) return All[i].Id;
            }
            return null;
        }
    }
}
