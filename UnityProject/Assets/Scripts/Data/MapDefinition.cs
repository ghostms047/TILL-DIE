using System.Collections.Generic;
using UnityEngine;

namespace TillDie.Data
{
    public enum FeatureKind
    {
        None = 0,
        Door,
        Light,
        HidingSpot,
        Prop,
        Extraction,
        Breaker,
        GhostAnchor
    }

    /// <summary>A single authored room or corridor inside a location.</summary>
    public sealed class RoomRect
    {
        public string Name;
        public int X;
        public int Y;
        public int W;
        public int H;
        public bool Corridor;
        public bool Wet;
        public bool Upstairs;

        public RoomRect(string name, int x, int y, int w, int h)
        {
            Name = name; X = x; Y = y; W = w; H = h;
        }

        public RoomRect Corr() { Corridor = true; return this; }
        public RoomRect Damp() { Wet = true; return this; }
        public RoomRect Upper() { Upstairs = true; return this; }

        public int Area { get { return W * H; } }
        public Vector2Int Center { get { return new Vector2Int(X + W / 2, Y + H / 2); } }
        public int MaxX { get { return X + W - 1; } }
        public int MaxY { get { return Y + H - 1; } }
    }

    /// <summary>
    /// An investigation location. Rooms are authored explicitly; doorways between two rooms are
    /// carved automatically at the midpoint of whatever thin wall they share, which guarantees every
    /// room is reachable without hand-placing a single grid character.
    /// </summary>
    public sealed class MapDefinition
    {
        public string Id;
        public string DisplayName;
        public string Description;
        public string Ambience = "ambient_house";
        public int BaseThreat = 1;
        public int Width = 32;
        public int Height = 22;

        public readonly List<RoomRect> Rooms = new List<RoomRect>();
        public Vector2Int Extraction = new Vector2Int(1, 1);
        public Vector2Int Breaker = new Vector2Int(2, 2);

        [System.NonSerialized] public bool[] IsFloor;
        [System.NonSerialized] public int[] RoomId;
        [System.NonSerialized] public FeatureKind[] Features;
        [System.NonSerialized] public List<Vector2Int> Floors = new List<Vector2Int>();
        [System.NonSerialized] public List<Vector2Int> DoorTiles = new List<Vector2Int>();
        [System.NonSerialized] public Vector2Int Spawn;
        [System.NonSerialized] public bool Built;

        public MapDefinition(string id, string displayName, string description, string ambience, int width, int height)
        {
            Id = id;
            DisplayName = displayName;
            Description = description;
            Ambience = ambience;
            Width = width;
            Height = height;
        }

        public MapDefinition Add(string name, int x, int y, int w, int h)
        {
            Rooms.Add(new RoomRect(name, x, y, w, h));
            return this;
        }

        public MapDefinition AddCorridor(string name, int x, int y, int w, int h)
        {
            Rooms.Add(new RoomRect(name, x, y, w, h).Corr());
            return this;
        }

        public MapDefinition Wet(string roomName)
        {
            for (int i = 0; i < Rooms.Count; i++)
            {
                if (Rooms[i].Name == roomName) Rooms[i].Damp();
            }
            return this;
        }

        public MapDefinition At(Vector2Int extraction, Vector2Int breaker)
        {
            Extraction = extraction;
            Breaker = breaker;
            return this;
        }

        public int RoomCount { get { return Rooms.Count; } }

        public string RoomName(int index)
        {
            if (index < 0 || Rooms.Count == 0) return "Outside";
            if (index >= Rooms.Count) return "Room " + (index + 1);
            return Rooms[index].Name;
        }

        public int Index(int x, int y) { return y * Width + x; }

        public bool InBounds(int x, int y) { return x >= 0 && y >= 0 && x < Width && y < Height; }

        public bool IsWalkable(int x, int y)
        {
            if (!InBounds(x, y)) return false;
            return IsFloor[y * Width + x];
        }

        public int RoomAt(int x, int y)
        {
            if (!InBounds(x, y)) return -1;
            return RoomId[y * Width + x];
        }

        public void Build()
        {
            if (Built) return;
            Built = true;

            int total = Width * Height;
            IsFloor = new bool[total];
            RoomId = new int[total];
            Features = new FeatureKind[total];
            for (int i = 0; i < total; i++) RoomId[i] = -1;

            for (int r = 0; r < Rooms.Count; r++)
            {
                RoomRect rr = Rooms[r];
                for (int y = rr.Y; y <= rr.MaxY; y++)
                {
                    for (int x = rr.X; x <= rr.MaxX; x++)
                    {
                        if (!InBounds(x, y)) continue;
                        int idx = Index(x, y);
                        IsFloor[idx] = true;
                        if (!rr.Corridor) RoomId[idx] = r;
                        else if (RoomId[idx] < 0) RoomId[idx] = r;
                    }
                }
            }

            Floors.Clear();
            for (int y = 0; y < Height; y++)
            {
                for (int x = 0; x < Width; x++)
                {
                    if (IsFloor[Index(x, y)]) Floors.Add(new Vector2Int(x, y));
                }
            }

            DoorTiles.Clear();
            CarveDoorways();
            PlaceFeature(Breaker, FeatureKind.Breaker);
            PlaceFeature(Extraction, FeatureKind.Extraction);

            if (IsWalkable(Extraction.x, Extraction.y)) Spawn = Extraction;
            else Spawn = Floors.Count > 0 ? Floors[0] : Vector2Int.zero;
        }

