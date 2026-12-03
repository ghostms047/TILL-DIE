#if UNITY_EDITOR
using System.Collections;
using System.IO;
using UnityEngine;

namespace TillDie.DebugTools
{
    /// <summary>
    /// Captures the live UI (which cannot be rendered from edit mode because it is built at runtime).
    /// The editor menu arms an EditorPrefs flag, enters play mode, and this driver saves the real
    /// main menu to Screenshots/ before leaving play mode again.
    /// </summary>
    public sealed class ScreenshotDriver : MonoBehaviour
    {
        private const string CaptureKey = "TillDie.CapturePlayMenu";

        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
        private static void Boot()
        {
            if (!UnityEditor.EditorPrefs.GetBool(CaptureKey, false)) return;

            GameObject go = new GameObject("ScreenshotDriver");
            DontDestroyOnLoad(go);
            go.AddComponent<ScreenshotDriver>();
        }

        private IEnumerator Start()
        {
            string folder = Path.Combine(Directory.GetCurrentDirectory(), "Screenshots");
            Directory.CreateDirectory(folder);

            // Give the runtime UI a few frames to build its canvas, fonts and layout.
            for (int i = 0; i < 90; i++) yield return null;

            yield return new WaitForEndOfFrame();
            ScreenCapture.CaptureScreenshot(Path.Combine(folder, "00_main_menu.png"));
            yield return new WaitForEndOfFrame();
            yield return new WaitForEndOfFrame();
            yield return new WaitForSeconds(0.5f);

            Debug.Log("[TILL DIE] Main menu captured to " + folder);
            UnityEditor.EditorPrefs.SetBool(CaptureKey, false);
            yield return new WaitForSeconds(0.2f);
            UnityEditor.EditorApplication.isPlaying = false;
        }
    }
}
#endif
