using System.Collections.Generic;
using UnityEngine;

namespace TillDie.World
{
    public enum SurfaceKind
    {
        Plaster,
        Brick,
        WoodFloor,
        Concrete,
        Tile,
        Carpet,
        Metal,
        Fabric,
        Glass,
        Dirt,
        Rust,
        Ceiling
    }

    /// <summary>
    /// All surface art is generated at runtime: layered value noise for grain, then a tint. This
    /// keeps the repository free of binary assets and lets the same palette serve every location
    /// while each one still gets its own tint and scale.
    /// </summary>
    public static class MaterialLibrary
    {
        private const int TextureSize = 128;
        private static readonly Dictionary<int, Material> Cache = new Dictionary<int, Material>();
        private static Shader _lit;
        private static bool _shaderWarned;

        public static Shader Lit
        {
            get
            {
                if (_lit != null) return _lit;
                _lit = Shader.Find("Universal Render Pipeline/Lit");
                if (_lit == null) _lit = Shader.Find("Standard");
                if (_lit == null) _lit = Shader.Find("Diffuse");
                if (_lit == null && !_shaderWarned)
                {
                    _shaderWarned = true;
                    Debug.LogWarning("[TILL DIE] No lit shader found. Assign the URP asset in Project Settings > Graphics.");
                }
                return _lit;
            }
        }

        public static Material Unlit(Color color)
        {
            Shader s = Shader.Find("Universal Render Pipeline/Unlit");
            if (s == null) s = Shader.Find("Unlit/Color");
            Material m = new Material(s != null ? s : Lit);
            if (m.HasProperty("_BaseColor")) m.SetColor("_BaseColor", color);
            if (m.HasProperty("_Color")) m.SetColor("_Color", color);
            return m;
        }

        public static Material Get(SurfaceKind kind, Color tint, float tileScale = 1f)
        {
            int key = ((int)kind * 1000) + Mathf.RoundToInt(tint.r * 9) * 100 +
                      Mathf.RoundToInt(tint.g * 9) * 10 + Mathf.RoundToInt(tint.b * 9);
            Material cached;
            if (Cache.TryGetValue(key, out cached) && cached != null) return cached;

            Material mat = new Material(Lit);
            mat.name = kind + "_procedural";
            Texture2D tex = BuildTexture(kind, tint);
            tex.wrapMode = TextureWrapMode.Repeat;
            tex.filterMode = FilterMode.Bilinear;
            tex.anisoLevel = 2;

            if (mat.HasProperty("_BaseMap")) mat.SetTexture("_BaseMap", tex);
            if (mat.HasProperty("_BaseColor")) mat.SetColor("_BaseColor", tint);
            if (mat.HasProperty("_Color")) mat.SetColor("_Color", tint);
            if (mat.HasProperty("_MainTex")) mat.SetTexture("_MainTex", tex);
            if (mat.HasProperty("_Smoothness")) mat.SetFloat("_Smoothness", kind == SurfaceKind.Metal ? 0.55f : 0.12f);
            if (mat.HasProperty("_Metallic")) mat.SetFloat("_Metallic", kind == SurfaceKind.Metal ? 0.6f : 0f);

            Cache[key] = mat;
            return mat;
        }

