using System.IO;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.Rendering.Universal;
using UnityEngine.SceneManagement;

namespace TillDie.EditorTools
{
    /// <summary>
    /// One-time project configuration. Runs when the project is first opened (and from the menu), so a
    /// fresh clone becomes an Android-ready URP project without any manual inspector work.
    /// </summary>
    public static class TillDieProjectSetup
    {
        private const string SettingsFolder = "Assets/Settings";
        private const string RendererPath = "Assets/Settings/TillDieRenderer.asset";
        private const string PipelinePath = "Assets/Settings/TillDieURP.asset";
        private const string ScenePath = "Assets/Scenes/Bootstrap.unity";
        private const string ConfigKey = "TillDie.SetupDone.v1";

        [InitializeOnLoadMethod]
        private static void OnLoad()
        {
            if (Application.isPlaying) return;
            if (EditorPrefs.GetBool(ConfigKey, false)) return;
            EditorApplication.delayCall += () =>
            {
                Configure();
                EditorPrefs.SetBool(ConfigKey, true);
            };
        }

        [MenuItem("TILL DIE/Configure Project")]
        public static void Configure()
        {
            EnsureFolders();
            ConfigurePipeline();
            ConfigurePlayer();
            EnsureScene();
            AssetDatabase.SaveAssets();
            Debug.Log("[TILL DIE] Project configured: URP, Android ARM64, IL2CPP, landscape.");
        }

        private static void EnsureFolders()
        {
            if (!AssetDatabase.IsValidFolder("Assets/Settings")) AssetDatabase.CreateFolder("Assets", "Settings");
            if (!AssetDatabase.IsValidFolder("Assets/Scenes")) AssetDatabase.CreateFolder("Assets", "Scenes");
        }

        private static void ConfigurePipeline()
        {
            UniversalRenderPipelineAsset pipeline = AssetDatabase.LoadAssetAtPath<UniversalRenderPipelineAsset>(PipelinePath);
            if (pipeline == null)
            {
                UniversalRendererData rendererData = AssetDatabase.LoadAssetAtPath<UniversalRendererData>(RendererPath);
                if (rendererData == null)
                {
                    rendererData = ScriptableObject.CreateInstance<UniversalRendererData>();
                    AssetDatabase.CreateAsset(rendererData, RendererPath);
                }

                pipeline = UniversalRenderPipelineAsset.Create(rendererData);
                AssetDatabase.CreateAsset(pipeline, PipelinePath);

                // Mobile defaults: one shadow cascade, no additional lights per object, no HDR.
                pipeline.shadowDistance = 32f;
                pipeline.shadowCascadeCount = 1;
                pipeline.supportsHDR = false;
                pipeline.msaaSampleCount = 1;
                EditorUtility.SetDirty(pipeline);
            }

            GraphicsSettings.defaultRenderPipeline = pipeline;
            QualitySettings.renderPipeline = pipeline;
        }

        private static void ConfigurePlayer()
        {
            PlayerSettings.companyName = "GHOST";
            PlayerSettings.productName = "TILL DIE";
            PlayerSettings.bundleVersion = "1.0.0";
            PlayerSettings.SetApplicationIdentifier(BuildTargetGroup.Android, "com.ghost.tilldie");
            PlayerSettings.colorSpace = ColorSpace.Linear;
            PlayerSettings.defaultInterfaceOrientation = UIOrientation.AutoRotation;
            PlayerSettings.allowedAutorotateToPortrait = false;
            PlayerSettings.allowedAutorotateToPortraitUpsideDown = false;
            PlayerSettings.allowedAutorotateToLandscapeLeft = true;
            PlayerSettings.allowedAutorotateToLandscapeRight = true;

            PlayerSettings.SetScriptingBackend(BuildTargetGroup.Android, ScriptingImplementation.IL2CPP);
            PlayerSettings.Android.targetArchitectures = AndroidArchitecture.ARM64;
            PlayerSettings.Android.minSdkVersion = AndroidSdkVersions.AndroidApiLevel26;
            PlayerSettings.Android.targetSdkVersion = AndroidSdkVersions.AndroidApiLevelAuto;
            PlayerSettings.Android.forceInternetPermission = true;
            PlayerSettings.Android.blitType = AndroidBlitType.Always;
            PlayerSettings.stripEngineCode = true;
            PlayerSettings.SetManagedStrippingLevel(BuildTargetGroup.Android, ManagedStrippingLevel.Medium);
            PlayerSettings.Android.androidTVCompatibility = false;

            // Graphics APIs: Vulkan first, GLES3 fallback covers older mid-range devices.
            PlayerSettings.SetUseDefaultGraphicsAPIs(BuildTarget.Android, false);
            PlayerSettings.SetGraphicsAPIs(BuildTarget.Android, new[]
            {
                UnityEngine.Rendering.GraphicsDeviceType.Vulkan,
                UnityEngine.Rendering.GraphicsDeviceType.OpenGLES3
            });
        }

        private static void EnsureScene()
        {
            if (!File.Exists(ScenePath))
            {
                Scene scene = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene, NewSceneMode.Single);
                EditorSceneManager.SaveScene(scene, ScenePath);
            }

            EditorBuildSettings.scenes = new[] { new EditorBuildSettingsScene(ScenePath, true) };
        }

        [MenuItem("TILL DIE/Generate Level Preview In Scene")]
        public static void GenerateLevelPreview()
        {
            // Lets an artist bake lighting: the generator builds the same geometry at edit time.
            GameObject root = new GameObject("PreviewWorld");
            Data.MapDefinition map = Data.MapDatabase.All[0];
            Data.EntityDefinition entity = Data.EntityDatabase.All[0];
            World.MapGenerator.Generate(map, entity, 12345, root.transform);
            Selection.activeGameObject = root;
            Debug.Log("[TILL DIE] Preview generated. Run Window > Rendering > Lighting > Generate Lighting to bake.");
        }
    }
}
