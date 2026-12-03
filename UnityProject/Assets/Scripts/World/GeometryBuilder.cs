using System.Collections.Generic;
using UnityEngine;

namespace TillDie.World
{
    /// <summary>
    /// Accumulates geometry into a few large meshes. A generated building is roughly a thousand
    /// quads; batched by surface type that becomes three or four draw calls instead of a thousand.
    /// </summary>
    public sealed class MeshCanvas
    {
        private readonly List<Vector3> _verts = new List<Vector3>(4096);
        private readonly List<Vector3> _normals = new List<Vector3>(4096);
        private readonly List<Vector2> _uvs = new List<Vector2>(4096);
        private readonly List<int> _tris = new List<int>(8192);

        public int VertexCount { get { return _verts.Count; } }

        public void Quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector2 uvA, Vector2 uvB, Vector2 uvC, Vector2 uvD)
        {
            int start = _verts.Count;
            Vector3 normal = Vector3.Cross(b - a, c - a).normalized;

            _verts.Add(a); _verts.Add(b); _verts.Add(c); _verts.Add(d);
            _normals.Add(normal); _normals.Add(normal); _normals.Add(normal); _normals.Add(normal);
            _uvs.Add(uvA); _uvs.Add(uvB); _uvs.Add(uvC); _uvs.Add(uvD);

            _tris.Add(start); _tris.Add(start + 1); _tris.Add(start + 2);
            _tris.Add(start); _tris.Add(start + 2); _tris.Add(start + 3);
        }

        /// <summary>Horizontal tile, facing up or down.</summary>
        public void Tile(Vector3 center, float size, float y, bool facingUp, float uvScale)
        {
            float h = size * 0.5f;
            Vector3 a = new Vector3(center.x - h, y, center.z - h);
            Vector3 b = new Vector3(center.x - h, y, center.z + h);
            Vector3 c = new Vector3(center.x + h, y, center.z + h);
            Vector3 d = new Vector3(center.x + h, y, center.z - h);
            float u0 = (center.x - h) * uvScale;
            float v0 = (center.z - h) * uvScale;
            float u1 = (center.x + h) * uvScale;
            float v1 = (center.z + h) * uvScale;

            if (facingUp) Quad(a, b, c, d, new Vector2(u0, v0), new Vector2(u0, v1), new Vector2(u1, v1), new Vector2(u1, v0));
            else Quad(d, c, b, a, new Vector2(u1, v0), new Vector2(u1, v1), new Vector2(u0, v1), new Vector2(u0, v0));
        }

        /// <summary>Thin vertical panel along an axis-aligned edge.</summary>
        public void Wall(Vector3 from, Vector3 to, float height, float thickness, float uvScale, float baseY = 0f)
        {
            Vector3 dir = (to - from);
            float length = dir.magnitude;
            if (length < 0.001f) return;
            Vector3 right = Vector3.Cross(Vector3.up, dir.normalized) * (thickness * 0.5f);

            Vector3 a = from - right + Vector3.up * baseY;
            Vector3 b = to - right + Vector3.up * baseY;
            Vector3 c = to + right + Vector3.up * (baseY + height);
            Vector3 d = from + right + Vector3.up * (baseY + height);

            Vector3 a2 = from + right + Vector3.up * baseY;
            Vector3 b2 = to + right + Vector3.up * baseY;
            Vector3 c2 = to - right + Vector3.up * (baseY + height);
            Vector3 d2 = from - right + Vector3.up * (baseY + height);

            float u = length * uvScale;
            float v = height * uvScale;

            Quad(a, b, c, d, new Vector2(0, 0), new Vector2(u, 0), new Vector2(u, v), new Vector2(0, v));
            Quad(a2, b2, c2, d2, new Vector2(u, 0), new Vector2(0, 0), new Vector2(0, v), new Vector2(u, v));
        }

        public GameObject Build(string name, Material material, Transform parent, bool withCollider)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);

            if (_verts.Count == 0) return go;

            Mesh mesh = new Mesh();
            mesh.name = name + "_mesh";
            if (_verts.Count > 65000) mesh.indexFormat = UnityEngine.Rendering.IndexFormat.UInt32;
            mesh.SetVertices(_verts);
            mesh.SetNormals(_normals);
            mesh.SetUVs(0, _uvs);
            mesh.SetTriangles(_tris, 0);
            mesh.RecalculateBounds();

            MeshFilter filter = go.AddComponent<MeshFilter>();
            filter.sharedMesh = mesh;
            MeshRenderer renderer = go.AddComponent<MeshRenderer>();
            renderer.sharedMaterial = material;
            renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.On;
            renderer.receiveShadows = true;

            if (withCollider)
            {
                MeshCollider collider = go.AddComponent<MeshCollider>();
                collider.sharedMesh = mesh;
            }

            return go;
        }
    }

    /// <summary>Primitive helpers used for props, doors and equipment models.</summary>
    public static class Geo
    {
        public static GameObject Box(Transform parent, string name, Vector3 localPos, Vector3 size, Material mat, bool collider)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = size;
            ApplyMaterial(go, mat);
            if (!collider) Object.Destroy(go.GetComponent<Collider>());
            return go;
        }

        public static GameObject Cylinder(Transform parent, string name, Vector3 localPos, float radius, float height, Material mat, bool collider)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = new Vector3(radius * 2f, height * 0.5f, radius * 2f);
            ApplyMaterial(go, mat);
            if (!collider) Object.Destroy(go.GetComponent<Collider>());
            return go;
        }

        public static GameObject Sphere(Transform parent, string name, Vector3 localPos, float radius, Material mat)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Sphere);
            go.name = name;
            go.transform.SetParent(parent, false);
            go.transform.localPosition = localPos;
            go.transform.localScale = Vector3.one * (radius * 2f);
            ApplyMaterial(go, mat);
            Object.Destroy(go.GetComponent<Collider>());
            return go;
        }

        private static void ApplyMaterial(GameObject go, Material mat)
        {
            if (mat == null) return;
            Renderer r = go.GetComponent<Renderer>();
            if (r != null) r.sharedMaterial = mat;
        }

        public static void SetLayerRecursive(GameObject go, int layer)
        {
            go.layer = layer;
            for (int i = 0; i < go.transform.childCount; i++)
            {
                SetLayerRecursive(go.transform.GetChild(i).gameObject, layer);
            }
        }
    }
}
