using System.Collections.Generic;
using TillDie.Data;
using TillDie.World;
using UnityEngine;

namespace TillDie.AI
{
    /// <summary>
    /// Builds each entity's body from primitives so the game ships no character meshes. Proportions,
    /// posture, colour and eye count come from the entity id, which gives every one of the eighteen a
    /// recognisable silhouette without any imported art.
    /// </summary>
    public sealed class GhostVisuals : MonoBehaviour
    {
        public EntityDefinition Definition;
        public bool Visible { get; private set; }

        private readonly List<Renderer> _renderers = new List<Renderer>();
        private readonly List<Light> _lights = new List<Light>();
        private Transform _body;
        private float _manifestTimer;
        private float _phase;
        private float _baseScale = 1f;

        public void Build(EntityDefinition def)
        {
            Definition = def;
            _baseScale = 0.92f + (def.Threat - 2) * 0.045f;

            GameObject root = new GameObject("Body");
            _body = root.transform;
            _body.SetParent(transform, false);

            Color tint = TintFor(def.Id);
            Material shroud = MaterialLibrary.Get(SurfaceKind.Fabric, tint);
            Material skin = MaterialLibrary.Get(SurfaceKind.Plaster, tint * 1.25f);
            Material eyes = MaterialLibrary.Unlit(EyeColorFor(def.Id));

            int style = Mathf.Abs(def.Id.GetHashCode()) % 5;

            // Torso: a tapered shroud, not a human model.
            GameObject torso = Geo.Cylinder(_body, "Shroud", new Vector3(0f, 0.95f, 0f), 0.34f, 1.35f, shroud, false);
            torso.transform.localScale = new Vector3(0.62f, 0.68f, 0.62f);

            GameObject head = Geo.Sphere(_body, "Head", new Vector3(0f, 1.72f, 0f), 0.20f, skin);
            head.transform.localScale = new Vector3(0.36f, 0.42f, 0.36f);

            switch (style)
            {
                case 0:
                    Geo.Box(_body, "Veil", new Vector3(0f, 1.55f, 0.02f), new Vector3(0.4f, 0.85f, 0.06f), shroud, false);
                    break;
                case 1:
                    Geo.Box(_body, "Crown", new Vector3(0f, 1.92f, 0f), new Vector3(0.3f, 0.06f, 0.3f), shroud, false);
                    break;
                case 2:
                    Geo.Cylinder(_body, "Skirt", new Vector3(0f, 0.35f, 0f), 0.45f, 0.7f, shroud, false);
                    break;
                case 3:
                    Geo.Box(_body, "Chain", new Vector3(0.3f, 0.9f, 0.1f), new Vector3(0.05f, 1.1f, 0.05f), skin, false);
                    break;
                default:
                    Geo.Box(_body, "Shawl", new Vector3(0f, 1.45f, 0f), new Vector3(0.55f, 0.28f, 0.35f), shroud, false);
                    break;
            }

            int eyeCount = 2 + (Mathf.Abs(def.Id.GetHashCode() / 7) % 2);
            for (int i = 0; i < eyeCount; i++)
            {
                float offset = (i - (eyeCount - 1) * 0.5f) * 0.09f;
                GameObject eye = Geo.Sphere(_body, "Eye" + i, new Vector3(offset, 1.74f, 0.16f), 0.032f, eyes);
                eye.transform.localScale = new Vector3(0.05f, 0.035f, 0.03f);
            }

            GameObject auraGo = new GameObject("Aura");
            auraGo.transform.SetParent(_body, false);
            auraGo.transform.localPosition = new Vector3(0f, 1.3f, 0f);
            Light aura = auraGo.AddComponent<Light>();
            aura.type = LightType.Point;
            aura.color = EyeColorFor(def.Id);
            aura.range = 4.5f;
            aura.intensity = 0.9f;
            aura.shadows = LightShadows.None;
            _lights.Add(aura);

            _renderers.AddRange(GetComponentsInChildren<Renderer>(true));
            SetVisible(false);
        }

