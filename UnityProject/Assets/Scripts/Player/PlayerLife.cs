using TillDie.Core;
using UnityEngine;

namespace TillDie.Player
{
    /// <summary>
    /// Handles dying, lying on the floor, being revived, and the spectator camera afterwards. The host
    /// is authoritative; clients only mirror the resulting state.
    /// </summary>
    public sealed class PlayerLife
    {
        public PlayerRig Owner;
        public bool Dead;
        public string Cause = "";
        public float DeathTime;
        public float ReviveProgress;
        public bool BeingRevived;
        public PlayerRig Reviver;

        public void Bind(PlayerRig owner)
        {
            Owner = owner;
        }

        public void Die(string cause, bool applyLocally)
        {
            if (Dead || Owner == null) return;
            Dead = true;
            Owner.IsAlive = false;
            Cause = cause;
            DeathTime = Time.time;

            if (Owner.IsHidden) Owner.ExitHiding();
            if (Owner.Controller != null) Owner.Controller.enabled = false;
            if (Owner.Torch != null) Owner.Torch.enabled = false;
            Owner.transform.rotation = Quaternion.Euler(-82f, Owner.Yaw, 0f);
            Owner.transform.position += Vector3.up * 0.1f;

            if (Owner.IsLocal && Game.Audio != null) Game.Audio.PlayDeath();

            if (applyLocally && Game.Net != null && Game.Session != null)
            {
                if (Game.Session.IsServer) Game.Net.BroadcastDeath(Owner.PlayerId, cause);
                else Game.Net.RequestDeath(Owner.PlayerId, cause);
            }

            if (Game.Session != null) Game.Session.OnPlayerDied(Owner);
        }

        public void Revive(bool applyLocally)
        {
            if (!Dead || Owner == null) return;
            Dead = false;
            BeingRevived = false;
            ReviveProgress = 0f;
            Owner.IsAlive = true;
            Owner.transform.rotation = Quaternion.Euler(0f, Owner.Yaw, 0f);
            if (Owner.Controller != null)
            {
                Owner.Controller.enabled = true;
                Owner.Controller.height = 1.8f;
            }
            if (Owner.Sanity != null) Owner.Sanity.Value = Mathf.Max(Owner.Sanity.Value, 34f);
            Owner.Shake(0.02f);
            if (Game.Audio != null) Game.Audio.PlayRevive();

            if (applyLocally && Game.Net != null && Game.Session != null && Game.Session.IsServer)
            {
                Game.Net.BroadcastRevive(Owner.PlayerId);
            }
        }

        public void Tick(float dt)
        {
            if (!Dead) return;
            if (BeingRevived && Reviver != null && Reviver.IsAlive)
            {
                float distance = Vector3.Distance(Reviver.transform.position, Owner.transform.position);
                if (distance > 2.6f)
                {
                    BeingRevived = false;
                    ReviveProgress = 0f;
                    return;
                }
                ReviveProgress += dt;
                if (ReviveProgress >= 3.5f)
                {
                    Revive(true);
                }
            }
            else
            {
                ReviveProgress = Mathf.Max(0f, ReviveProgress - dt * 2f);
            }
        }
    }
}
