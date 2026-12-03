using TillDie.Core;
using TillDie.World;
using UnityEngine;

namespace TillDie.Player
{
    /// <summary>
    /// The player body. On the local machine it reads real input and drives a CharacterController; on
    /// remote machines the same component is a proxy that interpolates toward host-authoritative
    /// state, so animation, audio and hit detection all behave identically for everyone.
    /// </summary>
    public sealed class PlayerRig : MonoBehaviour
    {
        public int PlayerId;
        public string DisplayName = "Investigator";
        public bool IsLocal;
        public bool IsProxy;

        public CharacterController Controller;
        public Transform Head;
        public Camera Cam;
        public Light Torch;
        public PlayerInventory Inventory;
        public InteractionSystem Interaction;
        public PlayerLife Life;
        public SanitySystem Sanity;
        public Transform HandAnchor;

        public bool IsAlive = true;
        public bool IsHidden;
        public HidingSpot HideSpot;
        public bool IsCrouching;
        public bool IsSprinting;
        public float Stamina = 100f;
        public float TorchBattery = 100f;
        public bool TorchOn = true;
        public float NoiseLevel;
        public float MoveSpeed { get; private set; }
        public Vector3 Velocity { get; private set; }

        private float _yaw;
        private float _pitch;
        private Vector3 _vertical;
        private float _stepTimer;
        private float _staminaDelay;
        private float _targetHeight = 1.8f;
        private Vector3 _remoteTarget;
        private float _remoteYaw;
        private float _camShake;
        private float _lookSensitivity = 2.4f;

        private const float WalkSpeed = 2.45f;
        private const float SprintSpeed = 4.25f;
        private const float CrouchSpeed = 1.25f;

        public static PlayerRig Local { get; private set; }

        public void Setup(int id, string displayName, bool local, bool proxy)
        {
            PlayerId = id;
            DisplayName = displayName;
            IsLocal = local;
            IsProxy = proxy;
            gameObject.name = "Player_" + id + (local ? "_Local" : "_Remote");
            // Layer 8 (player) is excluded from every interaction and line-of-sight raycast.
            gameObject.layer = 8;
            BuildBody(local);
            if (local) Local = this;
        }

        private void BuildBody(bool local)
        {
            Controller = gameObject.GetComponent<CharacterController>();
            if (Controller == null) Controller = gameObject.AddComponent<CharacterController>();
            Controller.height = 1.8f;
            Controller.radius = 0.32f;
            Controller.center = new Vector3(0f, 0.9f, 0f);
            Controller.slopeLimit = 48f;
            Controller.stepOffset = 0.38f;
            Controller.skinWidth = 0.02f;

            GameObject headGo = new GameObject("Head");
            Head = headGo.transform;
            Head.SetParent(transform, false);
            Head.localPosition = new Vector3(0f, 1.62f, 0f);

            GameObject handGo = new GameObject("Hand");
            HandAnchor = handGo.transform;
            HandAnchor.SetParent(Head, false);
            HandAnchor.localPosition = new Vector3(0.24f, -0.22f, 0.42f);

            GameObject torchGo = new GameObject("Torch");
            torchGo.transform.SetParent(Head, false);
            torchGo.transform.localPosition = new Vector3(0.12f, -0.05f, 0.1f);
            Torch = torchGo.AddComponent<Light>();
            Torch.type = LightType.Spot;
            Torch.spotAngle = 58f;
            Torch.innerSpotAngle = 26f;
            Torch.range = 14f;
            Torch.intensity = 2.6f;
            Torch.color = new Color(1f, 0.94f, 0.83f);
            Torch.shadows = LightShadows.None;

            // Remote players are rendered as a simple original silhouette, not a full character model.
            if (!local)
            {
                GameObject body = GameObject.CreatePrimitive(PrimitiveType.Capsule);
                body.name = "Silhouette";
                body.transform.SetParent(transform, false);
                body.transform.localPosition = new Vector3(0f, 0.9f, 0f);
                body.transform.localScale = new Vector3(0.62f, 0.9f, 0.62f);
                Renderer r = body.GetComponent<Renderer>();
                if (r != null)
                {
                    r.sharedMaterial = MaterialLibrary.Get(SurfaceKind.Fabric, new Color(0.30f, 0.33f, 0.36f));
                    r.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.On;
                }
                Collider c = body.GetComponent<Collider>();
                if (c != null) Destroy(c);
                Torch.enabled = false;
            }

            if (local)
            {
                GameObject camGo = new GameObject("PlayerCamera");
                camGo.transform.SetParent(Head, false);
                Cam = camGo.AddComponent<Camera>();
                Cam.fieldOfView = GameSettings.FieldOfView;
                Cam.nearClipPlane = 0.05f;
                Cam.farClipPlane = 90f;
                Cam.tag = "MainCamera";
                camGo.AddComponent<AudioListener>();
                camGo.AddComponent<AudioLowPassFilter>();
            }
        }

