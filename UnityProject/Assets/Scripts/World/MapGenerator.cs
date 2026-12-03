using System.Collections.Generic;
using TillDie.Core;
using TillDie.Data;
using UnityEngine;

namespace TillDie.World
{
    public sealed class GeneratedWorld
    {
        public Transform Root;
        public Room[] Rooms;
        public Door[] Doors;
        public LightFixture[] Lights;
        public HidingSpot[] HidingSpots;
        public MovableProp[] Props;
        public BreakerBox Breaker;
        public ExtractionZone Extraction;
        public NavGrid Nav;
        public int GhostRoomIndex;
        public Vector3 GhostRoomCenter;
        public Vector3 PlayerSpawn;
        public float CeilingHeight = 2.75f;
        public Vector3[] GhostAnchors;
    }

    /// <summary>
    /// Turns an authored MapDefinition into a playable building. Geometry is batched into three
    /// meshes, props stay individual so they can move, and the navigation grid comes from the same
    /// room data the walls do, so walls and paths can never disagree.
    /// </summary>
    public static partial class MapGenerator
    {
        public const float TileSize = 1f;
        public const float WallHeight = 2.75f;
        public const float WallThickness = 0.16f;

        private struct Palette
        {
            public SurfaceKind Wall;
            public SurfaceKind Floor;
            public SurfaceKind Ceiling;
            public Color WallTint;
            public Color FloorTint;
            public Color CeilingTint;
            public Color LampColor;
        }

        private static Palette PaletteFor(string mapId)
        {
            switch (mapId)
            {
                case "pinewoodmotel":
                    return new Palette
                    {
                        Wall = SurfaceKind.Plaster, Floor = SurfaceKind.Carpet, Ceiling = SurfaceKind.Ceiling,
                        WallTint = new Color(0.42f, 0.40f, 0.35f), FloorTint = new Color(0.30f, 0.22f, 0.20f),
                        CeilingTint = new Color(0.33f, 0.32f, 0.29f), LampColor = new Color(1f, 0.80f, 0.58f)
                    };
                case "hearthcabin":
                    return new Palette
                    {
                        Wall = SurfaceKind.WoodFloor, Floor = SurfaceKind.WoodFloor, Ceiling = SurfaceKind.Ceiling,
                        WallTint = new Color(0.30f, 0.21f, 0.15f), FloorTint = new Color(0.34f, 0.24f, 0.17f),
                        CeilingTint = new Color(0.26f, 0.20f, 0.16f), LampColor = new Color(1f, 0.72f, 0.42f)
                    };
                case "ashfieldschool":
                    return new Palette
                    {
                        Wall = SurfaceKind.Plaster, Floor = SurfaceKind.Tile, Ceiling = SurfaceKind.Ceiling,
                        WallTint = new Color(0.36f, 0.38f, 0.32f), FloorTint = new Color(0.28f, 0.30f, 0.29f),
                        CeilingTint = new Color(0.32f, 0.34f, 0.31f), LampColor = new Color(0.88f, 0.94f, 1f)
                    };
                case "mercyward":
                    return new Palette
                    {
                        Wall = SurfaceKind.Tile, Floor = SurfaceKind.Tile, Ceiling = SurfaceKind.Ceiling,
                        WallTint = new Color(0.40f, 0.44f, 0.43f), FloorTint = new Color(0.30f, 0.34f, 0.34f),
                        CeilingTint = new Color(0.36f, 0.39f, 0.38f), LampColor = new Color(0.82f, 0.95f, 0.95f)
                    };
                case "docknine":
                    return new Palette
                    {
                        Wall = SurfaceKind.Concrete, Floor = SurfaceKind.Concrete, Ceiling = SurfaceKind.Metal,
                        WallTint = new Color(0.27f, 0.27f, 0.26f), FloorTint = new Color(0.24f, 0.24f, 0.23f),
                        CeilingTint = new Color(0.22f, 0.23f, 0.24f), LampColor = new Color(1f, 0.86f, 0.62f)
                    };
                case "sublevel4":
                    return new Palette
                    {
                        Wall = SurfaceKind.Concrete, Floor = SurfaceKind.Concrete, Ceiling = SurfaceKind.Metal,
                        WallTint = new Color(0.22f, 0.24f, 0.26f), FloorTint = new Color(0.19f, 0.21f, 0.23f),
                        CeilingTint = new Color(0.17f, 0.19f, 0.21f), LampColor = new Color(0.72f, 0.88f, 1f)
                    };
                case "veyraapartments":
                    return new Palette
                    {
                        Wall = SurfaceKind.Brick, Floor = SurfaceKind.WoodFloor, Ceiling = SurfaceKind.Ceiling,
                        WallTint = new Color(0.34f, 0.29f, 0.26f), FloorTint = new Color(0.30f, 0.23f, 0.18f),
                        CeilingTint = new Color(0.30f, 0.28f, 0.26f), LampColor = new Color(1f, 0.78f, 0.55f)
                    };
                default:
                    return new Palette
                    {
                        Wall = SurfaceKind.Brick, Floor = SurfaceKind.WoodFloor, Ceiling = SurfaceKind.Ceiling,
                        WallTint = new Color(0.36f, 0.27f, 0.22f), FloorTint = new Color(0.31f, 0.22f, 0.16f),
                        CeilingTint = new Color(0.30f, 0.28f, 0.26f), LampColor = new Color(1f, 0.80f, 0.56f)
                    };
            }
        }

