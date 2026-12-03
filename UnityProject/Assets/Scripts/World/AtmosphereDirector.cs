using System.Collections.Generic;
using TillDie.Core;
using TillDie.UI;
using UnityEngine;
using UnityEngine.UI;

namespace TillDie.World
{
    /// <summary>
    /// Delivers the horror look cheaply: one shadowed directional moon, dense linear fog for depth,
    /// drifting ground mist quads, dust motes near the camera and a vignette. No post-processing
    /// package, no heavy volumetrics — it reads like volumetric fog at a fraction of the cost.
    /// </summary>
    public sealed class AtmosphereDirector : MonoBehaviour
    {
        private Light _moon;
        private Image _vignette;
        private readonly List<Transform> _mist = new List<Transform>();
        private ParticleSystem _dust;
        private float _mistTimer;
        private float _pulse;

        public void Initialize()
        {
            RenderSettings.fog = true;
            RenderSettings.fogMode = FogMode.Linear;
            RenderSettings.fogColor = new Color(0.045f, 0.05f, 0.062f);
            RenderSettings.fogStartDistance = 5f;
            RenderSettings.fogEndDistance = 36f;
            RenderSettings.ambientMode = UnityEngine.Rendering.AmbientMode.Flat;
            RenderSettings.ambientLight = new Color(0.075f, 0.085f, 0.11f);
            RenderSettings.skybox = null;

            GameObject moonGo = new GameObject("Moonlight");
            moonGo.transform.SetParent(transform, false);
            _moon = moonGo.AddComponent<Light>();
            _moon.type = LightType.Directional;
            _moon.color = new Color(0.55f, 0.62f, 0.85f);
            _moon.intensity = 0.32f;
            _moon.shadows = LightShadows.Soft;
            _moon.shadowStrength = 0.85f;
            moonGo.transform.rotation = Quaternion.Euler(38f, -34f, 0f);

            BuildVignette();
            BuildMist();
            GameSettings.ApplyQuality();
            ApplyPreset();
        }

        public void ApplyPreset()
        {
            if (_moon != null)
            {
                switch (GameSettings.Preset)
                {
                    case GraphicsPreset.Low:
                        _moon.shadows = LightShadows.None;
                        _moon.intensity = 0.22f;
                        break;
                    case GraphicsPreset.High:
                        _moon.shadows = LightShadows.Soft;
                        _moon.intensity = 0.38f;
                        break;
                    default:
                        _moon.shadows = LightShadows.Hard;
                        _moon.intensity = 0.30f;
                        break;
                }
            }

            for (int i = 0; i < _mist.Count; i++)
            {
                if (_mist[i] != null) _mist[i].gameObject.SetActive(GameSettings.Preset != GraphicsPreset.Low);
            }
            if (_dust != null)
            {
                ParticleSystem.EmissionModule emission = _dust.emission;
                emission.rateOverTime = GameSettings.Preset == GraphicsPreset.High ? 14f : 7f;
            }
        }

        private void BuildVignette()
        {
            Canvas canvas = UIB.CreateCanvas("AtmosphereCanvas", 4);
            canvas.transform.SetParent(transform, false);

            GameObject go = new GameObject("Vignette");
            go.transform.SetParent(canvas.transform, false);
            _vignette = go.AddComponent<Image>();
            _vignette.raycastTarget = false;
            _vignette.sprite = RadialSprite(256, 0.30f, 1.05f, 0.92f);
            RectTransform rt = _vignette.GetComponent<RectTransform>();
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = Vector2.zero;
            rt.offsetMax = Vector2.zero;
        }

        private static Sprite RadialSprite(int size, float inner, float outer, float maxAlpha)
        {
            Texture2D texture = new Texture2D(size, size, TextureFormat.RGBA32, false);
            Color[] pixels = new Color[size * size];
            float centre = size * 0.5f;
            for (int y = 0; y < size; y++)
            {
                for (int x = 0; x < size; x++)
                {
                    float dx = (x - centre) / centre;
                    float dy = (y - centre) / centre;
                    float distance = Mathf.Sqrt(dx * dx + dy * dy);
                    float alpha = Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(inner, outer, distance)) * maxAlpha;
                    pixels[y * size + x] = new Color(0f, 0f, 0f, alpha);
                }
            }
            texture.SetPixels(pixels);
            texture.Apply();
            return Sprite.Create(texture, new Rect(0f, 0f, size, size), new Vector2(0.5f, 0.5f));
        }

