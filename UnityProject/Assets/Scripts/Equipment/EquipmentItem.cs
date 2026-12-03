using TillDie.AI;
using TillDie.Core;
using TillDie.Data;
using TillDie.Player;
using TillDie.Systems;
using TillDie.World;
using UnityEngine;

namespace TillDie.Equipment
{
    /// <summary>
    /// One physical piece of equipment. It holds a battery, produces a live readout from the ghost's
    /// actual state, and only lets the player log an evidence type the entity is really emitting.
    /// </summary>
    public sealed class EquipmentItem : MonoBehaviour, IInteractable
    {
        public EquipmentDefinition Definition;
        public PlayerRig Owner;
        public int SlotIndex;
        public float Battery = 100f;
        public bool IsEquipped;
        public bool IsDeployed;
        public bool IsOn = true;
        public string Readout = "";
        public string StatusText = "";
        public float Signal;
        public bool CanLog;
        public bool Triggered;

        private Light _lamp;
        private GameObject _modelRoot;
        private float _logCooldown;
        private float _deployTime;
        private float _tickTimer;
        private int _lastTickFrame = -1;
        private float _autoLogCooldown;
        private bool _radioQuestionPending;
        private float _radioAnswerTimer;
        private string _radioAnswer = "";

        public InteractKind Kind { get { return InteractKind.Equipment; } }
        public string Prompt { get { return IsDeployed && !IsEquipped ? "Pick up " + Definition.Name : ""; } }
        public bool CanInteract(PlayerRig player) { return IsDeployed && !IsEquipped; }

        public void Configure(EquipmentDefinition def, PlayerRig owner, int slot, Light lamp, GameObject modelRoot)
        {
            Definition = def;
            Owner = owner;
            SlotIndex = slot;
            Battery = def.Battery;
            _lamp = lamp;
            _modelRoot = modelRoot;
            IsOn = def.Category == EquipmentCategory.Light ? false : true;
            Readout = "";
        }

        public void SetEquipped(bool equipped)
        {
            IsEquipped = equipped;
            if (equipped && IsDeployed) PickUp();
            if (_modelRoot != null) _modelRoot.SetActive(equipped);
            if (!equipped && _lamp != null) _lamp.enabled = false;
        }

        /// <summary>Deployed items keep running on their own so sensors and recorders stay live.</summary>
        private void Update()
        {
            if (IsDeployed) Tick(Time.deltaTime, false);
        }

        public void Tick(float dt, bool activeSlot)
        {
            if (Time.frameCount == _lastTickFrame) return;
            _lastTickFrame = Time.frameCount;

            if (_tickTimer > 0f && !activeSlot)
            {
                _tickTimer -= dt;
                return;
            }
            _tickTimer = 0.15f;

            if (_logCooldown > 0f) _logCooldown -= dt;
            if (_autoLogCooldown > 0f) _autoLogCooldown -= dt;

            if (Definition.Battery > 0f)
            {
                float drain = 0f;
                if (activeSlot && (IsOn || Definition.Category == EquipmentCategory.Light)) drain = Definition.DrainPerSecond;
                if (IsDeployed) drain = Mathf.Max(drain, Definition.PassiveDrain > 0f ? Definition.PassiveDrain : 0.12f);
                Battery = Mathf.Max(0f, Battery - drain * dt);
            }

            bool powered = Battery > 0.5f || Definition.Battery <= 0f;
            if (!powered) { CanLog = false; Signal = 0f; Readout = "DEAD BATTERY"; StatusText = ""; if (_lamp != null) _lamp.enabled = false; return; }

            if (_lamp != null)
            {
                bool shouldLight = activeSlot && IsOn && !IsDeployed;
                _lamp.enabled = shouldLight;
                if (shouldLight)
                {
                    // Battery death in the field should be visible in the beam itself.
                    _lamp.intensity = Definition.Id == EquipmentId.StrongLight ? 4.4f : 2.2f;
                }
            }

            if (activeSlot && !IsDeployed) UpdateHeldReadout();
            else if (IsDeployed) UpdateDeployed(dt);
            else { CanLog = false; Signal = 0f; }
        }

        // ------------------------------------------------------------------ readouts

        private GhostController Ghost
        {
            get { return Game.Session != null ? Game.Session.Ghost : null; }
        }