        public static GeneratedWorld Generate(MapDefinition map, EntityDefinition entity, int seed, Transform parent)
        {
            map.Build();
            System.Random rng = new System.Random(seed);

            GameObject rootGo = new GameObject("World_" + map.Id);
            if (parent != null) rootGo.transform.SetParent(parent, false);

            GeneratedWorld world = new GeneratedWorld();
            world.Root = rootGo.transform;

            Palette palette = PaletteFor(map.Id);
            Material wallMat = MaterialLibrary.Get(palette.Wall, palette.WallTint);
            Material floorMat = MaterialLibrary.Get(palette.Floor, palette.FloorTint);
            Material ceilMat = MaterialLibrary.Get(palette.Ceiling, palette.CeilingTint);

            BuildShell(map, rootGo.transform, wallMat, floorMat, ceilMat);
            BuildRooms(map, world);
            BuildNav(map, world);

            Game.Nav = world.Nav;

            BuildLights(map, world, rng, palette.LampColor);
            BuildDoors(map, world);
            BuildFurniture(map, world, rng);
            BuildExtraction(map, world);
            BuildBreaker(map, world);

            ChooseGhostRoom(map, world, entity, rng);

            world.PlayerSpawn = world.Nav.ToWorld(map.Spawn, 0.1f);
            return world;
        }

        private static void BuildShell(MapDefinition map, Transform parent, Material wallMat, Material floorMat, Material ceilMat)
        {
            MeshCanvas floors = new MeshCanvas();
            MeshCanvas walls = new MeshCanvas();
            MeshCanvas ceilings = new MeshCanvas();

            float half = WallHeight * 0.5f;
            for (int y = 0; y < map.Height; y++)
            {
                for (int x = 0; x < map.Width; x++)
                {
                    if (map.IsWalkable(x, y))
                    {
                        Vector3 centre = new Vector3((x + 0.5f) * TileSize, 0f, (y + 0.5f) * TileSize);
                        floors.Tile(centre, TileSize, 0f, true, 0.75f);
                        ceilings.Tile(centre, TileSize, WallHeight, false, 0.6f);
                        continue;
                    }

                    for (int d = 0; d < 4; d++)
                    {
                        int nx = x + DirX[d];
                        int ny = y + DirY[d];
                        if (!map.IsWalkable(nx, ny)) continue;

                        Vector3 from, to;
                        if (DirX[d] == 1) { from = new Vector3((x + 1) * TileSize, 0f, y * TileSize); to = new Vector3((x + 1) * TileSize, 0f, (y + 1) * TileSize); }
                        else if (DirX[d] == -1) { from = new Vector3(x * TileSize, 0f, y * TileSize); to = new Vector3(x * TileSize, 0f, (y + 1) * TileSize); }
                        else if (DirY[d] == 1) { from = new Vector3(x * TileSize, 0f, (y + 1) * TileSize); to = new Vector3((x + 1) * TileSize, 0f, (y + 1) * TileSize); }
                        else { from = new Vector3(x * TileSize, 0f, y * TileSize); to = new Vector3((x + 1) * TileSize, 0f, y * TileSize); }

                        walls.Wall(from, to, WallHeight, WallThickness, 0.85f);
                    }
                }
            }

            GameObject floorGo = floors.Build("Floors", floorMat, parent, true);
            GameObject ceilGo = ceilings.Build("Ceilings", ceilMat, parent, true);
            GameObject wallGo = walls.Build("Walls", wallMat, parent, true);

            MeshRenderer ceilRenderer = ceilGo.GetComponent<MeshRenderer>();
            if (ceilRenderer != null) ceilRenderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            MeshRenderer floorRenderer = floorGo.GetComponent<MeshRenderer>();
            if (floorRenderer != null) floorRenderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;

            Debug.Log("[TILL DIE] Shell built: " + (floors.VertexCount + walls.VertexCount + ceilings.VertexCount) +
                      " vertices in 3 draw calls (half=" + half.ToString("0.00") + ").");
        }

