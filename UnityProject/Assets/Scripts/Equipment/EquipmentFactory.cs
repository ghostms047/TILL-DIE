using TillDie.Data;
using TillDie.Player;
using TillDie.World;
using UnityEngine;

namespace TillDie.Equipment
{
    /// <summary>
    /// Creates every tool from primitives at runtime: a body, a lens or screen, and a light where the
    /// item emits one. No prefabs, no imported models, and the same code path on every platform.
    /// </summary>
    public static class EquipmentFactory
    {
        public static EquipmentItem Create(EquipmentId id, PlayerRig owner, int slot)
        {
            EquipmentDefinition def = EquipmentCatalog.Get(id);
            GameObject root = new GameObject("Item_" + def.Name);
            root.transform.SetParent(owner != null ? owner.HandAnchor : null, false);
            root.transform.localPosition = Vector3.zero;
            root.transform.localRotation = Quaternion.Euler(0f, 0f, 0f);

            GameObject model = new GameObject("Model");
            model.transform.SetParent(root.transform, false);

            Material bodyMat = MaterialLibrary.Get(SurfaceKind.Metal, new Color(0.17f, 0.18f, 0.19f));
            Material darkMat = MaterialLibrary.Get(SurfaceKind.Fabric, new Color(0.10f, 0.10f, 0.11f));
            Material glassMat = MaterialLibrary.Unlit(new Color(0.35f, 0.62f, 0.55f));

            Light lamp = null;

            switch (def.Category)
            {
                case EquipmentCategory.Detector:
                    Geo.Box(model.transform, "Body", new Vector3(0f, 0f, 0.06f), new Vector3(0.13f, 0.16f, 0.05f), bodyMat, false);
                    Geo.Box(model.transform, "Screen", new Vector3(0f, 0.02f, 0.09f), new Vector3(0.09f, 0.06f, 0.01f), glassMat, false);
                    Geo.Box(model.transform, "Grip", new Vector3(0f, -0.11f, 0.02f), new Vector3(0.05f, 0.1f, 0.05f), darkMat, false);
                    break;

                case EquipmentCategory.Light:
                    Geo.Cylinder(model.transform, "Barrel", new Vector3(0f, -0.02f, 0.14f), 0.032f, 0.22f, bodyMat, false)
                        .transform.localRotation = Quaternion.Euler(90f, 0f, 0f);
                    Geo.Sphere(model.transform, "Lens", new Vector3(0f, -0.02f, 0.26f), 0.036f,
                        MaterialLibrary.Unlit(def.Id == EquipmentId.UvTorch
                            ? new Color(0.55f, 0.30f, 0.95f)
                            : new Color(1f, 0.95f, 0.80f)));
                    lamp = AddLight(root.transform, def);
                    break;

                case EquipmentCategory.Camera:
                    Geo.Box(model.transform, "Body", new Vector3(0f, 0f, 0.12f), new Vector3(0.11f, 0.09f, 0.16f), bodyMat, false);
                    Geo.Cylinder(model.transform, "Lens", new Vector3(0f, 0f, 0.22f), 0.035f, 0.06f, darkMat, false)
                        .transform.localRotation = Quaternion.Euler(90f, 0f, 0f);
                    Geo.Box(model.transform, "Grip", new Vector3(0f, -0.1f, 0.08f), new Vector3(0.04f, 0.09f, 0.05f), darkMat, false);
                    break;

                case EquipmentCategory.Recorder:
                    Geo.Box(model.transform, "Body", new Vector3(0f, 0f, 0.08f), new Vector3(0.12f, 0.05f, 0.16f), bodyMat, false);
                    Geo.Box(model.transform, "Grille", new Vector3(0f, 0f, 0.17f), new Vector3(0.08f, 0.035f, 0.01f), darkMat, false);
                    Geo.Sphere(model.transform, "LED", new Vector3(0.05f, 0.03f, 0.02f), 0.008f, glassMat);
                    break;

                case EquipmentCategory.Deployable:
                    Geo.Box(model.transform, "Head", new Vector3(0f, 0f, 0.04f), new Vector3(0.10f, 0.10f, 0.10f), bodyMat, false);
                    for (int i = 0; i < 3; i++)
                    {
                        float angle = i * 120f;
                        GameObject leg = Geo.Box(model.transform, "Leg" + i, new Vector3(0f, -0.08f, 0f),
                            new Vector3(0.015f, 0.18f, 0.015f), darkMat, false);
                        leg.transform.localRotation = Quaternion.Euler(0f, 0f, 22f + angle);
                    }
                    Geo.Sphere(model.transform, "Lamp", new Vector3(0f, 0.04f, 0.09f), 0.014f, glassMat);
                    break;

                default:
                    if (def.Id == EquipmentId.Ward)
                    {
                        Geo.Box(model.transform, "Plate", new Vector3(0f, 0f, 0.1f), new Vector3(0.14f, 0.2f, 0.015f),
                            MaterialLibrary.Get(SurfaceKind.Rust, new Color(0.38f, 0.30f, 0.18f)), false);
                    }
                    else
                    {
                        Geo.Box(model.transform, "Kit", new Vector3(0f, 0f, 0.08f), new Vector3(0.14f, 0.06f, 0.12f), bodyMat, false);
                        Geo.Cylinder(model.transform, "Chalk", new Vector3(0.05f, 0.03f, 0.1f), 0.012f, 0.08f,
                            MaterialLibrary.Unlit(new Color(0.9f, 0.9f, 0.86f)), false);
                    }
                    break;
            }

            EquipmentItem item = root.AddComponent<EquipmentItem>();
            item.Configure(def, owner, slot, lamp, model);
            return item;
        }

        private static Light AddLight(Transform parent, EquipmentDefinition def)
        {
            GameObject go = new GameObject("Beam");
            go.transform.SetParent(parent, false);
            go.transform.localPosition = new Vector3(0f, -0.02f, 0.27f);

            Light light = go.AddComponent<Light>();
            light.type = def.Id == EquipmentId.Emitter ? LightType.Point : LightType.Spot;
            light.spotAngle = def.Id == EquipmentId.StrongLight ? 42f : 62f;
            light.innerSpotAngle = 30f;
            light.range = def.LightRange > 0f ? def.LightRange : 12f;
            light.intensity = def.Id == EquipmentId.StrongLight ? 4.2f : 2.2f;
            light.shadows = LightShadows.None;
            light.color = def.Id == EquipmentId.UvTorch
                ? new Color(0.52f, 0.30f, 0.95f)
                : (def.Id == EquipmentId.Emitter ? new Color(0.5f, 0.9f, 1f) : new Color(1f, 0.95f, 0.85f));
            light.enabled = false;
            return light;
        }
    }
}