        private void UpdateHeldReadout()
        {
            GhostController ghost = Ghost;
            CanLog = false;
            Signal = 0f;
            if (ghost == null || Owner == null) { Readout = "--"; return; }

            Vector3 origin = Owner.EyePosition;
            float clarity = DifficultySettings.Current.EvidenceClarity;
            bool aiming = Vector3.Angle(Owner.LookDirection, ghost.transform.position + Vector3.up - origin) < 45f;

            switch (Definition.Id)
            {
                case EquipmentId.FieldMeter:
                {
                    float strength = EvidenceProbe.Evaluate(ghost, EvidenceType.Electromagnetic, origin, 7f, clarity);
                    float distance = Vector3.Distance(origin, ghost.transform.position);
                    int level = Mathf.Clamp(Mathf.RoundToInt(5f - Mathf.Clamp(distance / 2.2f, 0f, 4.4f)), 0, 5);
                    if (strength < 0f) level = Mathf.Min(level, 2);
                    Signal = level / 5f;
                    Readout = "EMF " + level + "/5";
                    StatusText = level >= 4 ? "SUSTAINED READING" : (level >= 2 ? "background noise" : "quiet");
                    CanLog = level >= 4 && strength > 0f;
                    break;
                }

                case EquipmentId.ThermalProbe:
                {
                    float anomaly = EvidenceProbe.Evaluate(ghost, EvidenceType.Thermal, origin, 9f, clarity);
                    float roomTemp = Game.Session.RoomTemperature(ghost.RoomIndex);
                    float displayed = anomaly > 0f ? Mathf.Lerp(roomTemp, roomTemp < 10f ? 2.4f : 33.5f, anomaly) : roomTemp;
                    Signal = anomaly > 0f ? anomaly : 0.2f;
                    Readout = displayed.ToString("0.0") + " C";
                    StatusText = displayed < 8f ? "BELOW AMBIENT" : (displayed > 28f ? "ABOVE AMBIENT" : "normal");
                    CanLog = anomaly > 0f && (displayed < 8f || displayed > 28f);
                    break;
                }

                case EquipmentId.SpiritRadio:
                {
                    float strength = EvidenceProbe.Evaluate(ghost, EvidenceType.Radio, origin, 8f, clarity);
                    float audio = EvidenceProbe.Evaluate(ghost, EvidenceType.Audio, origin, 8f, clarity);
                    bool staticNow = Game.Session.Events != null && Game.Session.Events.Interfering;
                    Readout = staticNow ? "#### ## ###" : (strength > 0f ? "…is anyone here…" : "— sweep —");
                    StatusText = strength > 0f ? "RESPONSE DETECTED" : "band empty";
                    Signal = strength > 0f ? strength : (staticNow ? 0.4f : 0.08f);

                    if (_radioQuestionPending)
                    {
                        _radioAnswerTimer -= Time.deltaTime;
                        if (_radioAnswerTimer <= 0f)
                        {
                            _radioQuestionPending = false;
                            if (strength > 0f || audio > 0f)
                            {
                                _radioAnswer = RandomResponse();
                                if (Game.Audio != null) Game.Audio.PlayRadioVoice(origin, _radioAnswer);
                                CanLog = strength > 0f;
                            }
                        }
                    }
                    Readout = _radioAnswerTimer > 0f ? "LISTENING…" : Readout;
                    StatusText = _radioAnswerTimer > 0f ? "listen for the answer" : StatusText;
                    break;
                }

                case EquipmentId.UvTorch:
                {
                    float strength = EvidenceProbe.Evaluate(ghost, EvidenceType.Ultraviolet, origin, 4.5f, clarity);
                    bool markingNear = Game.Session.Events != null && Game.Session.Events.HasMarkingNear(origin, 4f);
                    Signal = strength > 0f ? strength : (markingNear ? 0.6f : 0.05f);
                    Readout = strength > 0f ? "RESIDUE VISIBLE" : (markingNear ? "faint traces" : "clean surface");
                    StatusText = "sweep slowly";
                    CanLog = strength > 0f;
                    break;
                }

                case EquipmentId.Camera:
                {
                    float visual = EvidenceProbe.Evaluate(ghost, EvidenceType.Visual, origin, 14f, clarity);
                    float digital = EvidenceProbe.Evaluate(ghost, EvidenceType.Digital, origin, 6f, clarity);
                    bool inFrame = aiming && visual > 0f;
                    Signal = digital > 0f ? digital : (inFrame ? visual : 0f);
                    Readout = digital > 0f ? "SIGNAL SNOW" : (inFrame ? "SUBJECT IN FRAME" : "no subject");
                    StatusText = "press use to photograph";
                    CanLog = inFrame;
                    _pendingDigital = digital > 0f && aiming;
                    break;
                }

                case EquipmentId.VideoCamera:
                {
                    float reaction = EvidenceProbe.Evaluate(ghost, EvidenceType.Reaction, origin, 12f, clarity);
                    float telekinesis = EvidenceProbe.Evaluate(ghost, EvidenceType.Telekinesis, origin, 12f, clarity);
                    bool eventVisible = Game.Session.Events != null &&
                                        Time.time - Game.Session.Events.LastReactionTime < 5f;
                    Signal = eventVisible ? 0.8f : 0.1f;
                    Readout = IsOn ? (eventVisible ? "REC  ◉ event in frame" : "REC  ◉") : "standby";
                    StatusText = "recording while held";
                    CanLog = eventVisible && (reaction > 0f || telekinesis > 0f);
                    _pendingTelekinesis = telekinesis > 0f;
                    break;
                }

                case EquipmentId.FieldRecorder:
                {
                    float residual = EvidenceProbe.Evaluate(ghost, EvidenceType.Residual, origin, 7f, clarity);
                    Signal = residual > 0f ? residual : 0.1f;
                    Readout = residual > 0f ? "EVP LAYER DETECTED" : "— silent —";
                    StatusText = "playback available";
                    CanLog = residual > 0f;
                    break;
                }

                case EquipmentId.ChalkKit:
                {
                    Marking marking = Game.Session.Events != null ? Game.Session.Events.NearestMarking(origin, 3.2f) : null;
                    float script = EvidenceProbe.Evaluate(ghost, EvidenceType.Script, origin, 3.5f, clarity);
                    if (marking != null) { Readout = "\"" + marking.Text + "\""; StatusText = "marking within reach"; }
                    else { Readout = script > 0f ? "fresh residue" : "no marking"; StatusText = "press use to trace"; }
                    Signal = marking != null ? 0.9f : (script > 0f ? script : 0f);
                    CanLog = marking != null && script > 0f;
                    break;
                }

                case EquipmentId.MotionSensor:
                {
                    Readout = IsDeployed ? (Triggered ? "TRIGGERED" : "armed") : "press use to place";
                    StatusText = IsDeployed ? "watching this doorway" : "portable tripwire";
                    break;
                }

                case EquipmentId.ParanormalSensor:
                {
                    float strength = EvidenceProbe.Evaluate(ghost, EvidenceType.Electromagnetic, origin, 16f, clarity);
                    Vector3 toGhost = ghost.transform.position - origin;
                    string direction = AngleName(Vector3.SignedAngle(Owner.transform.forward, toGhost, Vector3.up));
                    Readout = strength > 0f ? ("PRESENCE " + direction) : "no presence";
                    StatusText = strength > 0f ? ("distance " + Mathf.RoundToInt(toGhost.magnitude) + "m") : "sweeping";
                    Signal = strength > 0f ? Mathf.Clamp01(1f - toGhost.magnitude / 16f) : 0f;
                    break;
                }

                case EquipmentId.Ward:
                    Readout = "consecrated plate";
                    StatusText = IsDeployed ? "placed" : "press use to place";
                    break;

                case EquipmentId.Emitter:
                    Readout = IsOn ? "EMITTING" : "idle";
                    StatusText = "press use to force a manifestation";
                    break;

                case EquipmentId.Flashlight:
                    Readout = IsOn ? "ON" : "OFF";
                    StatusText = "press use to toggle";
                    break;

                case EquipmentId.StrongLight:
                    Readout = IsOn ? "ON  (dense beam)" : "OFF";
                    StatusText = "entities dislike this";
                    break;
            }

            // Held-item sway: a small procedural animation so tools do not look welded to the camera.
            if (_modelRoot != null && IsEquipped && Owner != null)
            {
                float speed = Owner.MoveSpeed;
                float amplitude = Mathf.Lerp(0.004f, 0.016f, Mathf.Clamp01(speed / 4f));
                _modelRoot.transform.localPosition = new Vector3(
                    Mathf.Sin(Time.time * 2.4f) * amplitude,
                    Mathf.Sin(Time.time * 4.8f) * amplitude * 0.6f - 0.01f,
                    0f);
                _modelRoot.transform.localRotation = Quaternion.Euler(
                    Mathf.Sin(Time.time * 2.4f) * 1.2f, 0f, Mathf.Cos(Time.time * 1.9f) * 1.4f);
            }
        }