        private void BuildMist()
        {
            Material mistMaterial = MaterialLibrary.Get(SurfaceKind.Fabric, new Color(0.30f, 0.33f, 0.38f));
            if (mistMaterial.HasProperty("_Surface"))
            {
                mistMaterial.SetFloat("_Surface", 1f);
                mistMaterial.renderQueue = 3000;
            }

            for (int i = 0; i < 16; i++)
            {
                GameObject go = new GameObject("Mist_" + i);
                go.transform.SetParent(transform, false);
                MeshRenderer renderer = go.AddComponent<MeshRenderer>();
                MeshFilter filter = go.AddComponent<MeshFilter>();
                filter.sharedMesh = FlatQuad();
                renderer.sharedMaterial = mistMaterial;
                renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
                renderer.receiveShadows = false;
                go.transform.localScale = new Vector3(9f, 1f, 9f);
                go.transform.position = new Vector3(Random.Range(-14f, 14f), 0.35f, Random.Range(-14f, 14f));
                _mist.Add(go.transform);
            }
        }

        private static Mesh FlatQuad()
        {
            Mesh mesh = new Mesh();
            mesh.vertices = new[]
            {
                new Vector3(-0.5f, 0f, -0.5f), new Vector3(-0.5f, 0f, 0.5f),
                new Vector3(0.5f, 0f, 0.5f), new Vector3(0.5f, 0f, -0.5f)
            };
            mesh.uv = new[] { new Vector2(0f, 0f), new Vector2(0f, 1f), new Vector2(1f, 1f), new Vector2(1f, 0f) };
            mesh.normals = new[] { Vector3.up, Vector3.up, Vector3.up, Vector3.up };
            mesh.triangles = new[] { 0, 1, 2, 0, 2, 3 };
            mesh.RecalculateBounds();
            return mesh;
        }

        private void BuildDust(Transform parent)
        {
            GameObject go = new GameObject("Dust");
            go.transform.SetParent(parent, false);
            go.transform.localPosition = new Vector3(0f, 0f, 2.5f);

            _dust = go.AddComponent<ParticleSystem>();
            ParticleSystem.MainModule main = _dust.main;
            main.startLifetime = 7f;
            main.startSpeed = 0.05f;
            main.startSize = 0.02f;
            main.startColor = new Color(0.8f, 0.82f, 0.9f, 0.35f);
            main.maxParticles = 180;
            main.simulationSpace = ParticleSystemSimulationSpace.World;

            ParticleSystem.EmissionModule emission = _dust.emission;
            emission.rateOverTime = 8f;

            ParticleSystem.ShapeModule shape = _dust.shape;
            shape.shapeType = ParticleSystemShapeType.Box;
            shape.scale = new Vector3(9f, 4f, 9f);

            ParticleSystemRenderer renderer = go.GetComponent<ParticleSystemRenderer>();
            if (renderer != null) renderer.renderMode = ParticleSystemRenderMode.Billboard;

            _dust.Play();
        }

        private void Update()
        {
            Camera cam = Camera.main;
            if (cam != null && _dust == null)
            {
                BuildDust(cam.transform);
                ApplyPreset();
            }

            // Slow breathing fog so the air never looks static.
            _pulse += Time.deltaTime * 0.15f;
            RenderSettings.fogEndDistance = Mathf.Lerp(30f, 40f, (Mathf.Sin(_pulse) + 1f) * 0.5f);

            _mistTimer -= Time.deltaTime;
            if (_mistTimer > 0f) return;
            _mistTimer = 0.8f;

            if (cam == null) return;
            for (int i = 0; i < _mist.Count; i++)
            {
                Transform mist = _mist[i];
                if (mist == null) continue;
                Vector3 drift = new Vector3(Mathf.Sin(Time.time * 0.07f + i) * 0.35f, 0f,
                    Mathf.Cos(Time.time * 0.05f + i * 1.7f) * 0.35f) * Time.deltaTime * 0.8f;
                mist.position += drift;
                float distance = Vector3.Distance(mist.position, cam.transform.position);
                if (distance > 22f)
                {
                    mist.position = cam.transform.position + new Vector3(Random.Range(-12f, 12f), 0.35f, Random.Range(-12f, 12f));
                    mist.position = new Vector3(mist.position.x, 0.35f, mist.position.z);
                }
            }
        }

        public void SetSuffocating(bool value)
        {
            RenderSettings.fogEndDistance = value ? 18f : 36f;
            if (_vignette != null) _vignette.color = new Color(1f, 1f, 1f, value ? 1f : 1f);
        }
    }
}