        public void SetVisible(bool visible)
        {
            Visible = visible;
            for (int i = 0; i < _renderers.Count; i++)
            {
                if (_renderers[i] != null) _renderers[i].enabled = visible;
            }
            for (int i = 0; i < _lights.Count; i++)
            {
                if (_lights[i] != null) _lights[i].enabled = visible;
            }
        }

        public void Manifest(float seconds)
        {
            _manifestTimer = seconds;
            SetVisible(true);
            if (_body != null) _body.localScale = Vector3.one * (_baseScale * 0.82f);
        }

        public void Vanish()
        {
            _manifestTimer = 0f;
            SetVisible(false);
        }

        public void ForceHide()
        {
            _manifestTimer = 0f;
            SetVisible(false);
        }

        private void Update()
        {
            if (_body == null) return;

            if (_manifestTimer > 0f)
            {
                _manifestTimer -= Time.deltaTime;
                if (_manifestTimer <= 0f) SetVisible(false);
            }

            _phase += Time.deltaTime;
            float breathe = 1f + Mathf.Sin(_phase * 1.6f) * 0.015f;
            _body.localScale = Vector3.one * (_baseScale * breathe);
            _body.localPosition = new Vector3(0f, Mathf.Sin(_phase * 0.9f) * 0.02f, 0f);

            for (int i = 0; i < _lights.Count; i++)
            {
                if (_lights[i] != null) _lights[i].intensity = 0.75f + Mathf.Sin(_phase * 6.2f) * 0.2f;
            }
        }

        private static Color TintFor(string id)
        {
            switch (id)
            {
                case "mirrorveil": return new Color(0.20f, 0.22f, 0.26f);
                case "hushling": return new Color(0.24f, 0.23f, 0.21f);
                case "cindermonk": return new Color(0.30f, 0.17f, 0.10f);
                case "sumpwalker": return new Color(0.14f, 0.20f, 0.19f);
                case "greywarden": return new Color(0.20f, 0.21f, 0.24f);
                case "tallowman": return new Color(0.31f, 0.28f, 0.21f);
                case "ninthguest": return new Color(0.22f, 0.18f, 0.22f);
                case "kelpwife": return new Color(0.12f, 0.22f, 0.23f);
                case "ledgerwraith": return new Color(0.24f, 0.22f, 0.19f);
                case "palecourier": return new Color(0.32f, 0.32f, 0.31f);
                case "ironsmith": return new Color(0.23f, 0.20f, 0.18f);
                case "veilchild": return new Color(0.26f, 0.25f, 0.30f);
                case "sallowchoir": return new Color(0.21f, 0.22f, 0.20f);
                case "nulltenant": return new Color(0.09f, 0.10f, 0.12f);
                case "thornwidow": return new Color(0.17f, 0.15f, 0.14f);
                case "glasssaint": return new Color(0.28f, 0.31f, 0.34f);
                case "hollowregistrar": return new Color(0.19f, 0.18f, 0.16f);
                case "redmatron": return new Color(0.27f, 0.11f, 0.11f);
                default: return new Color(0.22f, 0.22f, 0.24f);
            }
        }

        private static Color EyeColorFor(string id)
        {
            switch (id)
            {
                case "cindermonk": return new Color(1f, 0.42f, 0.13f);
                case "kelpwife": return new Color(0.35f, 0.9f, 0.85f);
                case "nulltenant": return new Color(0.5f, 0.75f, 1f);
                case "redmatron": return new Color(1f, 0.16f, 0.12f);
                case "tallowman": return new Color(1f, 0.78f, 0.30f);
                case "glasssaint": return new Color(0.7f, 0.9f, 1f);
                case "thornwidow": return new Color(0.85f, 0.95f, 0.6f);
                case "mirrorveil": return new Color(0.8f, 0.85f, 1f);
                default: return new Color(0.92f, 0.94f, 0.98f);
            }
        }
    }
}