        private bool _pendingDigital;
        private bool _pendingTelekinesis;

        private void UpdateDeployed(float dt)
        {
            if (Definition.Id != EquipmentId.MotionSensor && Definition.Id != EquipmentId.FieldRecorder) return;
            GhostController ghost = Ghost;
            if (ghost == null) return;

            if (Definition.Id == EquipmentId.MotionSensor)
            {
                float distance = Vector3.Distance(ghost.transform.position, transform.position);
                bool detected = distance < 4.5f && ghost.Activity > 0.2f;
                if (detected && !Triggered && _autoLogCooldown <= 0f)
                {
                    Triggered = true;
                    _autoLogCooldown = 20f;
                    if (Game.Audio != null) Game.Audio.PlaySensorBeep(transform.position);
                    Game.Session.SubmitEvidence(EvidenceType.Motion, Owner);
                    Game.Session.Journal.Note("A motion sensor fired at empty air.");
                }
                else if (!detected && distance > 6f)
                {
                    Triggered = false;
                }
            }
            else
            {
                float residual = EvidenceProbe.Evaluate(ghost, EvidenceType.Residual, transform.position, 5f,
                    DifficultySettings.Current.EvidenceClarity);
                if (residual > 0.55f && _autoLogCooldown <= 0f)
                {
                    _autoLogCooldown = 35f;
                    Game.Session.SubmitEvidence(EvidenceType.Residual, Owner);
                    Game.Session.Journal.Note("The recorder captured a voice that was not in the room.");
                }
            }
        }

