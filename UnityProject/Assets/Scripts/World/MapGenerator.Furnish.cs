using System.Collections.Generic;
using TillDie.Data;
using UnityEngine;

namespace TillDie.World
{
    public static partial class MapGenerator
    {
        private static void BuildFurniture(MapDefinition map, GeneratedWorld world, System.Random rng)
        {
            Material wood = MaterialLibrary.Get(SurfaceKind.WoodFloor, new Color(0.30f, 0.22f, 0.17f));
            Material fabric = MaterialLibrary.Get(SurfaceKind.Fabric, new Color(0.22f, 0.21f, 0.24f));
            Material metal = MaterialLibrary.Get(SurfaceKind.Metal, new Color(0.26f, 0.27f, 0.28f));
            Material rust = MaterialLibrary.Get(SurfaceKind.Rust, new Color(0.34f, 0.24f, 0.18f));

            List<MovableProp> props = new List<MovableProp>();
            List<HidingSpot> spots = new List<HidingSpot>();
            int propId = 0;
            int spotId = 0;

            for (int r = 0; r < world.Rooms.Length; r++)
            {
                Room room = world.Rooms[r];
                if (room.Cells.Count == 0) continue;

                // --- hiding spot -------------------------------------------------------------
                if (room.Cells.Count >= 10)
                {
                    int wanted = room.Cells.Count > 26 ? 2 : 1;
                    for (int i = 0; i < wanted; i++)
                    {
                        Vector2Int cell = CornerCell(map, room, rng, i);
                        if (cell.x < 0) break;
                        Vector3 pos = new Vector3((cell.x + 0.5f) * TileSize, 0f, (cell.y + 0.5f) * TileSize);

                        GameObject go = new GameObject("Hiding_" + spotId);
                        go.transform.SetParent(world.Root, false);
                        go.transform.position = pos;

                        Geo.Box(go.transform, "Body", new Vector3(0f, 1.05f, 0f), new Vector3(1.4f, 2.1f, 0.62f), wood, true);
                        Geo.Box(go.transform, "DoorPanel", new Vector3(0f, 1.05f, 0.33f), new Vector3(1.3f, 1.95f, 0.06f), fabric, false);

                        HidingSpot spot = go.AddComponent<HidingSpot>();
                        spot.NetId = spotId;
                        spot.RoomIndex = r;
                        spots.Add(spot);
                        room.HidingSpots.Add(spot);
                        spotId++;
                    }
                }

                // --- props -------------------------------------------------------------------
                int propCount = Mathf.Clamp(room.Cells.Count / 12, 1, 4);
                for (int i = 0; i < propCount; i++)
                {
                    Vector2Int cell = room.Cells[rng.Next(room.Cells.Count)];
                    Vector3 pos = new Vector3((cell.x + 0.5f) * TileSize, 0f, (cell.y + 0.5f) * TileSize);

                    GameObject go = new GameObject("Prop_" + propId);
                    go.transform.SetParent(world.Root, false);
                    go.transform.position = pos;
                    go.transform.rotation = Quaternion.Euler(0f, rng.Next(0, 360), 0f);

                    int kind = rng.Next(0, 4);
                    Material mat = kind == 2 ? rust : (kind == 3 ? metal : wood);
                    BuildPropVisual(go.transform, kind, mat, fabric);

                    BoxCollider collider = go.AddComponent<BoxCollider>();
                    collider.size = new Vector3(0.9f, 1.0f, 0.9f);
                    collider.center = new Vector3(0f, 0.5f, 0f);

                    Rigidbody body = go.AddComponent<Rigidbody>();
                    body.isKinematic = true;
                    body.mass = 6f;

                    AudioSource source = go.AddComponent<AudioSource>();
                    source.spatialBlend = 1f;
                    source.maxDistance = 16f;
                    source.playOnAwake = false;

                    MovableProp prop = go.AddComponent<MovableProp>();
                    prop.NetId = propId;
                    prop.RoomIndex = r;
                    prop.Bind(source, body);
                    props.Add(prop);
                    room.PropCells.Add(cell);
                    propId++;
                }

                // --- window ------------------------------------------------------------------
                if (!room.Corridor && room.Cells.Count >= 14)
                {
                    BuildWindow(map, world, room, rng, metal);
                }
            }

            world.Props = props.ToArray();
            world.HidingSpots = spots.ToArray();
        }

        private static void BuildPropVisual(Transform parent, int kind, Material mat, Material fabric)
        {
            switch (kind)
            {
                case 1: // chair
                    Geo.Box(parent, "Seat", new Vector3(0f, 0.45f, 0f), new Vector3(0.52f, 0.08f, 0.5f), mat, false);
                    Geo.Box(parent, "Back", new Vector3(0f, 0.78f, -0.22f), new Vector3(0.52f, 0.6f, 0.07f), mat, false);
                    Geo.Box(parent, "Legs", new Vector3(0f, 0.22f, 0f), new Vector3(0.42f, 0.44f, 0.42f), fabric, false);
                    break;
                case 2: // barrel
                    Geo.Cylinder(parent, "Barrel", new Vector3(0f, 0.5f, 0f), 0.34f, 1.0f, mat, false);
                    break;
                case 3: // cabinet
                    Geo.Box(parent, "Cabinet", new Vector3(0f, 0.55f, 0f), new Vector3(0.85f, 1.1f, 0.45f), mat, false);
                    break;
                default: // crate
                    Geo.Box(parent, "Crate", new Vector3(0f, 0.35f, 0f), new Vector3(0.7f, 0.7f, 0.7f), mat, false);
                    break;
            }
        }