        private static readonly int[] DirX = { 1, -1, 0, 0 };
        private static readonly int[] DirY = { 0, 0, 1, -1 };

        private static void BuildRooms(MapDefinition map, GeneratedWorld world)
        {
            int count = map.Rooms.Count;
            world.Rooms = new Room[count];
            for (int i = 0; i < count; i++)
            {
                RoomRect rect = map.Rooms[i];
                Room room = new Room
                {
                    Index = i,
                    Name = rect.Name,
                    Corridor = rect.Corridor,
                    Wet = rect.Wet,
                    Upstairs = rect.Upstairs,
                    Bounds = new RectInt(rect.X, rect.Y, rect.W, rect.H),
                    Center = new Vector3((rect.X + rect.W * 0.5f) * TileSize, 0f, (rect.Y + rect.H * 0.5f) * TileSize)
                };
                room.Cells.AddRange(map.CellsInRoom(i, true));
                world.Rooms[i] = room;
            }
        }

        private static void BuildNav(MapDefinition map, GeneratedWorld world)
        {
            world.Nav = new NavGrid(map, TileSize);
        }

        private static void ChooseGhostRoom(MapDefinition map, GeneratedWorld world, EntityDefinition entity, System.Random rng)
        {
            List<int> candidates = new List<int>();
            List<int> preferred = new List<int>();

            for (int i = 0; i < world.Rooms.Length; i++)
            {
                Room room = world.Rooms[i];
                if (room.Cells.Count < 8) continue;
                candidates.Add(i);
                if (entity != null && !room.Corridor && entity.MatchesArea(room.Name)) preferred.Add(i);
            }

            int chosen;
            if (preferred.Count > 0 && rng.NextDouble() < 0.85) chosen = preferred[rng.Next(preferred.Count)];
            else if (candidates.Count > 0) chosen = candidates[rng.Next(candidates.Count)];
            else chosen = 0;

            world.GhostRoomIndex = chosen;
            world.GhostRoomCenter = world.Rooms.Length > chosen ? world.Rooms[chosen].Center : Vector3.zero;

            List<Vector3> anchors = new List<Vector3>(3);
            anchors.Add(world.GhostRoomCenter);
            for (int i = 0; i < candidates.Count && anchors.Count < 3; i++)
            {
                int idx = candidates[(chosen + 1 + i) % candidates.Count];
                if (idx == chosen) continue;
                anchors.Add(world.Rooms[idx].Center);
            }
            world.GhostAnchors = anchors.ToArray();
        }