        private void PlaceFeature(Vector2Int cell, FeatureKind kind)
        {
            if (!IsWalkable(cell.x, cell.y)) return;
            Features[Index(cell.x, cell.y)] = kind;
        }

        /// <summary>
        /// For every pair of rooms separated by exactly one solid tile, carve a doorway at the middle
        /// of the shared wall. Deterministic, so a location is identical every time it is loaded.
        /// </summary>
        private void CarveDoorways()
        {
            int roomCount = Rooms.Count;
            for (int a = 0; a < roomCount; a++)
            {
                for (int b = a + 1; b < roomCount; b++)
                {
                    RoomRect ra = Rooms[a];
                    RoomRect rb = Rooms[b];
                    if (!RectsNear(ra, rb)) continue;

                    List<Vector2Int> candidates = new List<Vector2Int>();
                    int x0 = Mathf.Max(0, Mathf.Min(ra.X, rb.X) - 1);
                    int x1 = Mathf.Min(Width - 1, Mathf.Max(ra.MaxX, rb.MaxX) + 1);
                    int y0 = Mathf.Max(0, Mathf.Min(ra.Y, rb.Y) - 1);
                    int y1 = Mathf.Min(Height - 1, Mathf.Max(ra.MaxY, rb.MaxY) + 1);

                    for (int y = y0; y <= y1; y++)
                    {
                        for (int x = x0; x <= x1; x++)
                        {
                            if (IsWalkable(x, y)) continue;
                            int left = TileRoom(x - 1, y);
                            int right = TileRoom(x + 1, y);
                            int down = TileRoom(x, y - 1);
                            int up = TileRoom(x, y + 1);

                            bool hOk = Matches(left, a, b) && Matches(right, a, b) && IsWalkable(x - 1, y) && IsWalkable(x + 1, y);
                            bool vOk = Matches(down, a, b) && Matches(up, a, b) && IsWalkable(x, y - 1) && IsWalkable(x, y + 1);
                            if (hOk || vOk) candidates.Add(new Vector2Int(x, y));
                        }
                    }

                    if (candidates.Count == 0) continue;
                    Vector2Int door = candidates[candidates.Count / 2];
                    int idx = Index(door.x, door.y);
                    IsFloor[idx] = true;
                    RoomId[idx] = -1;
                    Features[idx] = FeatureKind.Door;
                    DoorTiles.Add(door);
                }
            }
        }

        private bool RectsNear(RoomRect a, RoomRect b)
        {
            int gapX = Mathf.Max(0, Mathf.Max(a.X, b.X) - Mathf.Min(a.MaxX, b.MaxX) - 1);
            int gapY = Mathf.Max(0, Mathf.Max(a.Y, b.Y) - Mathf.Min(a.MaxY, b.MaxY) - 1);
            return gapX <= 1 && gapY <= 1 && !(gapX == 0 && gapY == 0);
        }

        private int TileRoom(int x, int y)
        {
            if (!InBounds(x, y)) return -2;
            return RoomId[Index(x, y)];
        }

        private static bool Matches(int roomId, int a, int b)
        {
            return roomId == a || roomId == b;
        }

        /// <summary>Cells sampled inside a room, avoiding door tiles.</summary>
        public List<Vector2Int> CellsInRoom(int roomIndex, bool shrinkEdges)
        {
            List<Vector2Int> result = new List<Vector2Int>();
            for (int i = 0; i < Floors.Count; i++)
            {
                Vector2Int c = Floors[i];
                if (RoomId[Index(c.x, c.y)] != roomIndex) continue;
                if (shrinkEdges && (c.x == 0 || c.y == 0 || c.x == Width - 1 || c.y == Height - 1)) continue;
                if (Features[Index(c.x, c.y)] != FeatureKind.None) continue;
                result.Add(c);
            }
            return result;
        }

        public Vector2Int RandomCell(System.Random rng, bool allowDoorTiles)
        {
            for (int attempt = 0; attempt < 64; attempt++)
            {
                Vector2Int c = Floors[rng.Next(Floors.Count)];
                if (allowDoorTiles || Features[Index(c.x, c.y)] != FeatureKind.Door) return c;
            }
            return Floors.Count > 0 ? Floors[0] : Vector2Int.zero;
        }
    }
}