        private static void BuildWindow(MapDefinition map, GeneratedWorld world, Room room, System.Random rng, Material metal)
        {
            for (int attempt = 0; attempt < 24; attempt++)
            {
                Vector2Int cell = room.Cells[rng.Next(room.Cells.Count)];
                if (map.IsWalkable(cell.x, cell.y + 1)) continue;

                Vector3 pos = new Vector3((cell.x + 0.5f) * TileSize, 1.55f, (cell.y + 1) * TileSize - 0.05f);
                GameObject go = new GameObject("Window");
                go.transform.SetParent(world.Root, false);
                go.transform.position = pos;

                Material glass = MaterialLibrary.Get(SurfaceKind.Glass, new Color(0.13f, 0.16f, 0.20f));
                Geo.Box(go.transform, "Pane", Vector3.zero, new Vector3(0.9f, 0.95f, 0.04f), glass, false);
                Geo.Box(go.transform, "FrameV", new Vector3(0f, 0f, 0.03f), new Vector3(0.05f, 1.0f, 0.05f), metal, false);
                Geo.Box(go.transform, "FrameH", new Vector3(0f, 0f, 0.03f), new Vector3(0.95f, 0.05f, 0.05f), metal, false);
                return;
            }
        }

        private static Vector2Int CornerCell(MapDefinition map, Room room, System.Random rng, int index)
        {
            List<Vector2Int> candidates = new List<Vector2Int>();
            for (int i = 0; i < room.Cells.Count; i++)
            {
                Vector2Int c = room.Cells[i];
                int solidNeighbours = 0;
                if (!map.IsWalkable(c.x + 1, c.y)) solidNeighbours++;
                if (!map.IsWalkable(c.x - 1, c.y)) solidNeighbours++;
                if (!map.IsWalkable(c.x, c.y + 1)) solidNeighbours++;
                if (!map.IsWalkable(c.x, c.y - 1)) solidNeighbours++;
                if (solidNeighbours >= 2) candidates.Add(c);
            }
            if (candidates.Count == 0) candidates = room.Cells;
            if (candidates.Count == 0) return new Vector2Int(-1, -1);
            return candidates[rng.Next(candidates.Count)];
        }

        private static void BuildExtraction(MapDefinition map, GeneratedWorld world)
        {
            Vector3 pos = new Vector3((map.Extraction.x + 0.5f) * TileSize, 0f, (map.Extraction.y + 0.5f) * TileSize);

            GameObject root = new GameObject("Extraction");
            root.transform.SetParent(world.Root, false);
            root.transform.position = pos;

            Material vanMat = MaterialLibrary.Get(SurfaceKind.Metal, new Color(0.30f, 0.32f, 0.30f));
            Geo.Box(root.transform, "VanBody", new Vector3(2.3f, 1.05f, 0f), new Vector3(2.1f, 1.9f, 3.4f), vanMat, false);
            Geo.Box(root.transform, "Beacon", new Vector3(0f, 2.15f, 1.2f), new Vector3(0.3f, 0.16f, 0.3f),
                MaterialLibrary.Unlit(new Color(1f, 0.35f, 0.15f)), false);

            GameObject lampGo = new GameObject("ExtractionLight");
            lampGo.transform.SetParent(root.transform, false);
            lampGo.transform.localPosition = new Vector3(0f, 2.1f, 0f);
            Light light = lampGo.AddComponent<Light>();
            light.type = LightType.Point;
            light.color = new Color(1f, 0.55f, 0.25f);
            light.intensity = 2.4f;
            light.range = 8f;

            ExtractionZone zone = root.AddComponent<ExtractionZone>();
            zone.Radius = 3f;
            world.Extraction = zone;
        }

        private static void BuildBreaker(MapDefinition map, GeneratedWorld world)
        {
            Vector3 pos = new Vector3((map.Breaker.x + 0.5f) * TileSize, 1.45f, (map.Breaker.y + 0.5f) * TileSize);
            GameObject go = new GameObject("Breaker");
            go.transform.SetParent(world.Root, false);
            go.transform.position = pos;

            Material boxMat = MaterialLibrary.Get(SurfaceKind.Metal, new Color(0.33f, 0.34f, 0.32f));
            Geo.Box(go.transform, "Box", Vector3.zero, new Vector3(0.6f, 0.8f, 0.2f), boxMat, false);
            Geo.Box(go.transform, "Lever", new Vector3(0f, -0.25f, 0.16f), new Vector3(0.1f, 0.3f, 0.08f),
                MaterialLibrary.Unlit(new Color(0.9f, 0.8f, 0.35f)), false);

            BoxCollider collider = go.AddComponent<BoxCollider>();
            collider.size = new Vector3(0.8f, 1f, 0.5f);

            BreakerBox breaker = go.AddComponent<BreakerBox>();
            breaker.Tile = map.Breaker;
            world.Breaker = breaker;
        }
    }
}
