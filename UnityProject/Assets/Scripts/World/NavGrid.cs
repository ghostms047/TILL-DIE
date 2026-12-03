using System.Collections.Generic;
using TillDie.Data;
using UnityEngine;

namespace TillDie.World
{
    /// <summary>
    /// Grid navigation for the ghost and for target validation. Everything is derived from the map
    /// definition, so no NavMesh bake is required and the Android build never needs the AI Navigation
    /// package.
    /// </summary>
    public sealed class NavGrid
    {
        public readonly int Width;
        public readonly int Height;
        public readonly float TileSize;

        /// <summary>When true doors do not block pathing (entities that walk through their own seals).</summary>
        public bool IgnoreDoorBlocks;

        private readonly bool[] _walkable;
        private readonly bool[] _doorBlocked;
        private readonly float[] _gScore;
        private readonly float[] _fScore;
        private readonly int[] _cameFrom;
        private readonly int[] _stamp;
        private int _currentStamp = 1;

        private readonly List<int> _open = new List<int>(256);
        private readonly HashSet<int> _openLookup = new HashSet<int>();
        private readonly List<Vector2Int> _result = new List<Vector2Int>(128);

        public NavGrid(MapDefinition map, float tileSize)
        {
            TileSize = tileSize;
            Width = map.Width;
            Height = map.Height;

            int total = Width * Height;
            _walkable = new bool[total];
            _doorBlocked = new bool[total];
            _gScore = new float[total];
            _fScore = new float[total];
            _cameFrom = new int[total];
            _stamp = new int[total];

            for (int y = 0; y < Height; y++)
            {
                for (int x = 0; x < Width; x++)
                {
                    _walkable[y * Width + x] = map.IsWalkable(x, y);
                }
            }
        }

        public Vector3 ToWorld(Vector2Int cell, float y = 0f)
        {
            return new Vector3((cell.x + 0.5f) * TileSize, y, (cell.y + 0.5f) * TileSize);
        }

        public Vector3 ToWorld(int x, int y, float height = 0f)
        {
            return new Vector3((x + 0.5f) * TileSize, height, (y + 0.5f) * TileSize);
        }

        public Vector2Int ToTile(Vector3 world)
        {
            return new Vector2Int(Mathf.FloorToInt(world.x / TileSize), Mathf.FloorToInt(world.z / TileSize));
        }

        public bool InBounds(int x, int y) { return x >= 0 && y >= 0 && x < Width && y < Height; }

        public bool IsWalkable(int x, int y)
        {
            if (!InBounds(x, y)) return false;
            int idx = y * Width + x;
            return _walkable[idx] && (IgnoreDoorBlocks || !_doorBlocked[idx]);
        }

        public bool IsWalkable(Vector2Int c) { return IsWalkable(c.x, c.y); }

        public void SetDoorBlocked(int x, int y, bool blocked)
        {
            if (!InBounds(x, y)) return;
            _doorBlocked[y * Width + x] = blocked;
        }

        public Vector2Int NearestWalkable(Vector2Int cell, int maxRadius = 8)
        {
            if (IsWalkable(cell)) return cell;
            for (int r = 1; r <= maxRadius; r++)
            {
                for (int dy = -r; dy <= r; dy++)
                {
                    for (int dx = -r; dx <= r; dx++)
                    {
                        if (Mathf.Abs(dx) != r && Mathf.Abs(dy) != r) continue;
                        int x = cell.x + dx;
                        int y = cell.y + dy;
                        if (IsWalkable(x, y)) return new Vector2Int(x, y);
                    }
                }
            }
            return cell;
        }

