using System;
using System.IO;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEngine;

namespace TillDie.EditorTools
{
    /// <summary>
    /// Builds the Android ARM64 APK. Usable from the menu or headless:
    ///   Unity -batchmode -quit -projectPath . -executeMethod TillDie.EditorTools.BuildAndroid.BuildFromCommandLine
    /// Environment variables: TILLDIE_OUTPUT (folder), TILLDIE_KEYSTORE, TILLDIE_KEYALIAS,
    /// TILLDIE_KEYPASS (keystore and key password).
    /// </summary>
    public static class BuildAndroid
    {
        [MenuItem("TILL DIE/Build Android APK")]
        public static void BuildFromMenu()
        {
            string output = Build(true);
            if (!string.IsNullOrEmpty(output)) EditorUtility.RevealInFinder(output);
        }

        public static void BuildFromCommandLine()
        {
            string output = Build(false);
            if (string.IsNullOrEmpty(output))
            {
                EditorApplication.Exit(1);
                return;
            }
            EditorApplication.Exit(0);
        }

        private static string Build(bool interactive)
        {
            TillDieProjectSetup.Configure();

            string outputDir = Environment.GetEnvironmentVariable("TILLDIE_OUTPUT");
            if (string.IsNullOrEmpty(outputDir)) outputDir = Path.Combine(Directory.GetCurrentDirectory(), "Builds");
            if (!Directory.Exists(outputDir)) Directory.CreateDirectory(outputDir);

            string apkPath = Path.Combine(outputDir, "TILLDIE-arm64.apk");
            ApplySigning();

            BuildPlayerOptions options = new BuildPlayerOptions
            {
                scenes = new[] { "Assets/Scenes/Bootstrap.unity" },
                locationPathName = apkPath,
                target = BuildTarget.Android,
                targetGroup = BuildTargetGroup.Android,
                options = BuildOptions.None
            };

            BuildReport report = BuildPipeline.BuildPlayer(options);
            if (report.summary.result != BuildResult.Succeeded)
            {
                Debug.LogError("[TILL DIE] Android build failed: " + report.summary.result + " (" + report.summary.totalErrors + " errors)");
                if (interactive) EditorUtility.DisplayDialog("TILL DIE", "Build failed. See the console.", "OK");
                return null;
            }

            FileInfo info = new FileInfo(apkPath);
            Debug.Log("[TILL DIE] APK built: " + apkPath + "  (" + (info.Length / (1024 * 1024)) + " MB)");
            File.WriteAllText(Path.Combine(outputDir, "apk-path.txt"), apkPath);
            return apkPath;
        }

        private static void ApplySigning()
        {
            string keystore = Environment.GetEnvironmentVariable("TILLDIE_KEYSTORE");
            string alias = Environment.GetEnvironmentVariable("TILLDIE_KEYALIAS");
            string password = Environment.GetEnvironmentVariable("TILLDIE_KEYPASS");
            if (string.IsNullOrEmpty(keystore) || !File.Exists(keystore)) return;

            PlayerSettings.Android.useCustomKeystore = true;
            PlayerSettings.Android.keystoreName = keystore;
            PlayerSettings.Android.keyaliasName = alias;
            PlayerSettings.Android.keystorePass = password;
            PlayerSettings.Android.keyaliasPass = password;
        }
    }
}