        public static Texture2D BuildTexture(SurfaceKind kind, Color tint)
        {
            Texture2D tex = new Texture2D(TextureSize, TextureSize, TextureFormat.RGBA32, true);
            Color[] pixels = new Color[TextureSize * TextureSize];
            Vector2 seed = new Vector2(Random.value * 100f, Random.value * 100f);

            for (int y = 0; y < TextureSize; y++)
            {
                for (int x = 0; x < TextureSize; x++)
                {
                    float u = x / (float)TextureSize;
                    float v = y / (float)TextureSize;
                    float grain = 0f;

                    switch (kind)
                    {
                        case SurfaceKind.Brick:
                            grain = BrickPattern(u, v);
                            break;
                        case SurfaceKind.WoodFloor:
                            grain = WoodPattern(u, v);
                            break;
                        case SurfaceKind.Tile:
                            grain = TilePattern(u, v, 8);
                            break;
                        case SurfaceKind.Concrete:
                            grain = Noise(u * 6f + seed.x, v * 6f + seed.y) * 0.22f + Stains(u, v) * 0.2f;
                            break;
                        case SurfaceKind.Carpet:
                            grain = Noise(u * 40f, v * 40f) * 0.3f;
                            break;
                        case SurfaceKind.Metal:
                            grain = Mathf.Abs(Mathf.Sin((u + v) * 90f)) * 0.06f + Noise(u * 12f, v * 12f) * 0.12f;
                            break;
                        case SurfaceKind.Rust:
                            grain = Stains(u, v) * 0.45f + Noise(u * 20f, v * 20f) * 0.2f;
                            break;
                        case SurfaceKind.Fabric:
                            grain = Noise(u * 60f, v * 60f) * 0.22f;
                            break;
                        case SurfaceKind.Glass:
                            grain = Noise(u * 4f, v * 4f) * 0.04f;
                            break;
                        case SurfaceKind.Dirt:
                            grain = Noise(u * 8f, v * 8f) * 0.35f;
                            break;
                        case SurfaceKind.Ceiling:
                            grain = Noise(u * 5f, v * 5f) * 0.14f + Stains(u, v) * 0.3f;
                            break;
                        default:
                            grain = Noise(u * 8f, v * 8f) * 0.16f + Stains(u, v) * 0.12f;
                            break;
                    }

                    float mul = 1f + (grain - 0.5f);
                    pixels[y * TextureSize + x] = new Color(
                        Mathf.Clamp01(tint.r * mul),
                        Mathf.Clamp01(tint.g * mul),
                        Mathf.Clamp01(tint.b * mul), 1f);
                }
            }

            tex.SetPixels(pixels);
            tex.Apply(true, false);
            return tex;
        }

        private static float BrickPattern(float u, float v)
        {
            float row = Mathf.Floor(v * 12f);
            float offset = (row % 2f) * 0.5f;
            float bx = Mathf.Repeat(u * 5f + offset, 1f);
            float by = Mathf.Repeat(v * 12f, 1f);
            float mortar = (bx < 0.06f || by < 0.12f) ? 0.55f : 0.0f;
            return 0.35f + Noise(u * 30f, v * 30f) * 0.2f + mortar;
        }

        private static float WoodPattern(float u, float v)
        {
            float plank = Mathf.Floor(v * 9f);
            float seam = Mathf.Repeat(v * 9f, 1f) < 0.05f ? -0.3f : 0f;
            float grain = Mathf.Sin((u * 26f) + Noise(plank * 3.1f, v * 2f) * 6f) * 0.06f;
            return 0.5f + grain + seam + Noise(u * 50f, v * 50f) * 0.08f;
        }

        private static float TilePattern(float u, float v, int count)
        {
            float gx = Mathf.Repeat(u * count, 1f);
            float gy = Mathf.Repeat(v * count, 1f);
            bool grout = gx < 0.08f || gy < 0.08f;
            return grout ? 0.15f : 0.6f + Noise(u * 40f, v * 40f) * 0.1f;
        }

        private static float Stains(float u, float v)
        {
            float n = Noise(u * 3.2f + 11.3f, v * 3.2f + 7.7f);
            return Mathf.Pow(Mathf.Clamp01(n), 3f);
        }

        private static float Noise(float x, float y)
        {
            float fx = Mathf.Floor(x);
            float fy = Mathf.Floor(y);
            float tx = x - fx;
            float ty = y - fy;
            tx = tx * tx * (3f - 2f * tx);
            ty = ty * ty * (3f - 2f * ty);

            float a = Hash(fx, fy);
            float b = Hash(fx + 1f, fy);
            float c = Hash(fx, fy + 1f);
            float d = Hash(fx + 1f, fy + 1f);

            return Mathf.Lerp(Mathf.Lerp(a, b, tx), Mathf.Lerp(c, d, tx), ty);
        }

        private static float Hash(float x, float y)
        {
            float h = Mathf.Sin(x * 127.1f + y * 311.7f) * 43758.5453f;
            return h - Mathf.Floor(h);
        }

        public static void ClearCache()
        {
            Cache.Clear();
        }
    }
}