        /// <summary>Returns a path including the goal, or an empty list when unreachable.</summary>
        public List<Vector2Int> FindPath(Vector2Int from, Vector2Int to)
        {
            _result.Clear();
            from = NearestWalkable(from);
            to = NearestWalkable(to);
            if (!IsWalkable(from) || !IsWalkable(to)) return _result;
            if (from == to)
            {
                _result.Add(to);
                return _result;
            }

            _currentStamp++;
            _open.Clear();
            _openLookup.Clear();

            int startIdx = from.y * Width + from.x;
            int goalIdx = to.y * Width + to.x;

            _gScore[startIdx] = 0f;
            _fScore[startIdx] = Heuristic(from, to);
            _cameFrom[startIdx] = -1;
            _stamp[startIdx] = _currentStamp;
            Push(startIdx);

            int guard = 0;
            while (_open.Count > 0 && guard++ < 6000)
            {
                int current = Pop();
                if (current == goalIdx)
                {
                    Reconstruct(current);
                    return _result;
                }

                int cx = current % Width;
                int cy = current / Width;

                for (int i = 0; i < 8; i++)
                {
                    int nx = cx + DirX[i];
                    int ny = cy + DirY[i];
                    if (!IsWalkable(nx, ny)) continue;
                    if (DirX[i] != 0 && DirY[i] != 0)
                    {
                        // No corner cutting: both orthogonal neighbours must be clear.
                        if (!IsWalkable(cx + DirX[i], cy) || !IsWalkable(cx, cy + DirY[i])) continue;
                    }

                    int ni = ny * Width + nx;
                    float step = (DirX[i] != 0 && DirY[i] != 0) ? 1.4142f : 1f;
                    float tentative = _gScore[current] + step;

                    if (_stamp[ni] != _currentStamp)
                    {
                        _stamp[ni] = _currentStamp;
                        _gScore[ni] = float.MaxValue;
                        _cameFrom[ni] = -1;
                    }

                    if (tentative < _gScore[ni])
                    {
                        _gScore[ni] = tentative;
                        _cameFrom[ni] = current;
                        _fScore[ni] = tentative + Heuristic(new Vector2Int(nx, ny), to);
                        Push(ni);
                    }
                }
            }

            return _result;
        }

        private void Reconstruct(int idx)
        {
            int guard = 0;
            while (idx >= 0 && guard++ < 4096)
            {
                _result.Add(new Vector2Int(idx % Width, idx / Width));
                idx = _cameFrom[idx];
            }
            _result.Reverse();
        }

        private float Heuristic(Vector2Int a, Vector2Int b)
        {
            int dx = Mathf.Abs(a.x - b.x);
            int dy = Mathf.Abs(a.y - b.y);
            return (dx + dy) + (1.4142f - 2f) * Mathf.Min(dx, dy);
        }

        private static readonly int[] DirX = { 1, -1, 0, 0, 1, 1, -1, -1 };
        private static readonly int[] DirY = { 0, 0, 1, -1, 1, -1, 1, -1 };

        private void Push(int idx)
        {
            if (!_openLookup.Add(idx)) return;
            _open.Add(idx);
            int i = _open.Count - 1;
            while (i > 0)
            {
                int parent = (i - 1) / 2;
                if (_fScore[_open[parent]] <= _fScore[_open[i]]) break;
                int tmp = _open[parent];
                _open[parent] = _open[i];
                _open[i] = tmp;
                i = parent;
            }
        }

        private int Pop()
        {
            int best = _open[0];
            int last = _open.Count - 1;
            _open[0] = _open[last];
            _open.RemoveAt(last);
            _openLookup.Remove(best);

            int i = 0;
            while (true)
            {
                int l = i * 2 + 1;
                int r = l + 1;
                int smallest = i;
                if (l < _open.Count && _fScore[_open[l]] < _fScore[_open[smallest]]) smallest = l;
                if (r < _open.Count && _fScore[_open[r]] < _fScore[_open[smallest]]) smallest = r;
                if (smallest == i) break;
                int tmp = _open[i];
                _open[i] = _open[smallest];
                _open[smallest] = tmp;
                i = smallest;
            }

            return best;
        }

        /// <summary>Walkability-based line of sight, used for noise, sight and the ghost's "watched" check.</summary>
        public bool HasLineOfSight(Vector3 a, Vector3 b, int layerMask)
        {
            Vector3 start = a + Vector3.up * 1.2f;
            Vector3 end = b + Vector3.up * 1.2f;
            return !Physics.Linecast(start, end, layerMask, QueryTriggerInteraction.Ignore);
        }

        public float Distance(Vector2Int a, Vector2Int b)
        {
            return Vector2.Distance(new Vector2(a.x, a.y), new Vector2(b.x, b.y)) * TileSize;
        }
    }
}
