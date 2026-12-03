using UnityEngine;

namespace TillDie.Player
{
    /// <summary>
    /// The on-screen controls write here; the player reads here. Keeping every touch control behind
    /// one struct means desktop keyboard play and Android touch play use exactly the same code path.
    /// </summary>
    public static class TouchInput
    {
        public static Vector2 Move;
        public static Vector2 LookDelta;
        public static bool SprintHeld;
        public static bool CrouchToggleRequested;
        public static bool InteractRequested;
        public static bool UseRequested;
        public static bool TorchToggleRequested;
        public static bool InventorySlotRequested; // set alongside SlotIndex
        public static int SlotIndex;
        public static bool DropRequested;
        public static bool CameraToggleRequested;
        public static bool Looking;
        public static bool Enabled = true;

        public static void Reset()
        {
            Move = Vector2.zero;
            LookDelta = Vector2.zero;
            SprintHeld = false;
            CrouchToggleRequested = false;
            InteractRequested = false;
            UseRequested = false;
            TorchToggleRequested = false;
            InventorySlotRequested = false;
            DropRequested = false;
            CameraToggleRequested = false;
        }

        public static void ClearActions()
        {
            CrouchToggleRequested = false;
            InteractRequested = false;
            UseRequested = false;
            TorchToggleRequested = false;
            InventorySlotRequested = false;
            DropRequested = false;
            CameraToggleRequested = false;
        }
    }
}
