using System.Collections.Generic;
using UnityEngine;

namespace TillDie.Systems
{
    /// <summary>
    /// All audio is generated: noise beds, filtered whispers, creaks, static and tones. This keeps the
    /// build asset-free, gives each entity its own voice colour, and costs a few milliseconds at load.
    /// </summary>
    public static class ProceduralAudio
    {
        public const int SampleRate = 22050;
        private static readonly Dictionary<string, AudioClip> Cache = new Dictionary<string, AudioClip>();

        public static AudioClip Get(string key)
        {
            AudioClip clip;
            return Cache.TryGetValue(key, out clip) ? clip : null;
        }

        private static AudioClip Store(string key, float[] data)
        {
            AudioClip clip = AudioClip.Create(key, data.Length, 1, SampleRate, false);
            clip.SetData(data, 0);
            Cache[key] = clip;
            return clip;
        }

        public static AudioClip Footstep(bool soft)
        {
            string key = soft ? "step_soft" : "step";
            AudioClip existing = Get(key);
            if (existing != null) return existing;

            int length = (int)(SampleRate * 0.22f);
            float[] data = new float[length];
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Exp(-t * 16f);
                float noise = (Random.value * 2f - 1f) * env * (soft ? 0.18f : 0.34f);
                float thump = Mathf.Sin(t * Mathf.PI * 90f) * Mathf.Exp(-t * 22f) * (soft ? 0.10f : 0.20f);
                data[i] = noise + thump;
            }
            return Store(key, data);
        }

