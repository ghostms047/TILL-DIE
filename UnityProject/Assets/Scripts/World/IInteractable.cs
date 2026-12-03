using TillDie.Player;

namespace TillDie.World
{
    public enum InteractKind
    {
        Generic = 0,
        Door,
        HidingSpot,
        Prop,
        Equipment,
        Extraction,
        Breaker,
        Revive
    }

    public interface IInteractable
    {
        /// <summary>Text shown on the context button. Empty means not interactable right now.</summary>
        string Prompt { get; }

        InteractKind Kind { get; }

        bool CanInteract(PlayerRig player);

        void Interact(PlayerRig player);
    }
}
