using UnityEngine;

namespace TillDie.Core
{
    public enum GraphicsPreset
    {
        Low = 0,
        Medium = 1,
        High = 2
    }

    public enum Language
    {
        English = 0,
        Persian = 1
    }

    /// <summary>
    /// Player-facing settings, persisted through PlayerPrefs and applied to the engine on change.
    /// Everything here is mobile-first: frame rate, shadows, render scale, light count.
    /// </summary>
    public static class GameSettings
    {
        private const string KPreset = "graphics.preset";
        private const string KLanguage = "ui.language";
        private const string KSensitivity = "input.sensitivity";
        private const string KInvertY = "input.inverty";
        private const string KFov = "camera.fov";
        private const string KMaster = "audio.master";
        private const string KSfx = "audio.sfx";
        private const string KAmbience = "audio.ambience";
        private const string KShowFps = "ui.showfps";
        private const string KSubtitles = "ui.subtitles";
        private const string KDifficulty = "game.difficulty";
        private const string KTargetFps = "graphics.targetfps";
        private const string KLeftHanded = "input.lefthanded";

        public static GraphicsPreset Preset = GraphicsPreset.Medium;
        public static Language Language = Language.English;
        public static float LookSensitivity = 1f;
        public static bool InvertLookY;
        public static float FieldOfView = 72f;
        public static float MasterVolume = 1f;
        public static float SfxVolume = 1f;
        public static float AmbienceVolume = 0.9f;
        public static bool ShowFps;
        public static bool Subtitles = true;
        public static DifficultyTier Difficulty = DifficultyTier.Normal;
        public static int TargetFps = 60;
        public static bool LeftHanded;

        public static bool Loaded;

        public static void Load()
        {
            if (Loaded) return;
            Loaded = true;

            Preset = (GraphicsPreset)PlayerPrefs.GetInt(KPreset, (int)GraphicsPreset.Medium);
            Language = (Language)PlayerPrefs.GetInt(KLanguage, 0);
            LookSensitivity = PlayerPrefs.GetFloat(KSensitivity, 1f);
            InvertLookY = PlayerPrefs.GetInt(KInvertY, 0) == 1;
            FieldOfView = PlayerPrefs.GetFloat(KFov, 72f);
            MasterVolume = PlayerPrefs.GetFloat(KMaster, 1f);
            SfxVolume = PlayerPrefs.GetFloat(KSfx, 1f);
            AmbienceVolume = PlayerPrefs.GetFloat(KAmbience, 0.9f);
            ShowFps = PlayerPrefs.GetInt(KShowFps, 0) == 1;
            Subtitles = PlayerPrefs.GetInt(KSubtitles, 1) == 1;
            Difficulty = (DifficultyTier)PlayerPrefs.GetInt(KDifficulty, 1);
            TargetFps = PlayerPrefs.GetInt(KTargetFps, 60);
            LeftHanded = PlayerPrefs.GetInt(KLeftHanded, 0) == 1;

            ApplyQuality();
        }

        public static void Save()
        {
            PlayerPrefs.SetInt(KPreset, (int)Preset);
            PlayerPrefs.SetInt(KLanguage, (int)Language);
            PlayerPrefs.SetFloat(KSensitivity, LookSensitivity);
            PlayerPrefs.SetInt(KInvertY, InvertLookY ? 1 : 0);
            PlayerPrefs.SetFloat(KFov, FieldOfView);
            PlayerPrefs.SetFloat(KMaster, MasterVolume);
            PlayerPrefs.SetFloat(KSfx, SfxVolume);
            PlayerPrefs.SetFloat(KAmbience, AmbienceVolume);
            PlayerPrefs.SetInt(KShowFps, ShowFps ? 1 : 0);
            PlayerPrefs.SetInt(KSubtitles, Subtitles ? 1 : 0);
            PlayerPrefs.SetInt(KDifficulty, (int)Difficulty);
            PlayerPrefs.SetInt(KTargetFps, TargetFps);
            PlayerPrefs.SetInt(KLeftHanded, LeftHanded ? 1 : 0);
            PlayerPrefs.Save();
        }

        /// <summary>
        /// Applies the graphics preset to the engine. Mobile-first: no soft shadows on Low, short
        /// shadow distance on Medium, and a hard ceiling on real-time lights and pixel light count.
        /// </summary>
        public static void ApplyQuality()
        {
            switch (Preset)
            {
                case GraphicsPreset.Low:
                    QualitySettings.shadows = ShadowQuality.Disable;
                    QualitySettings.shadowDistance = 15f;
                    QualitySettings.antiAliasing = 0;
                    QualitySettings.pixelLightCount = 1;
                    QualitySettings.anisotropicFiltering = AnisotropicFiltering.Disable;
                    QualitySettings.lodBias = 0.6f;
                    QualitySettings.skinWeights = SkinWeights.TwoBones;
                    TargetFps = 30;
                    break;

                case GraphicsPreset.High:
                    QualitySettings.shadows = ShadowQuality.HardOnly;
                    QualitySettings.shadowDistance = 45f;
                    QualitySettings.antiAliasing = 2;
                    QualitySettings.pixelLightCount = 4;
                    QualitySettings.anisotropicFiltering = AnisotropicFiltering.Enable;
                    QualitySettings.lodBias = 1.4f;
                    QualitySettings.skinWeights = SkinWeights.FourBones;
                    TargetFps = 60;
                    break;

                default:
                    QualitySettings.shadows = ShadowQuality.HardOnly;
                    QualitySettings.shadowDistance = 28f;
                    QualitySettings.antiAliasing = 0;
                    QualitySettings.pixelLightCount = 2;
                    QualitySettings.anisotropicFiltering = AnisotropicFiltering.Enable;
                    QualitySettings.lodBias = 1f;
                    QualitySettings.skinWeights = SkinWeights.TwoBones;
                    TargetFps = 60;
                    break;
            }

            QualitySettings.vSyncCount = 0;
            Application.targetFrameRate = TargetFps;

            RenderSettings.fog = true;
            RenderSettings.fogMode = FogMode.Linear;
            RenderSettings.fogStartDistance = Preset == GraphicsPreset.Low ? 3f : 6f;
            RenderSettings.fogEndDistance = Preset == GraphicsPreset.Low ? 26f : 40f;
            RenderSettings.fogColor = new Color(0.035f, 0.04f, 0.055f);
            RenderSettings.ambientMode = UnityEngine.Rendering.AmbientMode.Flat;
            RenderSettings.ambientLight = new Color(0.09f, 0.10f, 0.13f);
        }

        public static void SetPreset(GraphicsPreset preset)
        {
            Preset = preset;
            ApplyQuality();
            Save();
        }

        public static string PresetName(GraphicsPreset p)
        {
            switch (p)
            {
                case GraphicsPreset.Low: return "Low";
                case GraphicsPreset.High: return "High";
                default: return "Medium";
            }
        }
    }
}