        public static AudioClip DoorCreak()
        {
            AudioClip existing = Get("door_creak");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 1.25f);
            float[] data = new float[length];
            float phase = 0f;
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Sin(t * Mathf.PI) * 0.6f;
                float freq = 140f + Mathf.Sin(t * 9f) * 60f + t * 120f;
                phase += freq / SampleRate * Mathf.PI * 2f;
                float tone = Mathf.Sin(phase) * 0.09f;
                float creak = (Random.value * 2f - 1f) * 0.05f * Mathf.Sin(t * 30f);
                data[i] = (tone + creak) * env;
            }
            return Store("door_creak", data);
        }

        public static AudioClip Whisper(int variant)
        {
            string key = "whisper_" + variant;
            AudioClip existing = Get(key);
            if (existing != null) return existing;

            int length = (int)(SampleRate * 2.4f);
            float[] data = new float[length];
            float lp = 0f;
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Sin(Mathf.Clamp01(t * 3.4f) * Mathf.PI) * 0.55f;
                float noise = Random.value * 2f - 1f;
                lp += (noise - lp) * 0.22f;
                // Syllable rhythm: amplitude gated noise shaped into word-like bursts.
                float syllable = Mathf.Max(0f, Mathf.Sin(t * 34f + variant * 2.1f));
                syllable = Mathf.Pow(syllable, 2.4f);
                float breath = Mathf.Sin(t * 260f) * 0.02f;
                data[i] = (lp * 0.55f * syllable + breath) * env;
            }
            return Store(key, data);
        }

        public static AudioClip StaticNoise()
        {
            AudioClip existing = Get("static");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 1.6f);
            float[] data = new float[length];
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = 0.4f + 0.6f * (0.5f + 0.5f * Mathf.Sin(t * 40f));
                data[i] = (Random.value * 2f - 1f) * 0.12f * env;
            }
            return Store("static", data);
        }

        public static AudioClip Sweep()
        {
            AudioClip existing = Get("radio_sweep");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 1.1f);
            float[] data = new float[length];
            float phase = 0f;
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float freq = Mathf.Lerp(400f, 2400f, t);
                phase += freq / SampleRate * Mathf.PI * 2f;
                float tone = Mathf.Sin(phase) * 0.05f * (1f - t);
                data[i] = tone + (Random.value * 2f - 1f) * 0.04f;
            }
            return Store("radio_sweep", data);
        }

        public static AudioClip WhisperVoice(int variant)
        {
            string key = "voice_" + variant;
            AudioClip existing = Get(key);
            if (existing != null) return existing;

            int length = (int)(SampleRate * 1.9f);
            float[] data = new float[length];
            float lp = 0f;
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Sin(t * Mathf.PI) * 0.7f;
                float noise = Random.value * 2f - 1f;
                lp += (noise - lp) * (0.08f + 0.12f * Mathf.Abs(Mathf.Sin(t * 12f)));
                float carrier = Mathf.Sin(t * 180f + Mathf.Sin(t * 24f) * 3f) * 0.04f;
                data[i] = (lp * 0.4f + carrier) * env;
            }
            return Store(key, data);
        }

        public static AudioClip GhostBreath()
        {
            AudioClip existing = Get("ghost_breath");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 3f);
            float[] data = new float[length];
            float lp = 0f;
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Pow(Mathf.Sin(t * Mathf.PI), 1.5f);
                lp += ((Random.value * 2f - 1f) - lp) * 0.06f;
                data[i] = lp * 0.35f * env;
            }
            return Store("ghost_breath", data);
        }

        public static AudioClip Scream()
        {
            AudioClip existing = Get("scream");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 1.1f);
            float[] data = new float[length];
            float phase = 0f;
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Exp(-t * 3.2f) * Mathf.Clamp01(t * 24f);
                float freq = Mathf.Lerp(820f, 340f, t) + Mathf.Sin(t * 60f) * 40f;
                phase += freq / SampleRate * Mathf.PI * 2f;
                float growl = Mathf.Sin(phase) * 0.16f;
                float noise = (Random.value * 2f - 1f) * 0.10f;
                data[i] = (growl + noise) * env;
            }
            return Store("scream", data);
        }

        public static AudioClip Heartbeat()
        {
            AudioClip existing = Get("heartbeat");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 1.2f);
            float[] data = new float[length];
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)SampleRate;
                float beat = 0f;
                beat += Mathf.Sin(t * Mathf.PI * 2f * 62f) * Mathf.Exp(-t * 12f) * 0.25f;
                float t2 = t - 0.28f;
                if (t2 > 0f) beat += Mathf.Sin(t2 * Mathf.PI * 2f * 54f) * Mathf.Exp(-t2 * 12f) * 0.18f;
                data[i] = beat;
            }
            return Store("heartbeat", data);
        }

        public static AudioClip Breath(float inhale)
        {
            int length = (int)(SampleRate * 1.8f);
            float[] data = new float[length];
            float lp = 0f;
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Sin(t * Mathf.PI) * 0.5f;
                lp += ((Random.value * 2f - 1f) - lp) * 0.04f;
                data[i] = lp * 0.28f * env;
            }
            return Store(inhale > 0f ? "breath_in" : "breath_out", data);
        }

        public static AudioClip Ambient(string flavour)
        {
            string key = "ambient_" + flavour;
            AudioClip existing = Get(key);
            if (existing != null) return existing;

            int seconds = 12;
            int length = SampleRate * seconds;
            float[] data = new float[length];
            float lp = 0f;
            float lp2 = 0f;
            int seed = flavour.GetHashCode();
            float rumbleFreq = 44f + (Mathf.Abs(seed) % 22);

            for (int i = 0; i < length; i++)
            {
                float t = i / (float)SampleRate;
                float noise = Random.value * 2f - 1f;
                lp += (noise - lp) * 0.012f;
                lp2 += (lp - lp2) * 0.04f;
                float rumble = Mathf.Sin(t * Mathf.PI * 2f * rumbleFreq) * 0.02f;
                float air = lp2 * 0.5f;
                // Slow swell so the bed never sits perfectly still.
                float swell = 0.75f + 0.25f * Mathf.Sin(t * 0.35f + seed % 6);
                data[i] = (air + rumble) * swell * 0.6f;
            }
            return Store(key, data);
        }

        public static AudioClip PropScrape()
        {
            AudioClip existing = Get("prop_scrape");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 0.7f);
            float[] data = new float[length];
            float lp = 0f;
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Sin(t * Mathf.PI) * 0.4f;
                lp += ((Random.value * 2f - 1f) - lp) * 0.3f;
                data[i] = lp * env;
            }
            return Store("prop_scrape", data);
        }

        public static AudioClip Electrical()
        {
            AudioClip existing = Get("electrical");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 0.9f);
            float[] data = new float[length];
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Exp(-t * 2.4f);
                float buzz = Mathf.Sign(Mathf.Sin(t * SampleRate * 1.2f)) * 0.05f;
                float noise = (Random.value * 2f - 1f) * 0.06f;
                if (Random.value < 0.02f) noise *= 4f;
                data[i] = (buzz + noise) * env;
            }
            return Store("electrical", data);
        }

        public static AudioClip Beep()
        {
            AudioClip existing = Get("beep");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 0.18f);
            float[] data = new float[length];
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Exp(-t * 6f);
                data[i] = Mathf.Sin(t * Mathf.PI * 2f * 1180f) * 0.18f * env;
            }
            return Store("beep", data);
        }

        public static AudioClip Shutter()
        {
            AudioClip existing = Get("shutter");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 0.14f);
            float[] data = new float[length];
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Exp(-t * 30f);
                data[i] = (Random.value * 2f - 1f) * 0.3f * env;
            }
            return Store("shutter", data);
        }

        public static AudioClip MetalImpact()
        {
            AudioClip existing = Get("metal_impact");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 1.4f);
            float[] data = new float[length];
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)SampleRate;
                float env = Mathf.Exp(-t * 4f);
                float ring = Mathf.Sin(t * Mathf.PI * 2f * 320f) * 0.12f +
                             Mathf.Sin(t * Mathf.PI * 2f * 517f) * 0.07f +
                             Mathf.Sin(t * Mathf.PI * 2f * 903f) * 0.04f;
                data[i] = ring * env;
            }
            return Store("metal_impact", data);
        }

        public static AudioClip Choir()
        {
            AudioClip existing = Get("choir");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 3.4f);
            float[] data = new float[length];
            float[] phases = new float[5];
            float[] freqs = { 146.8f, 220f, 293.6f, 349.2f, 440f };
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Sin(t * Mathf.PI) * 0.5f;
                float sum = 0f;
                for (int v = 0; v < freqs.Length; v++)
                {
                    float vibrato = 1f + Mathf.Sin(t * 12f + v) * 0.004f;
                    phases[v] += freqs[v] * vibrato / SampleRate * Mathf.PI * 2f;
                    sum += Mathf.Sin(phases[v]) * 0.035f;
                }
                data[i] = sum * env;
            }
            return Store("choir", data);
        }

        public static AudioClip HuntTone()
        {
            AudioClip existing = Get("hunt_tone");
            if (existing != null) return existing;

            int length = (int)(SampleRate * 2.6f);
            float[] data = new float[length];
            float phase = 0f;
            for (int i = 0; i < length; i++)
            {
                float t = i / (float)length;
                float env = Mathf.Clamp01(t * 8f) * Mathf.Clamp01((1f - t) * 4f);
                float freq = Mathf.Lerp(120f, 52f, t);
                phase += freq / SampleRate * Mathf.PI * 2f;
                data[i] = (Mathf.Sin(phase) * 0.22f + Mathf.Sin(phase * 2.02f) * 0.08f) * env;
            }
            return Store("hunt_tone", data);
        }

        public static void Prewarm()
        {
            Footstep(false);
            Footstep(true);
            DoorCreak();
            Whisper(0);
            Whisper(1);
            StaticNoise();
            Sweep();
            GhostBreath();
            Scream();
            Heartbeat();
            PropScrape();
            Electrical();
            Beep();
            Shutter();
            MetalImpact();
            Choir();
            HuntTone();
        }
    }
}
