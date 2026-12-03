using System.Collections.Generic;
using TillDie.Data;
using UnityEngine;

namespace TillDie.World
{
    public sealed class Room
    {
        public int Index;
        public string Name;
        public bool Corridor;
        public bool Wet;
        public bool Upstairs;
        public RectInt Bounds;
        public Vector3 Center;
        public readonly List<Vector2Int> Cells = new List<Vector2Int>();
        public readonly List<LightFixture> Lights = new List<LightFixture>();
        public readonly List<HidingSpot> HidingSpots = new List<HidingSpot>();
        public readonly List<Vector2Int> PropCells = new List<Vector2Int>();

        public bool Contains(Vector3 world, float tileSize)
        {
            int x = Mathf.FloorToInt(world.x / tileSize);
            int y = Mathf.FloorToInt(world.z / tileSize);
            return Bounds.Contains(new Vector2Int(x, y));
        }

        public int LightCount
        {
            get
            {
                int on = 0;
                for (int i = 0; i < Lights.Count; i++)
                {
                    if (Lights[i].IsOn) on++;
                }
                return on;
            }
        }
    }
}
