using TillDie.Core;
using TillDie.Player;
using UnityEngine;

namespace TillDie.World
{
    /// <summary>A wardrobe, locker or bed a player can climb into. The ghost may check it.</summary>
    public sealed class HidingSpot : MonoBehaviour, IInteractable
    {
        public int NetId;
        public int RoomIndex = -1;
        public PlayerRig Occupant;
        public bool CheckedRecently;
        public float LastCheckTime = -99f;

        public InteractKind Kind { get { return InteractKind.HidingSpot; } }
        public bool Occupied { get { return Occupant != null; } }

        public string Prompt
        {
            get
            {
                if (Occupied) return "";
                return "Hide";
            }
        }

        public bool CanInteract(PlayerRig player)
        {
            return !Occupied && player != null && player.IsAlive && !player.IsHidden;
        }

        public void Interact(PlayerRig player)
        {
            if (player == null) return;
            player.EnterHiding(this);
        }

        public Vector3 ExitPoint
        {
            get
            {
                Vector3 forward = transform.forward;
                Vector3 candidate = transform.position + forward * 0.9f;
                return candidate;
            }
        }
    }

    /// <summary>A chair, crate or lamp base. Telekinetic entities move these; cameras can catch it.</summary>
    public sealed class MovableProp : MonoBehaviour, IInteractable
    {
        public int NetId;
        public int RoomIndex = -1;
        public Vector3 Home;
        public bool Displaced;
        public float LastMovedTime = -99f;
        public float Loudness = 0.7f;

        private AudioSource _source;
        private Rigidbody _body;

        public InteractKind Kind { get { return InteractKind.Prop; } }

        public void Bind(AudioSource source, Rigidbody body)
        {
            _source = source;
            _body = body;
            Home = transform.position;
        }

        public string Prompt
        {
            get { return Displaced ? "Straighten" : "Inspect"; }
        }

        public bool CanInteract(PlayerRig player) { return true; }

        public void Interact(PlayerRig player)
        {
            if (Displaced) ReturnHome();
        }

        public void Displace(Vector3 delta, bool networked)
        {
            if (_body != null)
            {
                _body.isKinematic = false;
                _body.AddForce(delta, ForceMode.Impulse);
            }
            else
            {
                transform.position += delta;
            }
            Displaced = true;
            LastMovedTime = Time.time;
            if (_source != null && Game.Audio != null && Game.Audio.PropScrape != null)
            {
                _source.PlayOneShot(Game.Audio.PropScrape, 0.8f);
            }
            if (Game.Session != null && Game.Session.IsServer)
            {
                Game.Session.Events.NotifyPropMoved(this);
            }
        }

        public void ReturnHome()
        {
            if (_body != null)
            {
                _body.isKinematic = true;
                _body.velocity = Vector3.zero;
            }
            transform.position = Home;
            Displaced = false;
        }
    }

    /// <summary>The power box. Killing it blackouts the building; interacting restores it.</summary>
    public sealed class BreakerBox : MonoBehaviour, IInteractable
    {
        public Vector2Int Tile;

        public InteractKind Kind { get { return InteractKind.Breaker; } }

        public string Prompt
        {
            get
            {
                if (Game.Session == null) return "";
                return Game.Session.PowerOn ? "Check breaker" : "Restore power";
            }
        }

        public bool CanInteract(PlayerRig player) { return true; }

        public void Interact(PlayerRig player)
        {
            if (Game.Session == null) return;
            if (!Game.Session.IsServer)
            {
                Game.Net.SendBreakerRequest();
                return;
            }
            Game.Session.SetPower(!Game.Session.PowerOn, true);
        }
    }

    /// <summary>Where the team gets out. Standing here for the full timer extracts everyone still alive.</summary>
    public sealed class ExtractionZone : MonoBehaviour
    {
        public float Radius = 3.2f;
        public float Progress;
        public bool Complete;

        private float _tick;

        private void Update()
        {
            if (Game.Session == null || Complete) return;
            if (!Game.Session.IsServer) return;

            _tick -= Time.deltaTime;
            if (_tick > 0f) return;
            _tick = 0.2f;

            bool inside = false;
            int aliveInside = 0;
            var players = Game.Session.Players;
            for (int i = 0; i < players.Count; i++)
            {
                PlayerRig p = players[i];
                if (p == null || !p.IsAlive) continue;
                if ((p.transform.position - transform.position).sqrMagnitude < Radius * Radius)
                {
                    inside = true;
                    aliveInside++;
                }
            }

            if (inside)
            {
                Progress += 0.2f;
                if (Progress >= GameInfo.ExtractionTimeSeconds)
                {
                    Complete = true;
                    Game.Session.CompleteExtraction();
                }
            }
            else
            {
                Progress = Mathf.Max(0f, Progress - 0.35f);
            }
        }

        public bool IsPlayerInside(Vector3 position)
        {
            return (position - transform.position).sqrMagnitude < Radius * Radius;
        }
    }
}
