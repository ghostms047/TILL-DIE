using TillDie.Core;
using TillDie.Player;
using UnityEngine;

namespace TillDie.World
{
    public sealed class Door : MonoBehaviour, IInteractable
    {
        public int NetId;
        public Vector2Int Tile;
        public bool IsOpen;
        public bool Locked;

        private Transform _leaf;
        private float _angle;
        private float _targetAngle;
        private AudioSource _source;
        private float _lastCreakTime;
        private Light _lamp;

        public InteractKind Kind { get { return InteractKind.Door; } }

        public void Configure(int netId, Vector2Int tile, Transform leaf, AudioSource source)
        {
            NetId = netId;
            Tile = tile;
            _leaf = leaf;
            _source = source;
            _angle = 0f;
            _targetAngle = 0f;
            ApplyNavBlock();
        }

        public string Prompt
        {
            get
            {
                if (Locked) return "Sealed";
                return IsOpen ? "Close door" : "Open door";
            }
        }

        public bool CanInteract(PlayerRig player)
        {
            return !Locked;
        }

        public void Interact(PlayerRig player)
        {
            if (Locked) return;
            if (Game.Net != null && !Game.Net.IsHost)
            {
                Game.Net.SendDoorRequest(NetId, !IsOpen);
                return;
            }
            SetOpen(!IsOpen, false);
            if (Game.Net != null) Game.Net.BroadcastDoor(NetId, IsOpen);
        }

        public void SetOpen(bool open, bool silent)
        {
            if (IsOpen == open) return;
            IsOpen = open;
            _targetAngle = open ? 96f : 0f;
            ApplyNavBlock();

            if (!silent && _source != null && Time.time - _lastCreakTime > 0.4f)
            {
                _lastCreakTime = Time.time;
                AudioClip clip = Game.Audio != null ? Game.Audio.DoorCreak : null;
                if (clip != null) _source.PlayOneShot(clip, 0.85f);
            }

            if (Game.Session != null && Game.Session.IsServer)
            {
                Game.Session.Events.NotifyDoorToggled(this, open);
            }
        }

        public void SetLocked(bool locked)
        {
            Locked = locked;
            if (_lamp != null) _lamp.color = locked ? new Color(0.9f, 0.25f, 0.2f) : new Color(1f, 0.8f, 0.55f);
        }

        private void ApplyNavBlock()
        {
            if (Game.Session == null || Game.Session.Nav == null) return;
            Game.Session.Nav.SetDoorBlocked(Tile.x, Tile.y, !IsOpen);
        }

        private void Update()
        {
            if (_leaf == null) return;
            _angle = Mathf.MoveTowards(_angle, _targetAngle, 220f * Time.deltaTime);
            _leaf.localRotation = Quaternion.Euler(0f, _angle, 0f);
        }
    }
}
