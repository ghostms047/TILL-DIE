using UnityEngine;

namespace TillDie.World
{
    /// <summary>
    /// One lamp. Lights are culled by distance from the active camera so a building can own dozens of
    /// them while only the nearest few ever cost a draw.
    /// </summary>
    public sealed class LightFixture : MonoBehaviour
    {
        public int NetId;
        public Vector2Int Tile;
        public int RoomIndex = -1;
        public bool IsOn = true;
        public bool Failed;
        public float BaseIntensity = 2.1f;

        private Light _light;
        private Renderer _bulb;
        private Material _bulbMaterial;
        private Color _baseColor = new Color(1f, 0.82f, 0.6f);
        private float _flickerUntil;
        private float _failUntil;
        private float _cullTimer;
        private bool _visible = true;

        private static readonly int EmissionColor = Shader.PropertyToID("_EmissionColor");
        private static readonly int BaseColor = Shader.PropertyToID("_BaseColor");
        private static readonly int ColorId = Shader.PropertyToID("_Color");

        public void Configure(int netId, Vector2Int tile, int roomIndex, Light light, Renderer bulb, Color color, float intensity)
        {
            NetId = netId;
            Tile = tile;
            RoomIndex = roomIndex;
            _light = light;
            _bulb = bulb;
            _baseColor = color;
            BaseIntensity = intensity;

            if (_bulb != null)
            {
                _bulbMaterial = _bulb.material; // instance: each lamp can fail independently
                if (_bulbMaterial.HasProperty(EmissionColor))
                {
                    _bulbMaterial.EnableKeyword("_EMISSION");
                    _bulbMaterial.SetColor(EmissionColor, color * 1.6f);
                }
            }

            ApplyState();
        }

        public void SetOn(bool on, bool network)
        {
            IsOn = on;
            if (on) Failed = false;
            ApplyState();
        }

        public void FailFor(float seconds)
        {
            Failed = true;
            _failUntil = Time.time + seconds;
            ApplyState();
        }

        public void Flicker(float seconds)
        {
            _flickerUntil = Time.time + seconds;
        }

        private void ApplyState()
        {
            bool lit = IsOn && !Failed;
            if (_light != null)
            {
                _light.enabled = lit && _visible;
                _light.intensity = lit ? BaseIntensity : 0f;
                _light.color = _baseColor;
            }
            if (_bulbMaterial != null && _bulbMaterial.HasProperty(EmissionColor))
            {
                _bulbMaterial.SetColor(EmissionColor, lit ? _baseColor * 1.6f : Color.black);
            }
        }

        private void Update()
        {
            _cullTimer -= Time.deltaTime;
            if (_cullTimer <= 0f)
            {
                _cullTimer = 0.35f;
                Camera cam = Camera.main;
                float dist = cam != null ? Vector3.Distance(cam.transform.position, transform.position) : 0f;
                bool shouldBeVisible = dist < 34f;
                if (shouldBeVisible != _visible)
                {
                    _visible = shouldBeVisible;
                    ApplyState();
                }
            }

            if (Failed && Time.time > _failUntil)
            {
                Failed = false;
                ApplyState();
            }

            if (_light != null && _light.enabled)
            {
                if (Time.time < _flickerUntil)
                {
                    _light.intensity = BaseIntensity * (Random.value > 0.45f ? 0.15f : 1f);
                }
                else if (Mathf.Abs(_light.intensity - BaseIntensity) > 0.01f)
                {
                    _light.intensity = BaseIntensity;
                }
            }
        }
    }
}