        public void SetYawPitch(float yaw, float pitch)
        {
            _yaw = yaw;
            _pitch = Mathf.Clamp(pitch, -85f, 85f);
        }

        public float Yaw { get { return _yaw; } }
        public float Pitch { get { return _pitch; } }

        public void Teleport(Vector3 position)
        {
            if (Controller != null) Controller.enabled = false;
            transform.position = position;
            if (Controller != null) Controller.enabled = true;
        }

        private void Update()
        {
            if (Game.Session == null) return;

            if (IsLocal) TickLocal(Time.deltaTime);
            else TickProxy(Time.deltaTime);

            TickTorch(Time.deltaTime);

            if (Sanity != null) Sanity.Tick(Time.deltaTime);
        }

        private void TickLocal(float dt)
        {
            if (!IsAlive)
            {
                TickSpectator(dt);
                return;
            }

            if (IsHidden)
            {
                NoiseLevel = 0f;
                DragLook();
                TouchInput.ClearActions();
                return;
            }

            ReadLook(dt);
            ReadMove(dt);

            Vector3 wish = Vector3.zero;
            float horizontal = 0f;
            float vertical = 0f;

            if (TouchInput.Enabled)
            {
                horizontal = TouchInput.Move.x;
                vertical = TouchInput.Move.y;
            }

            if (Input.GetKey(KeyCode.W)) vertical += 1f;
            if (Input.GetKey(KeyCode.S)) vertical -= 1f;
            if (Input.GetKey(KeyCode.D)) horizontal += 1f;
            if (Input.GetKey(KeyCode.A)) horizontal -= 1f;

            Vector2 move = new Vector2(horizontal, vertical);
            if (move.sqrMagnitude > 1f) move.Normalize();

            bool wantsSprint = TouchInput.SprintHeld || Input.GetKey(KeyCode.LeftShift);
            bool crouchToggle = TouchInput.CrouchToggleRequested || Input.GetKeyDown(KeyCode.LeftControl) || Input.GetKeyDown(KeyCode.C);
            TouchInput.CrouchToggleRequested = false;

            if (crouchToggle && !wantsSprint) IsCrouching = !IsCrouching;

            float speed = IsCrouching ? CrouchSpeed : (wantsSprint && Stamina > 2f && move.sqrMagnitude > 0.05f ? SprintSpeed : WalkSpeed);

            IsSprinting = speed >= SprintSpeed - 0.01f;

            if (IsSprinting)
            {
                Stamina -= 17f * dt;
                _staminaDelay = 1.1f;
            }
            else
            {
                _staminaDelay -= dt;
                if (_staminaDelay <= 0f) Stamina += 13f * dt;
            }
            Stamina = Mathf.Clamp(Stamina, 0f, 100f);

            Vector3 forward = Quaternion.Euler(0f, _yaw, 0f) * Vector3.forward;
            Vector3 right = Quaternion.Euler(0f, _yaw, 0f) * Vector3.right;
            wish = (forward * move.y + right * move.x) * speed;

            ApplyGravity(dt);
            Vector3 motion = new Vector3(wish.x, _vertical.y, wish.z) * dt;
            if (Controller != null && Controller.enabled) Controller.Move(motion);

            Velocity = new Vector3(wish.x, _vertical.y, wish.z);
            MoveSpeed = new Vector3(wish.x, 0f, wish.z).magnitude;

            UpdateCrouchHeight(dt);
            UpdateNoise(dt);
            UpdateFootsteps(dt);
            UpdateTorchBattery(dt);

            transform.rotation = Quaternion.Euler(0f, _yaw, 0f);
            if (Head != null)
            {
                _camShake = Mathf.Lerp(_camShake, 0f, dt * 3f);
                float shake = _camShake + (Sanity != null ? Sanity.ShakeAmount : 0f);
                float ox = shake > 0f ? Mathf.Sin(Time.time * 41f) * shake : 0f;
                float oy = shake > 0f ? Mathf.Sin(Time.time * 33f + 1.7f) * shake : 0f;
                Head.localRotation = Quaternion.Euler(_pitch + oy, ox, 0f);
                float bob = MoveSpeed > 0.4f && !IsCrouching ? Mathf.Sin(_stepTimer * 6f) * 0.035f : 0f;
                Head.localPosition = new Vector3(0f, _targetHeight - 0.18f + bob, 0f);
            }
        }

