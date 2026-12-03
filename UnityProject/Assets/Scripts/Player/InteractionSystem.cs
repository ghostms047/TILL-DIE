using TillDie.Core;
using TillDie.World;
using UnityEngine;

namespace TillDie.Player
{
    /// <summary>
    /// One interaction path for every interactable in the game. The context button on Android, the E
    /// key on desktop, doors, hiding, equipment pickups and reviving all route through here.
    /// </summary>
    public sealed class InteractionSystem
    {
        public PlayerRig Owner;
        public IInteractable Focus;
        public string Prompt = "";
        public PlayerRig ReviveTarget;
        public float Reach = 2.9f;

        private float _scanTimer;
        private readonly RaycastHit[] _hits = new RaycastHit[8];

        public void Bind(PlayerRig owner)
        {
            Owner = owner;
        }

        public void Tick(float dt)
        {
            if (Owner == null || !Owner.IsAlive)
            {
                Prompt = "";
                Focus = null;
                ReviveTarget = null;
                TouchInput.InteractRequested = false;
                return;
            }

            if (Owner.IsHidden)
            {
                Prompt = "Leave hiding place";
                Focus = null;
                if (TouchInput.InteractRequested || Input.GetKeyDown(KeyCode.E))
                {
                    TouchInput.InteractRequested = false;
                    Owner.ExitHiding();
                }
                return;
            }

            _scanTimer -= dt;
            if (_scanTimer <= 0f)
            {
                _scanTimer = 0.1f;
                Scan();
            }

            if (TouchInput.InteractRequested || Input.GetKeyDown(KeyCode.E))
            {
                TouchInput.InteractRequested = false;
                Interact();
            }

            if (TouchInput.UseRequested || Input.GetMouseButtonDown(0))
            {
                TouchInput.UseRequested = false;
                if (Owner.Inventory != null) Owner.Inventory.UsePressed();
            }

            if (Owner.Life != null) Owner.Life.Tick(dt);
        }

        private void Scan()
        {
            Focus = null;
            ReviveTarget = null;
            Prompt = "";

            Ray ray = new Ray(Owner.EyePosition, Owner.LookDirection);
            int count = Physics.RaycastNonAlloc(ray, _hits, Reach, ~(1 << 8), QueryTriggerInteraction.Ignore);
            float best = float.MaxValue;
            for (int i = 0; i < count; i++)
            {
                RaycastHit hit = _hits[i];
                if (hit.collider == null) continue;
                if (hit.collider.transform.IsChildOf(Owner.transform)) continue;
                if (hit.distance > best) continue;

                IInteractable interactable = hit.collider.GetComponentInParent<IInteractable>();
                if (interactable == null) continue;
                if (!interactable.CanInteract(Owner)) continue;

                Focus = interactable;
                best = hit.distance;
            }

            if (Focus != null)
            {
                Prompt = Focus.Prompt;
                if (string.IsNullOrEmpty(Prompt)) Focus = null;
                else return;
            }

            // No object in reach: offer a revive if a teammate is down nearby.
            if (Game.Session != null)
            {
                float closest = 2.6f;
                var players = Game.Session.Players;
                for (int i = 0; i < players.Count; i++)
                {
                    PlayerRig p = players[i];
                    if (p == null || p == Owner || p.IsAlive || p.Life == null) continue;
                    float d = Vector3.Distance(p.transform.position, Owner.transform.position);
                    if (d < closest)
                    {
                        closest = d;
                        ReviveTarget = p;
                    }
                }
            }

            if (ReviveTarget != null)
            {
                Prompt = "Revive " + ReviveTarget.DisplayName;
            }
        }

        public void Interact()
        {
            if (ReviveTarget != null && ReviveTarget.Life != null)
            {
                ReviveTarget.Life.BeingRevived = true;
                ReviveTarget.Life.Reviver = Owner;
                if (Game.Net != null && Game.Session != null && Game.Session.IsServer)
                {
                    Game.Net.BroadcastReviveStart(ReviveTarget.PlayerId, Owner.PlayerId);
                }
                if (Game.Audio != null) Game.Audio.PlayUISoft();
                return;
            }

            if (Focus != null)
            {
                Focus.Interact(Owner);
                if (Game.Audio != null) Game.Audio.PlayUISoft();
            }
        }
    }
}