        // ------------------------------------------------------------------ use

        public void Use(PlayerRig player)
        {
            if (IsDeployed) { PickUp(); return; }
            if (Game.Session == null) return;

            switch (Definition.Id)
            {
                case EquipmentId.Flashlight:
                case EquipmentId.StrongLight:
                case EquipmentId.UvTorch:
                case EquipmentId.Emitter:
                    IsOn = !IsOn;
                    break;

                case EquipmentId.SpiritRadio:
                    _radioQuestionPending = true;
                    _radioAnswerTimer = 2.2f;
                    if (Game.Audio != null) Game.Audio.PlayRadioSweep(player.EyePosition);
                    GhostController ghost = Ghost;
                    if (ghost != null) EvidenceProbe.NotifyScanned(ghost, EvidenceType.Radio);
                    break;

                case EquipmentId.Camera:
                    TakePhoto(player);
                    break;

                case EquipmentId.VideoCamera:
                case EquipmentId.FieldMeter:
                case EquipmentId.ThermalProbe:
                case EquipmentId.FieldRecorder:
                case EquipmentId.ParanormalSensor:
                    LogReadout(player);
                    break;

                case EquipmentId.ChalkKit:
                    if (Game.Session.Events != null && Game.Session.Events.HasMarkingNear(player.EyePosition, 3.2f))
                    {
                        if (CanLog) LogReadout(player);
                        else
                        {
                            Game.Session.Events.EraseNearestMarking(player.EyePosition, 3.2f);
                            Game.Toast("Marking erased");
                        }
                    }
                    else LogReadout(player);
                    break;

                case EquipmentId.MotionSensor:
                case EquipmentId.Ward:
                    Deploy(player);
                    break;
            }
        }

        private void TakePhoto(PlayerRig player)
        {
            if (Game.Audio != null) Game.Audio.PlayCameraShutter(player.EyePosition);
            GhostController ghost = Ghost;
            if (ghost != null)
            {
                EvidenceProbe.NotifyScanned(ghost, EvidenceType.Visual);
                if (ghost.Definition.Id == "mirrorveil" || ghost.Definition.Id == "tallowman")
                {
                    ghost.RaiseActivity(0.12f);
                }
            }

            if (_pendingDigital && ghost != null)
            {
                Game.Session.SubmitEvidence(EvidenceType.Digital, player);
                Game.Session.Journal.Note("Every photograph near that spot comes out as static.");
                _pendingDigital = false;
                return;
            }
            LogReadout(player);
        }

