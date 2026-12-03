using System;
using TillDie.Player;
using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.UI;

namespace TillDie.UI
{
    /// <summary>
    /// Mobile control layer: left thumb joystick, right thumb look area, and a small action cluster.
    /// Every control writes into TouchInput, which the desktop keyboard also feeds, so both paths run
    /// through one contract.
    /// </summary>
    public sealed class TouchControls : MonoBehaviour
    {
        public static TouchControls Instance;

        private GameObject _root;
        private Joystick _joystick;
        private Text[] _slotLabels;

        public bool Visible { get; private set; }

        public void Build(Transform canvas)
        {
            Instance = this;
            _root = new GameObject("TouchControls");
            _root.transform.SetParent(canvas, false);
            RectTransform rootRect = UIB.Rect(_root);
            rootRect.anchorMin = Vector2.zero;
            rootRect.anchorMax = Vector2.one;
            rootRect.offsetMin = Vector2.zero;
            rootRect.offsetMax = Vector2.zero;

            // Look area sits behind every button so drags anywhere else rotate the camera.
            GameObject lookGo = new GameObject("LookArea");
            lookGo.transform.SetParent(_root.transform, false);
            Image lookImage = lookGo.AddComponent<Image>();
            lookImage.color = new Color(0f, 0f, 0f, 0f);
            lookImage.raycastTarget = true;
            RectTransform lookRect = UIB.Rect(lookGo);
            lookRect.anchorMin = Vector2.zero;
            lookRect.anchorMax = Vector2.one;
            lookRect.offsetMin = Vector2.zero;
            lookRect.offsetMax = Vector2.zero;
            lookGo.AddComponent<TouchLookArea>();

            BuildJoystick();
            BuildActions();
            BuildSlots();
            SetVisible(false);
        }

        private void BuildJoystick()
        {
            GameObject bg = new GameObject("Joystick");
            bg.transform.SetParent(_root.transform, false);
            Image bgImage = bg.AddComponent<Image>();
            bgImage.color = new Color(1f, 1f, 1f, 0.09f);
            bgImage.raycastTarget = true;
            RectTransform bgRect = UIB.Rect(bg);
            bgRect.anchorMin = new Vector2(0f, 0f);
            bgRect.anchorMax = new Vector2(0f, 0f);
            bgRect.pivot = new Vector2(0.5f, 0.5f);
            bgRect.sizeDelta = new Vector2(210f, 210f);
            bgRect.anchoredPosition = new Vector2(170f, 190f);

            GameObject handle = new GameObject("Handle");
            handle.transform.SetParent(bg.transform, false);
            Image handleImage = handle.AddComponent<Image>();
            handleImage.color = new Color(1f, 1f, 1f, 0.20f);
            handleImage.raycastTarget = false;
            RectTransform handleRect = UIB.Rect(handle);
            handleRect.anchorMin = new Vector2(0.5f, 0.5f);
            handleRect.anchorMax = new Vector2(0.5f, 0.5f);
            handleRect.pivot = new Vector2(0.5f, 0.5f);
            handleRect.sizeDelta = new Vector2(92f, 92f);
            handleRect.anchoredPosition = Vector2.zero;

            _joystick = bg.AddComponent<Joystick>();
            _joystick.Setup(bgRect, handleRect, 82f);
        }

        private void BuildActions()
        {
            MakeButton("Sprint", Localization.T("Sprint"), new Vector2(1f, 0f), new Vector2(-268f, 300f), 116f,
                ButtonMode.Hold, () => TouchInput.SprintHeld = true, () => TouchInput.SprintHeld = false);

            MakeButton("Crouch", Localization.T("Crouch"), new Vector2(1f, 0f), new Vector2(-372f, 196f), 100f,
                ButtonMode.Press, () => TouchInput.CrouchToggleRequested = true, null);

            MakeButton("Interact", Localization.T("Use"), new Vector2(1f, 0f), new Vector2(-150f, 322f), 124f,
                ButtonMode.Press, () => TouchInput.InteractRequested = true, null);

            MakeButton("Use", Localization.T("Fire"), new Vector2(1f, 0f), new Vector2(-136f, 168f), 148f,
                ButtonMode.Press, () => TouchInput.UseRequested = true, null);

            MakeButton("Torch", Localization.T("Torch"), new Vector2(1f, 1f), new Vector2(-92f, -78f), 88f,
                ButtonMode.Press, () => TouchInput.TorchToggleRequested = true, null);
        }

