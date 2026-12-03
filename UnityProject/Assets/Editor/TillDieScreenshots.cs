using System;
using System.Collections.Generic;
using System.IO;
using TillDie.AI;
using TillDie.Core;
using TillDie.Data;
using TillDie.World;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace TillDie.EditorTools
{
    /// <summary>
    /// Renders real screenshots of the actual game content: the generated buildings with their own
    /// lamps, doors, props and atmosphere, plus every entity body. Nothing here fakes geometry —
    /// it calls the same MapGenerator and GhostVisuals the game uses, then reads the camera's pixels.
    /// Output lands in Screenshots/ at the project root, ready to post.
    /// </summary>
    public static class TillDieScreenshots
    {
        private const int Width = 1600;
        private const int Height = 900;
        private const string OutputFolder = "Screenshots";

        private static readonly string[] MapIds =
        {
            "pinewoodmotel", "mercyward", "sublevel4", "veyraapartments"
        };

        [MenuItem("TILL DIE/Capture Screenshots")]
        public static void CaptureAll()
        {
            if (EditorApplication.isPlaying)
            {
                Debug.LogWarning("[TILL DIE] Exit play mode before capturing world screenshots.");
                return;
            }

            string root = Path.Combine(Directory.GetCurrentDirectory(), OutputFolder);
            Directory.CreateDirectory(root);
            _shotIndex = 0;

            bool fog = RenderSettings.fog;
            FogMode fogMode = RenderSettings.fogMode;
            Color fogColor = RenderSettings.fogColor;
            float fogStart = RenderSettings.fogStartDistance;
            float fogEnd = RenderSettings.fogEndDistance;
            AmbientMode ambientMode = RenderSettings.ambientMode;
            Color ambient = RenderSettings.ambientLight;
            Material skybox = RenderSettings.skybox;

            int written = 0;
            try
            {
                EditorSceneManager.NewScene(NewSceneSetup.EmptyScene, NewSceneMode.Single);
                ApplyNightAtmosphere();

                for (int i = 0; i < MapIds.Length; i++)
                {
                    MapDefinition map = FindMap(MapIds[i]);
                    if (map == null) continue;
                    EntityDefinition entity = EntityDatabase.All[i % EntityDatabase.All.Count];

                    GameObject worldRoot;
                    GeneratedWorld world = BuildWorld(map, entity, 4242 + i * 97, out worldRoot);
                    if (world == null || worldRoot == null) continue;

                    written += CaptureWorldViews(map, entity, world, root);
                    UnityEngine.Object.DestroyImmediate(worldRoot);
                }

                written += CaptureLineup(root, 4, 5);
                written += CapturePortraits(root);
            }
            catch (Exception error)
            {
                Debug.LogError("[TILL DIE] Screenshot capture stopped: " + error);
            }
            finally
            {
                RenderSettings.fog = fog;
                RenderSettings.fogMode = fogMode;
                RenderSettings.fogColor = fogColor;
                RenderSettings.fogStartDistance = fogStart;
                RenderSettings.fogEndDistance = fogEnd;
                RenderSettings.ambientMode = ambientMode;
                RenderSettings.ambientLight = ambient;
                RenderSettings.skybox = skybox;
                EditorSceneManager.NewScene(NewSceneSetup.EmptyScene, NewSceneMode.Single);
                AssetDatabase.Refresh();
            }

            Debug.Log("[TILL DIE] " + written + " screenshots written to " + root);
            if (written > 0) EditorUtility.RevealInFinder(root);
        }

        /// <summary>
        /// The HUD and menus are built at runtime, so they cannot be rendered from edit mode.
        /// This arms the runtime driver and enters play mode; it saves the real main menu and exits.
        /// </summary>
        [MenuItem("TILL DIE/Capture UI Screenshot (Play Mode)")]
        public static void CaptureUiScreenshot()
        {
            if (EditorApplication.isPlaying)
            {
                Debug.LogWarning("[TILL DIE] Already in play mode.");
                return;
            }

            EditorPrefs.SetBool("TillDie.CapturePlayMenu", true);
            EditorApplication.EnterPlaymode();
        }

        private static MapDefinition FindMap(string id)
        {
            List<MapDefinition> all = MapDatabase.All;
            for (int i = 0; i < all.Count; i++)
            {
                if (all[i].Id == id) return all[i];
            }
            return null;
        }

        private static GeneratedWorld BuildWorld(MapDefinition map, EntityDefinition entity, int seed, out GameObject root)
        {
            root = new GameObject("CaptureWorld_" + map.Id);
            GeneratedWorld world = MapGenerator.Generate(map, entity, seed, root.transform);
            return world;
        }

        private static int _shotIndex;

        private static int CaptureWorldViews(MapDefinition map, EntityDefinition entity, GeneratedWorld world, string folder)
        {
            int index = 0;
            for (int i = 0; i < world.Rooms.Length; i++)
            {
                if (world.Rooms[i].Index == world.GhostRoomIndex) continue;
                if (world.Rooms[i].Corridor) continue;
                if (world.Rooms[i].Cells.Count < 8) continue;
                index = i;
                break;
            }

            Room room = world.Rooms.Length > index ? world.Rooms[index] : null;
            if (room == null) return 0;

            Vector3 eye = world.Nav.ToWorld(room.Cells[room.Cells.Count / 2], 1.55f);
            Vector3 target = room.Center + Vector3.up * 1.35f;

            // Prefer aiming at a real doorway so the shot reads as a corridor mouth, not a blank wall.
            float best = float.MaxValue;
            for (int i = 0; i < world.Doors.Length; i++)
            {
                Door door = world.Doors[i];
                if (door == null) continue;
                float distance = Vector3.Distance(door.transform.position, eye);
                if (distance < 3f || distance > 15f) continue;
                if (distance < best)
                {
                    best = distance;
                    target = door.transform.position + Vector3.up * 1.3f;
                }
            }

            int written = 0;
            string name = map.Id;
            Camera cam = MakeCamera(eye, target);
            Capture(cam, folder, name + "_room");
            UnityEngine.Object.DestroyImmediate(cam.gameObject);
            written++;

            // Second view: the entity itself standing in the room it prefers, lit by its own aura.
            Vector3 ghostSpot = room.Center;
            if (Vector3.Distance(ghostSpot, eye) < 3.5f) ghostSpot = eye + (target - eye).normalized * 4.5f;
            GameObject ghost = BuildGhost(entity, ghostSpot, eye);
            Camera second = MakeCamera(eye + (target - eye).normalized * 0.2f, ghostSpot + Vector3.up * 1.2f);
            Capture(second, folder, name + "_sighting");
            UnityEngine.Object.DestroyImmediate(second.gameObject);
            if (ghost != null) UnityEngine.Object.DestroyImmediate(ghost);
            written++;

            return written;
        }

        private static GameObject BuildGhost(EntityDefinition entity, Vector3 position, Vector3 lookFrom)
        {
            if (entity == null) return null;
            GameObject go = new GameObject("GhostShot_" + entity.Id);
            go.transform.position = position;
            Vector3 facing = lookFrom - position;
            facing.y = 0f;
            if (facing.sqrMagnitude > 0.01f) go.transform.rotation = Quaternion.LookRotation(facing.normalized, Vector3.up);

            GhostVisuals visuals = go.AddComponent<GhostVisuals>();
            visuals.Build(entity);
            visuals.Manifest(600f);
            return go;
        }

        private static int CaptureLineup(string folder, int columns, int rows)
        {
            int total = Math.Min(EntityDatabase.All.Count, columns * rows);
            List<GameObject> bodies = new List<GameObject>();

            float spacing = 1.35f;
            for (int i = 0; i < total; i++)
            {
                int column = i % columns;
                int row = i / columns;
                Vector3 position = new Vector3((column - (columns - 1) * 0.5f) * spacing, 0f, -row * 1.6f);

                GameObject ghost = new GameObject("Lineup_" + EntityDatabase.All[i].Id);
                ghost.transform.position = position;
                GhostVisuals visuals = ghost.AddComponent<GhostVisuals>();
                visuals.Build(EntityDatabase.All[i]);
                visuals.Manifest(600f);
                bodies.Add(ghost);
            }

            // Entity bodies face their local +Z, so the camera has to sit on that side.
            Vector3 eye = new Vector3(0f, 1.15f, 3.6f);
            Camera cam = MakeCamera(eye, new Vector3(0f, 1.05f, -(rows - 1) * 0.8f));
            cam.fieldOfView = 62f;
            Capture(cam, folder, "entity_lineup");
            UnityEngine.Object.DestroyImmediate(cam.gameObject);

            for (int i = 0; i < bodies.Count; i++)
            {
                if (bodies[i] != null) UnityEngine.Object.DestroyImmediate(bodies[i]);
            }
            return 1;
        }

        private static int CapturePortraits(string folder)
        {
            int written = 0;
            for (int i = 0; i < EntityDatabase.All.Count; i++)
            {
                EntityDefinition entity = EntityDatabase.All[i];
                Camera cam = MakeCamera(new Vector3(0f, 1.35f, 3.15f), new Vector3(0f, 1.02f, 0f));
                cam.fieldOfView = 34f;

                GameObject ghost = new GameObject("Portrait_" + entity.Id);
                ghost.transform.position = Vector3.zero;
                GhostVisuals visuals = ghost.AddComponent<GhostVisuals>();
                visuals.Build(entity);
                visuals.Manifest(600f);

                // Key light so the silhouette reads against the fog instead of vanishing into it.
                GameObject keyGo = new GameObject("KeyLight");
                Light key = keyGo.AddComponent<Light>();
                key.type = LightType.Point;
                key.color = new Color(0.75f, 0.82f, 1f);
                key.intensity = 1.6f;
                key.range = 7f;
                key.shadows = LightShadows.None;
                keyGo.transform.position = new Vector3(1.1f, 2.4f, 2.2f);

                Capture(cam, folder, "entity_" + (i + 1).ToString("00") + "_" + entity.Id);
                written++;

                UnityEngine.Object.DestroyImmediate(keyGo);
                UnityEngine.Object.DestroyImmediate(ghost);
                UnityEngine.Object.DestroyImmediate(cam.gameObject);
            }
            return written;
        }

        private static Camera MakeCamera(Vector3 position, Vector3 lookAt)
        {
            GameObject go = new GameObject("CaptureCamera");
            go.transform.position = position;
            Vector3 direction = lookAt - position;
            if (direction.sqrMagnitude > 0.0001f)
            {
                go.transform.rotation = Quaternion.LookRotation(direction.normalized, Vector3.up);
            }

            Camera cam = go.AddComponent<Camera>();
            cam.fieldOfView = 68f;
            cam.nearClipPlane = 0.05f;
            cam.farClipPlane = 90f;
            cam.clearFlags = CameraClearFlags.SolidColor;
            cam.backgroundColor = new Color(0.015f, 0.02f, 0.025f);
            cam.allowHDR = false;
            cam.allowMSAA = true;

            // The investigator's torch, same numbers as PlayerRig, so shots match play.
            GameObject torchGo = new GameObject("Torch");
            torchGo.transform.SetParent(go.transform, false);
            torchGo.transform.localPosition = new Vector3(0.12f, -0.05f, 0.1f);
            Light torch = torchGo.AddComponent<Light>();
            torch.type = LightType.Spot;
            torch.spotAngle = 58f;
            torch.innerSpotAngle = 26f;
            torch.range = 14f;
            torch.intensity = 2.6f;
            torch.color = new Color(1f, 0.94f, 0.83f);
            torch.shadows = LightShadows.Soft;
            torch.shadowStrength = 0.8f;

            return cam;
        }

        private static void Capture(Camera cam, string folder, string label)
        {
            _shotIndex++;
            string path = Path.Combine(folder, _shotIndex.ToString("00") + "_" + label + ".png");

            RenderTexture target = null;
            RenderTexture previous = RenderTexture.active;
            Texture2D texture = null;
            try
            {
                target = RenderTexture.GetTemporary(Width, Height, 24, RenderTextureFormat.ARGB32, RenderTextureReadWrite.sRGB);
                cam.targetTexture = target;
                cam.Render();

                RenderTexture.active = target;
                texture = new Texture2D(Width, Height, TextureFormat.RGB24, false, false);
                texture.ReadPixels(new Rect(0f, 0f, Width, Height), 0, 0);
                texture.Apply(false);

                ApplyVignette(texture);
                File.WriteAllBytes(path, texture.EncodeToPNG());
            }
            catch (Exception error)
            {
                Debug.LogError("[TILL DIE] Could not capture " + label + ": " + error.Message);
            }
            finally
            {
                cam.targetTexture = null;
                RenderTexture.active = previous;
                if (target != null) RenderTexture.ReleaseTemporary(target);
                if (texture != null) UnityEngine.Object.DestroyImmediate(texture);
            }
        }

        private static void ApplyVignette(Texture2D texture)
        {
            Color[] pixels = texture.GetPixels();
            float halfWidth = Width * 0.5f;
            float halfHeight = Height * 0.5f;
            for (int y = 0; y < Height; y++)
            {
                for (int x = 0; x < Width; x++)
                {
                    float dx = (x - halfWidth) / halfWidth;
                    float dy = (y - halfHeight) / halfHeight;
                    float distance = Mathf.Sqrt(dx * dx + dy * dy);
                    float shade = 1f - Mathf.SmoothStep(0.55f, 1.15f, distance) * 0.88f;
                    int index = y * Width + x;
                    Color pixel = pixels[index];
                    pixels[index] = new Color(pixel.r * shade, pixel.g * shade, pixel.b * shade);
                }
            }
            texture.SetPixels(pixels);
            texture.Apply(false);
        }

        private static void ApplyNightAtmosphere()
        {
            RenderSettings.fog = true;
            RenderSettings.fogMode = FogMode.Linear;
            RenderSettings.fogColor = new Color(0.045f, 0.05f, 0.062f);
            RenderSettings.fogStartDistance = 5f;
            RenderSettings.fogEndDistance = 34f;
            RenderSettings.ambientMode = AmbientMode.Flat;
            RenderSettings.ambientLight = new Color(0.075f, 0.085f, 0.11f);
            RenderSettings.skybox = null;

            GameObject moonGo = new GameObject("CaptureMoonlight");
            Light moon = moonGo.AddComponent<Light>();
            moon.type = LightType.Directional;
            moon.color = new Color(0.55f, 0.62f, 0.85f);
            moon.intensity = 0.34f;
            moon.shadows = LightShadows.Soft;
            moon.shadowStrength = 0.85f;
            moonGo.transform.rotation = Quaternion.Euler(38f, -34f, 0f);
        }
    }
}