        private void TickProxy(float dt)
        {
            Vector3 pos = Vector3.Lerp(transform.position, _remoteTarget, Mathf.Clamp01(dt * 9f));
            if ((pos - transform.position).sqrMagnitude > 9f) pos = _remoteTarget;
            transform.position = pos;
            transform.rotation = Quaternion.Slerp(transform.rotation, Quaternion.Euler(0f, _remoteYaw, 0f), Mathf.Clamp01(dt * 8f));
        }

        /// <summary>Set while dead: the camera watches a living teammate until they extract or die.</summary>
        public PlayerRig SpectateTarget;

        private void TickSpectator(float dt)
        {
            ReadLook(dt);

            if (SpectateTarget == null && Game.Session != null)
            {
                for (int i = 0; i < Game.Session.Players.Count; i++)
                {
                    PlayerRig p = Game.Session.Players[i];
                    if (p != null && p != this && p.IsAlive) { SpectateTarget = p; break; }
                }
            }

            if (SpectateTarget != null && SpectateTarget.Head != null)
            {
                transform.position = SpectateTarget.Head.position - Vector3.up * 0.1f;
                transform.rotation = Quaternion.Euler(0f, SpectateTarget.Yaw, 0f);
                if (Head != null) Head.localRotation = Quaternion.Euler(_pitch, 0f, 0f);
            }

            if (Controller != null) Controller.enabled = false;
            if (Torch != null) Torch.enabled = false;
        }

        private void ReadLook(float dt)
        {
            float sens = _lookSensitivity * GameSettings.LookSensitivity;
            float dx = TouchInput.LookDelta.x * sens * 0.08f;
            float dy = TouchInput.LookDelta.y * sens * 0.08f;
            TouchInput.LookDelta = Vector2.zero;

            if (!Application.isMobilePlatform)
            {
                dx += Input.GetAxis("Mouse X") * 2.4f * GameSettings.LookSensitivity;
                dy += Input.GetAxis("Mouse Y") * 2.4f * GameSettings.LookSensitivity;
            }

            if (GameSettings.InvertLookY) dy = -dy;
            _yaw += dx;
            _pitch = Mathf.Clamp(_pitch - dy, -85f, 85f);
        }

        private void DragLook()
        {
            TouchInput.LookDelta = Vector2.zero;
        }

        private void ReadMove(float dt)
        {
            if (!TouchInput.Enabled) TouchInput.Move = Vector2.zero;
        }

        private void ApplyGravity(float dt)
        {
            if (Controller == null) return;
            if (Controller.isGrounded && _vertical.y < 0f) _vertical.y = -1.5f;
            else _vertical.y -= 19.6f * dt;
            if (_vertical.y < -35f) _vertical.y = -35f;
        }

