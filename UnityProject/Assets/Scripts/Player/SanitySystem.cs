using TillDie.Core;
using TillDie.World;
using UnityEngine;

namespace TillDie.Player
{
    /// <summary>
    /// Fear is a resource, not a cutscene. It drains from real conditions in the world, it changes
    /// what the player hears and sees, and it is fed back into the ghost's targeting.
    /// </summary>
    public sealed class SanitySystem
    {
        public PlayerRig Owner;
        public float Value = 100f;
        public float LastRate;
        public string DominantCause = "";
        public float ShakeAmount;
        public bool IsHallucinating;

        private float _hallucinationTimer = 40f;
        private float _breathTimer;
        private float _audioTimer;
        private AudioLowPassFilter _lowPass;
        private AudioSource _breath;

        public bool Low { get { return Value < 38f; } }
        public bool Critical { get { return Value < 18f; } }

        public void Bind(PlayerRig owner)
        {
            Owner = owner;
            if (owner.Cam != null)
            {
                _lowPass = owner.Cam.GetComponent<AudioLowPassFilter>();
                if (_lowPass == null) _lowPass = owner.Cam.gameObject.AddComponent<AudioLowPassFilter>();
                _lowPass.cutoffFrequency = 22000f;
            }
        }

        public void Add(float amount)
        {
            Value = Mathf.Clamp(Value + amount, 0f, 100f);
        }

        public void Tick(float dt)
        {
            if (Owner == null || !Owner.IsAlive) return;

            float rate = 0f;
            string cause = "";

            // --- darkness ---------------------------------------------------------------
            int litNearby = 0;
            if (Game.Session != null)
            {
                LightFixture[] lights = Game.Session.Lights;
                if (lights != null)
                {
                    for (int i = 0; i < lights.Length; i++)
                    {
                        LightFixture light = lights[i];
                        if (light == null || !light.IsOn || light.Failed) continue;
                        if ((light.transform.position - Owner.transform.position).sqrMagnitude < 81f) litNearby++;
                    }
                }
            }
            bool torchLit = Owner.TorchOn && Owner.TorchBattery > 0.5f;
            if (litNearby == 0 && !torchLit) { rate += 0.55f; cause = "Darkness"; }
            else if (litNearby == 0 && torchLit) { rate += 0.12f; if (cause == "") cause = "Isolation"; }

            // --- isolation --------------------------------------------------------------
            float nearestMate = 999f;
            if (Game.Session != null)
            {
                var players = Game.Session.Players;
                for (int i = 0; i < players.Count; i++)
                {
                    PlayerRig p = players[i];
                    if (p == null || p == Owner || !p.IsAlive) continue;
                    float d = Vector3.Distance(p.transform.position, Owner.transform.position);
                    if (d < nearestMate) nearestMate = d;
                }
            }
            if (nearestMate > 12f) { rate += 0.30f; if (cause == "") cause = "Being alone"; }

            // --- ghost proximity --------------------------------------------------------
            if (Game.Session != null && Game.Session.Ghost != null)
            {
                float dist = Vector3.Distance(Game.Session.Ghost.transform.position, Owner.transform.position);
                if (dist < 9f)
                {
                    float proximity = Mathf.InverseLerp(9f, 1.5f, dist);
                    rate += proximity * 1.35f;
                    cause = "Presence";
                }
                if (dist < 7f && Game.Session.Ghost.IsManifesting)
                {
                    rate += 2.4f;
                    cause = "Manifestation";
                }
                if (dist < 6f && Game.Session.Ghost.Definition.Ability == Data.AbilityKind.Drown)
                {
                    rate += 3.2f;
                    cause = "Undertow";
                }
            }

            // --- hunt pressure -----------------------------------------------------------
            if (Game.Session != null && Game.Session.Hunt != null && Game.Session.Hunt.Active)
            {
                rate += 0.85f;
                if (cause == "") cause = "Hunt";
            }

            if (Owner.IsHidden) rate *= 0.45f;

            float difficulty = DifficultySettings.Current.SanityDrain;
            rate *= difficulty;

            LastRate = rate;
            DominantCause = cause;

            Value = Mathf.Clamp(Value - rate * dt, 0f, 100f);
            if (Value > 96f && rate <= 0f) Value = Mathf.Min(100f, Value + 0.6f * dt);

            ApplyEffects(dt);
        }

        private void ApplyEffects(float dt)
        {
            float fear = 1f - Value / 100f;

            if (_lowPass != null)
            {
                float target = Mathf.Lerp(22000f, 620f, Mathf.Pow(fear, 1.4f));
                _lowPass.cutoffFrequency = Mathf.Lerp(_lowPass.cutoffFrequency, target, dt * 2f);
            }

            ShakeAmount = Value < 55f ? (55f - Value) / 55f * 0.0028f : 0f;

            // Heavy breathing at low sanity, played from the player's own head, not the world.
            _breathTimer -= dt;
            if (Value < 55f && _breathTimer <= 0f && Game.Audio != null)
            {
                _breathTimer = Value < 25f ? 1.55f : 2.6f;
                if (_breath != null) Game.Audio.PlayBreath(_breath);
            }

            // Hallucinations: real spawned phantoms and false events, never damage.
            _hallucinationTimer -= dt;
            if (_hallucinationTimer <= 0f)
            {
                _hallucinationTimer = Value < 25f ? 22f : (Value < 45f ? 45f : 95f);
                if (Value < 62f && Game.Session != null && Game.Session.Events != null && Owner.IsLocal)
                {
                    Game.Session.Events.RequestHallucination(Owner);
                }
            }

            _audioTimer -= dt;
            if (_audioTimer <= 0f)
            {
                _audioTimer = 3f;
                if (Value < 30f && Game.Audio != null && Owner.IsLocal)
                {
                    Game.Audio.PlayWhisper(Owner.EyePosition, 0.35f);
                }
            }

            IsHallucinating = Value < 40f;
        }

        public void BindBreath(AudioSource source)
        {
            _breath = source;
        }
    }
}
