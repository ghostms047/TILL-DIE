using TillDie.Data;
using TillDie.Net;
using TillDie.Progression;
using TillDie.Systems;
using TillDie.UI;
using TillDie.World;
using UnityEngine;

namespace TillDie.Core
{
    /// <summary>
    /// Single entry point. It creates the services in the right order, applies mobile settings, and
    /// ticks the active investigation. Bootstrap installs itself, so the game runs from any scene.
    /// </summary>
    public sealed class Bootstrap : MonoBehaviour
    {
        public static Bootstrap Instance { get; private set; }

        private AtmosphereDirector _atmosphere;
        private float _fpsTimer;
        private int _frames;

        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.BeforeSceneLoad)]
        private static void AutoBoot()
        {
            if (Instance != null) return;
            GameObject go = new GameObject("TILL DIE");
            go.AddComponent<Bootstrap>();
        }

        private void Awake()
        {
            if (Instance != null && Instance != this)
            {
                Destroy(gameObject);
                return;
            }
            Instance = this;
            DontDestroyOnLoad(gameObject);

            Application.targetFrameRate = 60;
            Screen.sleepTimeout = SleepTimeout.NeverSleep;
            Screen.orientation = ScreenOrientation.AutoRotation;
            Screen.autorotateToLandscapeLeft = true;
            Screen.autorotateToLandscapeRight = true;
            Screen.autorotateToPortrait = false;
            Screen.autorotateToPortraitUpsideDown = false;

            GameSettings.Load();
            ProgressionSystem.Load();
            Localization.Initialize();

            _atmosphere = gameObject.AddComponent<AtmosphereDirector>();
            _atmosphere.Initialize();

            AudioDirector audio = gameObject.AddComponent<AudioDirector>();
            audio.Initialize();
            Game.Audio = audio;

            NetTransport net = gameObject.AddComponent<NetTransport>();
            Game.Net = net;

            GameUI ui = gameObject.AddComponent<GameUI>();
            Game.UI = ui;
            ui.Initialize();

            Debug.Log("[TILL DIE] " + GameInfo.Version + " booted. " + EntityDatabase.EntityCount +
                      " entities, " + MapDatabase.MapCount + " locations, " + EvidenceCatalog.Count + " evidence types.");
        }

        private void Update()
        {
            if (Game.Session != null) Game.Session.Tick(Time.deltaTime);

            _frames++;
            _fpsTimer += Time.unscaledDeltaTime;
            if (_fpsTimer >= 1f)
            {
                _fpsTimer = 0f;
                _frames = 0;
            }
        }

        private void OnApplicationPause(bool paused)
        {
            if (paused && Game.Session != null && Game.Session.Active)
            {
                if (Game.Net != null && Game.Net.IsHost) Game.Net.Tick();
            }
            if (Game.Audio != null) Game.Audio.ApplyVolumes();
        }

        private void OnDestroy()
        {
            if (Instance == this) Instance = null;
        }
    }
}