        private void LogReadout(PlayerRig player)
        {
            if (!CanLog || Definition.Produces == null || _logCooldown > 0f)
            {
                if (Game.Session != null && Game.Session.Evidence.Count > 0)
                    Game.Toast("Nothing to log — reading is not strong enough");
                return;
            }
            _logCooldown = 1.2f;
            EvidenceType type = Definition.Produces.Value;

            if (Definition.Id == EquipmentId.VideoCamera && _pendingTelekinesis)
            {
                Game.Session.SubmitEvidence(EvidenceType.Telekinesis, player);
                Game.Session.Journal.Note("Something moved on camera with nobody near it.");
                return;
            }

            Game.Session.SubmitEvidence(type, player);
            GhostController ghost = Ghost;
            if (ghost != null) EvidenceProbe.NotifyScanned(ghost, type);
        }

        private void Deploy(PlayerRig player)
        {
            Vector3 position = player.transform.position + player.transform.forward * 0.9f;
            position.y = 0.08f;
            transform.SetParent(Game.Session.WorldRoot, true);
            transform.position = position;
            IsDeployed = true;
            IsEquipped = false;
            _deployTime = Time.time;
            _modelRoot.SetActive(true);
            if (_lamp != null) _lamp.enabled = false;

            if (Definition.Id == EquipmentId.Ward)
            {
                Game.Session.AddWard(new WardPoint(position, 5.5f));
                Game.Toast("Ward placed");
            }
            else
            {
                Game.Toast(Definition.Name + " deployed");
            }
            Game.Session.SubmitEvidencePlacement(this);
        }

        public void PickUp()
        {
            if (!IsDeployed) return;
            IsDeployed = false;
            if (Owner != null)
            {
                transform.SetParent(Owner.HandAnchor, false);
                transform.localPosition = Vector3.zero;
                transform.localRotation = Quaternion.identity;
            }
            if (Game.Session != null && Definition.Id == EquipmentId.Ward)
            {
                Game.Session.RemoveWardNear(transform.position);
            }
        }

        public void DropToWorld(PlayerRig player)
        {
            if (player == null) return;
            transform.SetParent(Game.Session != null ? Game.Session.WorldRoot : null, true);
            Vector3 position = player.transform.position + player.transform.forward * 1.1f;
            position.y = 0.12f;
            transform.position = position;
            IsEquipped = false;
            IsDeployed = true;
            if (_modelRoot != null) _modelRoot.SetActive(true);
            if (Game.Session != null) Game.Session.SubmitEvidencePlacement(this);
        }

        public void Interact(PlayerRig player)
        {
            if (!IsDeployed || player == null) return;
            if (player.Inventory == null) return;

            // Picking up re-attaches to the first free slot of the same equipment id.
            IsDeployed = false;
            transform.SetParent(player.HandAnchor, false);
            transform.localPosition = Vector3.zero;
            transform.localRotation = Quaternion.identity;
            IsEquipped = true;
            Owner = player;
            if (Game.Session != null && Definition.Id == EquipmentId.Ward)
            {
                Game.Session.RemoveWardNear(transform.position);
            }
            Game.Toast(Definition.Name + " recovered");
        }

        private static string AngleName(float signedAngle)
        {
            float abs = Mathf.Abs(signedAngle);
            if (abs < 30f) return "AHEAD";
            if (abs > 150f) return "BEHIND";
            return signedAngle > 0f ? "RIGHT" : "LEFT";
        }

        private static string RandomResponse()
        {
            string[] lines =
            {
                "…leave…", "…cold…", "…not alone…", "…behind you…", "…name…", "…stay…", "…nine…", "…waiting…"
            };
            return lines[Random.Range(0, lines.Length)];
        }

        public float BatteryPercent { get { return Definition.Battery <= 0f ? 100f : Mathf.Clamp01(Battery / Definition.Battery) * 100f; } }
        public float DeployedSeconds { get { return IsDeployed ? Time.time - _deployTime : 0f; } }
    }
}
