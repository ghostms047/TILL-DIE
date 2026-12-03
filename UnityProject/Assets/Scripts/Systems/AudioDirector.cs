using UnityEngine;

namespace TillDie.Systems
{
    /// <summary>
    /// Owns every sound. Uses a small pool of 3D sources plus one 2D ambience bed, and leans on silence:
    /// nothing plays constantly except a very quiet room tone, and hunts are announced by a low tone
    /// rather than music.
    /// </summary>
    public sealed class AudioDirector : MonoBehaviour
    {
        public AudioClip DoorCreak { get; private set; }
        public AudioClip PropScrape { get; private set; }

        private AudioSource[] _pool;
        private AudioSource _ambience;
        private AudioSource _ui;
        private AudioSource _breath;
        private float _silenceUntil;
        private float _creakTimer = 20f;
        private int _poolIndex;

        public void Initialize()
        {
            ProceduralAudio.Prewarm();
            DoorCreak = ProceduralAudio.DoorCreak();
            PropScrape = ProceduralAudio.PropScrape();

            _pool = new AudioSource[12];
            for (int i = 0; i < _pool.Length; i++)
            {
                GameObject go = new GameObject("SFX_" + i);
                go.transform.SetParent(transform, false);
                AudioSource source = go.AddComponent<AudioSource>();
                source.spatialBlend = 1f;
                source.rolloffMode = AudioRolloffMode.Linear;
                source.minDistance = 1f;
                source.maxDistance = 26f;
                source.playOnAwake = false;
                source.dopplerLevel = 0f;
                _pool[i] = source;
            }

            _ambience = gameObject.AddComponent<AudioSource>();
            _ambience.loop = true;
            _ambience.spatialBlend = 0f;
            _ambience.volume = 0.35f;
            _ambience.playOnAwake = false;

            _ui = gameObject.AddComponent<AudioSource>();
            _ui.spatialBlend = 0f;
            _ui.volume = 0.6f;

            _breath = gameObject.AddComponent<AudioSource>();
            _breath.spatialBlend = 0f;
            _breath.volume = 0.5f;

            ApplyVolumes();
        }

        public void ApplyVolumes()
        {
            AudioListener.volume = Core.GameSettings.MasterVolume;
            if (_ambience != null) _ambience.volume = 0.35f * Core.GameSettings.AmbienceVolume;
            if (_ui != null) _ui.volume = 0.6f * Core.GameSettings.SfxVolume;
            if (_breath != null) _breath.volume = 0.45f * Core.GameSettings.SfxVolume;
        }

        private AudioSource Next()
        {
            if (_pool == null) return null;
            for (int attempt = 0; attempt < _pool.Length; attempt++)
            {
                _poolIndex = (_poolIndex + 1) % _pool.Length;
                if (!_pool[_poolIndex].isPlaying) return _pool[_poolIndex];
            }
            return _pool[_poolIndex];
        }

        private void PlayAt(AudioClip clip, Vector3 position, float volume, float pitch = 1f)
        {
            if (clip == null) return;
            if (Time.time < _silenceUntil) volume *= 0.15f;
            AudioSource source = Next();
            if (source == null) return;
            source.transform.position = position;
            source.clip = clip;
            source.volume = volume * Core.GameSettings.SfxVolume;
            source.pitch = pitch;
            source.Play();
        }

        private void Play2D(AudioClip clip, float volume, float pitch = 1f)
        {
            if (clip == null || _ui == null) return;
            _ui.pitch = pitch;
            _ui.PlayOneShot(clip, volume * Core.GameSettings.SfxVolume);
        }

        // ------------------------------------------------------------------ gameplay hooks

        public void PlayFootstep(Vector3 position, bool crouched)
        {
            PlayAt(ProceduralAudio.Footstep(crouched), position, crouched ? 0.18f : 0.42f, Random.Range(0.94f, 1.08f));
        }

        public void PlayWhisper(Vector3 position, float volume)
        {
            PlayAt(ProceduralAudio.Whisper(Random.Range(0, 2)), position, volume, Random.Range(0.86f, 1.02f));
        }