        private void UpdateCrouchHeight(float dt)
        {
            float wanted = IsCrouching ? 1.15f : 1.8f;
            _targetHeight = Mathf.MoveTowards(_targetHeight, wanted, dt * 5f);
            if (Controller == null) return;
            Controller.height = Mathf.Lerp(Controller.height, _targetHeight, dt * 9f);
            Controller.center = new Vector3(0f, Controller.height * 0.5f, 0f);
            if (Head != null) Head.localPosition = new Vector3(0f, Controller.height - 0.18f, 0f);
        }

        private void UpdateNoise(float dt)
        {
            float target = 0.05f;
            if (MoveSpeed > 3.4f) target = 0.85f;
            else if (MoveSpeed > 1.6f) target = 0.42f;
            else if (MoveSpeed > 0.2f) target = IsCrouching ? 0.08f : 0.18f;
            if (IsHidden) target = 0f;
            NoiseLevel = Mathf.Lerp(NoiseLevel, target, dt * 6f);
        }

        private void UpdateFootsteps(float dt)
        {
            if (MoveSpeed < 0.35f) { _stepTimer = 0f; return; }
            _stepTimer += dt * (IsSprinting ? 1.55f : (IsCrouching ? 0.7f : 1f));
            float interval = 0.52f;
            if (_stepTimer > interval)
            {
                _stepTimer = 0f;
                if (Game.Audio != null) Game.Audio.PlayFootstep(Head != null ? Head.position : transform.position, IsCrouching);
                if (Game.Session != null) Game.Session.ReportNoise(transform.position, NoiseLevel);
            }
        }

        private void TickTorch(float dt)
        {
            if (!IsLocal || Torch == null) return;
            if (TouchInput.TorchToggleRequested)
            {
                TouchInput.TorchToggleRequested = false;
                TorchOn = !TorchOn;
            }
            Torch.enabled = TorchOn && TorchBattery > 0.5f && IsAlive && !IsHidden;
        }

        private void UpdateTorchBattery(float dt)
        {
            if (TorchOn && TorchBattery > 0f) TorchBattery = Mathf.Max(0f, TorchBattery - 0.28f * dt);
            if (TorchBattery <= 0f) TorchOn = false;
        }

        public void AddTorchBattery(float amount)
        {
            TorchBattery = Mathf.Clamp(TorchBattery + amount, 0f, 100f);
        }

        public void Shake(float amount)
        {
            _camShake = Mathf.Max(_camShake, amount);
        }

        public void SetRemoteState(Vector3 position, float yaw, bool alive)
        {
            _remoteTarget = position;
            _remoteYaw = yaw;
            if (IsAlive != alive)
            {
                IsAlive = alive;
                SetProxyVisible(alive);
            }
        }

        public void SetProxyVisible(bool visible)
        {
            for (int i = 0; i < transform.childCount; i++)
            {
                Transform child = transform.GetChild(i);
                if (child.name == "Silhouette") child.gameObject.SetActive(visible);
            }
            if (Controller != null) Controller.enabled = visible;
        }

        public void EnterHiding(HidingSpot spot)
        {
            if (spot == null || IsHidden || !IsAlive) return;
            HideSpot = spot;
            IsHidden = true;
            spot.Occupant = this;
            if (Controller != null) Controller.enabled = false;
            transform.position = spot.transform.position;
            if (Torch != null) Torch.enabled = false;
            if (Game.Net != null) Game.Net.BroadcastHidden(PlayerId, true);
        }

        public void ExitHiding()
        {
            if (!IsHidden) return;
            if (HideSpot != null)
            {
                HideSpot.Occupant = null;
                Vector3 exit = HideSpot.ExitPoint;
                HideSpot = null;
                transform.position = exit;
            }
            IsHidden = false;
            if (Controller != null) Controller.enabled = true;
            if (Game.Net != null) Game.Net.BroadcastHidden(PlayerId, false);
        }

        public Vector3 EyePosition
        {
            get { return Head != null ? Head.position : transform.position + Vector3.up * 1.6f; }
        }

        public Vector3 LookDirection
        {
            get { return Head != null ? Head.forward : transform.forward; }
        }
    }
}