        private static void BuildLights(MapDefinition map, GeneratedWorld world, System.Random rng, Color lampColor)
        {
            List<LightFixture> lights = new List<LightFixture>();
            int budget = GameSettings.Preset == GraphicsPreset.Low ? 12 : (GameSettings.Preset == GraphicsPreset.High ? 20 : 16);
            int netId = 0;

            for (int r = 0; r < world.Rooms.Length && lights.Count < budget; r++)
            {
                Room room = world.Rooms[r];
                int wanted = Mathf.Clamp(room.Cells.Count / 14, 1, 3);
                List<Vector2Int> cells = new List<Vector2Int>(room.Cells);
                if (cells.Count == 0) continue;

                for (int i = 0; i < wanted && lights.Count < budget; i++)
                {
                    Vector2Int cell = cells[rng.Next(cells.Count)];
                    Vector3 position = new Vector3((cell.x + 0.5f) * TileSize, WallHeight - 0.28f, (cell.y + 0.5f) * TileSize);

                    GameObject lampGo = new GameObject("Lamp_" + netId);
                    lampGo.transform.SetParent(world.Root, false);
                    lampGo.transform.position = position;

                    GameObject bulb = Geo.Sphere(lampGo.transform, "Bulb", Vector3.zero, 0.11f,
                        MaterialLibrary.Unlit(lampColor));
                    Renderer bulbRenderer = bulb.GetComponent<Renderer>();

                    Geo.Cylinder(lampGo.transform, "Shade", new Vector3(0f, 0.06f, 0f), 0.22f, 0.06f,
                        MaterialLibrary.Get(SurfaceKind.Metal, new Color(0.18f, 0.18f, 0.19f)), false);

                    Light light = lampGo.AddComponent<Light>();
                    light.type = LightType.Point;
                    light.color = lampColor;
                    light.intensity = 2.1f;
                    light.range = 7.5f;
                    light.shadows = LightShadows.None;
                    light.renderMode = LightRenderMode.ForceVertex;

                    LightFixture fixture = lampGo.AddComponent<LightFixture>();
                    fixture.Configure(netId, cell, r, light, bulbRenderer, lampColor, 2.1f);
                    lights.Add(fixture);
                    room.Lights.Add(fixture);
                    netId++;
                }
            }

            world.Lights = lights.ToArray();
        }

        private static void BuildDoors(MapDefinition map, GeneratedWorld world)
        {
            List<Door> doors = new List<Door>();
            Material frameMat = MaterialLibrary.Get(SurfaceKind.WoodFloor, new Color(0.24f, 0.18f, 0.14f));
            Material leafMat = MaterialLibrary.Get(SurfaceKind.WoodFloor, new Color(0.32f, 0.24f, 0.18f));

            for (int i = 0; i < map.DoorTiles.Count; i++)
            {
                Vector2Int cell = map.DoorTiles[i];
                Vector3 basePos = new Vector3(cell.x * TileSize, 0f, (cell.y + 0.5f) * TileSize);

                GameObject doorGo = new GameObject("Door_" + i);
                doorGo.transform.SetParent(world.Root, false);
                doorGo.transform.position = basePos;

                Geo.Box(doorGo.transform, "Lintel", new Vector3(0.5f, WallHeight - 0.12f, 0f),
                    new Vector3(0.18f, 0.24f, TileSize), frameMat, false);

                GameObject hinge = new GameObject("Hinge");
                hinge.transform.SetParent(doorGo.transform, false);
                hinge.transform.localPosition = new Vector3(0.5f, 0f, -TileSize * 0.5f + 0.06f);

                GameObject leaf = Geo.Box(hinge.transform, "Leaf", new Vector3(0f, WallHeight * 0.5f, TileSize * 0.5f - 0.06f),
                    new Vector3(0.06f, WallHeight - 0.24f, TileSize - 0.14f), leafMat, true);
                if (leaf != null)
                {
                    Rigidbody body = leaf.GetComponent<Rigidbody>();
                    if (body != null) Object.Destroy(body);
                }

                AudioSource source = doorGo.AddComponent<AudioSource>();
                source.spatialBlend = 1f;
                source.rolloffMode = AudioRolloffMode.Linear;
                source.maxDistance = 22f;
                source.playOnAwake = false;

                Door door = doorGo.AddComponent<Door>();
                door.Configure(i, cell, hinge.transform, source);
                doors.Add(door);
            }

            world.Doors = doors.ToArray();
        }
    }
}