        public void PlayDistantFootsteps(Vector3 position)
        {
            PlayAt(ProceduralAudio.Footstep(false), position, 0.3f, Random.Range(0.7f, 0.85f));
        }

        public void PlayElectrical(Vector3 position)
        {
            PlayAt(ProceduralAudio.Electrical(), position, 0.55f);
        }

        public void PlayShadowRush(Vector3 position)
        {
            PlayAt(ProceduralAudio.GhostBreath(), position, 0.6f, 0.8f);
            PlayAt(ProceduralAudio.StaticNoise(), position, 0.25f, 1.3f);
        }

        public void PlayMimicVoice(Vector3 position, string kind)
        {
            PlayAt(ProceduralAudio.WhisperVoice(Random.Range(0, 3)), position, 0.75f, Random.Range(0.95f, 1.05f));
        }

        public void PlayChoir(Vector3 position)
        {
            PlayAt(ProceduralAudio.Choir(), position, 0.5f);
        }

        public void PlayDrown(Vector3 position)
        {
            PlayAt(ProceduralAudio.GhostBreath(), position, 0.55f, 0.7f);
        }

        public void PlayGhostScream(Vector3 position)
        {
            PlayAt(ProceduralAudio.Scream(), position, 0.85f, Random.Range(0.9f, 1.05f));
        }

        public void PlayHuntStart()
        {
            Play2D(ProceduralAudio.HuntTone(), 0.9f);
            PlayAt(ProceduralAudio.Scream(), Camera.main != null ? Camera.main.transform.position : Vector3.zero, 0.4f, 0.7f);
        }

        public void PlayHuntEnd()
        {
            Play2D(ProceduralAudio.HuntTone(), 0.35f, 1.4f);
        }

        public void PlayRadioVoice(Vector3 position, string text)
        {
            PlayAt(ProceduralAudio.WhisperVoice(Random.Range(0, 3)), position, 0.55f, 1.1f);
        }

        public void PlayRadioSweep(Vector3 position)
        {
            PlayAt(ProceduralAudio.Sweep(), position, 0.35f);
        }

        public void PlayCameraShutter(Vector3 position)
        {
            PlayAt(ProceduralAudio.Shutter(), position, 0.5f);
        }

        public void PlaySensorBeep(Vector3 position)
        {
            PlayAt(ProceduralAudio.Beep(), position, 0.5f, 1.2f);
        }

        public void PlayMetalImpact(Vector3 position)
        {
            PlayAt(ProceduralAudio.MetalImpact(), position, 0.6f, Random.Range(0.9f, 1.1f));
        }

        public void PlayBreath(AudioSource source)
        {
            if (_breath == null) return;
            if (Time.time < _silenceUntil) return;
            _breath.clip = ProceduralAudio.Breath(1f);
            _breath.pitch = Random.Range(0.95f, 1.05f);
            _breath.Play();
        }

        public void PlayUISoft()
        {
            Play2D(ProceduralAudio.Beep(), 0.18f, 1.8f);
        }

        public void PlayDeath()
        {
            Play2D(ProceduralAudio.Scream(), 0.7f, 0.7f);
        }

        public void PlayRevive()
        {
            Play2D(ProceduralAudio.Beep(), 0.4f, 1.2f);
        }

        public void SetSilence(float seconds)
        {
            _silenceUntil = Time.time + seconds;
        }

        public void PlayAmbience(string flavour)
        {
            if (_ambience == null) return;
            _ambience.clip = ProceduralAudio.Ambient(flavour);
            _ambience.Play();
        }

        public void StopAmbience()
        {
            if (_ambience != null) _ambience.Stop();
        }

        private void Update()
        {
            if (Core.Game.Session == null) return;

            // Sparse room creaks so the building never feels inert.
            _creakTimer -= Time.deltaTime;
            if (_creakTimer <= 0f)
            {
                _creakTimer = Random.Range(18f, 45f);
                Vector3 point = Camera.main != null ? Camera.main.transform.position : Vector3.zero;
                Vector3 offset = new Vector3(Random.Range(-9f, 9f), 0.6f, Random.Range(-9f, 9f));
                PlayAt(ProceduralAudio.DoorCreak(), point + offset, 0.22f, Random.Range(0.7f, 0.9f));
            }
        }
    }
}