        private void BuildSlots()
        {
            _slotLabels = new Text[4];
            for (int i = 0; i < 4; i++)
            {
                int slot = i;
                GameObject go = new GameObject("Slot" + i);
                go.transform.SetParent(_root.transform, false);
                Image image = go.AddComponent<Image>();
                image.color = new Color(0.06f, 0.06f, 0.07f, 0.72f);
                image.raycastTarget = true;
                RectTransform rect = UIB.Rect(go);
                rect.anchorMin = new Vector2(0.5f, 0f);
                rect.anchorMax = new Vector2(0.5f, 0f);
                rect.pivot = new Vector2(0.5f, 0.5f);
                rect.sizeDelta = new Vector2(96f, 96f);
                rect.anchoredPosition = new Vector2(-160f + i * 106f, 74f);

                TouchButton button = go.AddComponent<TouchButton>();
                button.Mode = ButtonMode.Press;
                button.OnPress = () =>
                {
                    TouchInput.InventorySlotRequested = true;
                    TouchInput.SlotIndex = slot;
                };

                Text label = UIB.FreeText(go.transform, (i + 1).ToString(), 26, TextAnchor.MiddleCenter,
                    Vector2.zero, Vector2.one, Vector2.zero, Vector2.zero);
                label.raycastTarget = false;
                _slotLabels[i] = UIB.FreeText(go.transform, "", 12, TextAnchor.UpperCenter,
                    Vector2.zero, Vector2.one, new Vector2(4f, 6f), new Vector2(-4f, -6f), UIB.Dim);
            }
        }

        private void MakeButton(string name, string label, Vector2 anchor, Vector2 position, float size,
            ButtonMode mode, Action onPress, Action onRelease)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(_root.transform, false);
            Image image = go.AddComponent<Image>();
            image.color = new Color(1f, 1f, 1f, 0.13f);
            image.raycastTarget = true;

            RectTransform rect = UIB.Rect(go);
            rect.anchorMin = anchor;
            rect.anchorMax = anchor;
            rect.pivot = new Vector2(0.5f, 0.5f);
            rect.sizeDelta = new Vector2(size, size);
            rect.anchoredPosition = position;

            TouchButton button = go.AddComponent<TouchButton>();
            button.Mode = mode;
            button.OnPress = onPress;
            button.OnRelease = onRelease;

            Text text = UIB.FreeText(go.transform, label, 18, TextAnchor.MiddleCenter,
                Vector2.zero, Vector2.one, new Vector2(4f, 4f), new Vector2(-4f, -4f));
            text.raycastTarget = false;
        }

        public void SetVisible(bool visible)
        {
            Visible = visible;
            if (_root != null) _root.SetActive(visible);
            if (!visible)
            {
                TouchInput.Move = Vector2.zero;
                TouchInput.LookDelta = Vector2.zero;
                TouchInput.SprintHeld = false;
            }
        }

        public void SetSlotNames(string[] names)
        {
            if (_slotLabels == null) return;
            for (int i = 0; i < _slotLabels.Length; i++)
            {
                if (_slotLabels[i] == null) continue;
                _slotLabels[i].text = names != null && i < names.Length ? names[i] : "";
            }
        }
    }

    public enum ButtonMode
    {
        Press = 0,
        Hold = 1
    }

    public sealed class TouchButton : MonoBehaviour, IPointerDownHandler, IPointerUpHandler, IPointerExitHandler
    {
        public ButtonMode Mode;
        public Action OnPress;
        public Action OnRelease;

        private bool _held;

        public void OnPointerDown(PointerEventData eventData)
        {
            _held = true;
            if (OnPress != null) OnPress();
        }

        public void OnPointerUp(PointerEventData eventData)
        {
            if (!_held) return;
            _held = false;
            if (OnRelease != null) OnRelease();
        }

        public void OnPointerExit(PointerEventData eventData)
        {
            if (Mode == ButtonMode.Hold && _held)
            {
                _held = false;
                if (OnRelease != null) OnRelease();
            }
        }
    }

    public sealed class Joystick : MonoBehaviour, IPointerDownHandler, IDragHandler, IPointerUpHandler
    {
        private RectTransform _background;
        private RectTransform _handle;
        private float _radius = 82f;

        public void Setup(RectTransform background, RectTransform handle, float radius)
        {
            _background = background;
            _handle = handle;
            _radius = radius;
        }

        public void OnPointerDown(PointerEventData eventData)
        {
            UpdateStick(eventData);
        }

        public void OnDrag(PointerEventData eventData)
        {
            UpdateStick(eventData);
        }

        public void OnPointerUp(PointerEventData eventData)
        {
            TouchInput.Move = Vector2.zero;
            if (_handle != null) _handle.anchoredPosition = Vector2.zero;
        }

        private void UpdateStick(PointerEventData eventData)
        {
            if (_background == null) return;
            Vector2 local;
            if (!RectTransformUtility.ScreenPointToLocalPointInRectangle(_background, eventData.position,
                    eventData.pressEventCamera, out local))
                return;

            Vector2 normalized = local / _radius;
            if (normalized.magnitude > 1f) normalized = normalized.normalized;
            TouchInput.Move = normalized;
            if (_handle != null) _handle.anchoredPosition = normalized * _radius * 0.72f;
        }
    }

    public sealed class TouchLookArea : MonoBehaviour, IPointerDownHandler, IDragHandler, IPointerUpHandler
    {
        public void OnPointerDown(PointerEventData eventData)
        {
            TouchInput.Looking = true;
        }

        public void OnDrag(PointerEventData eventData)
        {
            TouchInput.LookDelta += eventData.delta;
        }

        public void OnPointerUp(PointerEventData eventData)
        {
            TouchInput.Looking = false;
        }
    }
}
