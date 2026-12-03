#if UNITY_EDITOR
using UnityEditor;

namespace TillDie
{
    /// <summary>
    /// Compile-only entry point used by the GitHub Actions workflow
    /// (.github/workflows/unity-compile.yml). Unity compiles every script in
    /// Assets/ on project load; this method simply exits successfully once
    /// compilation has finished, so the workflow verifies the C# compiles
    /// without needing a player build or any scenes.
    /// </summary>
    public static class CompileCheck
    {
        public static void Run()
        {
            EditorApplication.Exit(0);
        }
    }
}
#endif
