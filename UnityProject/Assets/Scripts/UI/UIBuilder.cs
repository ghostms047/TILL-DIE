using System;
using UnityEngine;
using UnityEngine.UI;

namespace TillDie.UI
{
    /// <summary>
    /// Small factory for building the entire interface in code: panels with layout groups, text,
    /// buttons and dividers. Everything is mobile sized — 56px minimum touch targets.
    /// </summary>
    public static class UIB
    {
        public static readonly Color Ink = new Color(0.90f, 0.90f, 0.92f);
        public static readonly Color Dim = new Color(0.62f, 0.63f, 0.66f);
        public static readonly Color Accent = new Color(0.78f, 0.24f, 0.20f);
        public static readonly Color PanelDark = new Color(0.045f, 0.05f, 0.06f, 0.94f);
        public static readonly Color PanelLight = new Color(0.10f, 0.11f, 0.13f, 0.96f);
        public static readonly Color Line = new Color(1f, 1f, 1f, 0.10f);

        public static Canvas CreateCanvas(string name, int sortingOrder)
        {
            GameObject go = new GameObject(name);
            Canvas canvas = go.AddComponent<Canvas>();
            canvas.renderMode = RenderMode.ScreenSpaceOverlay;
            canvas.sortingOrder = sortingOrder;
            CanvasScaler scaler = go.AddComponent<CanvasScaler>();
            scaler.uiScaleMode = CanvasScaler.ScaleMode.ScaleWithScreenSize;
            scaler.referenceResolution = new Vector2(1280f, 720f);
            scaler.screenMatchMode = CanvasScaler.ScreenMatchMode.MatchWidthOrHeight;
            scaler.matchWidthOrHeight = 0.5f;
            go.AddComponent<GraphicRaycaster>();
            return canvas;
        }

        public static RectTransform Rect(GameObject go)
        {
            RectTransform rt = go.GetComponent<RectTransform>();
            if (rt == null) rt = go.AddComponent<RectTransform>();
            return rt;
        }

        public static GameObject Panel(Transform parent, string name, Color color, bool padded, float spacing = 12f)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            Image image = go.AddComponent<Image>();
            image.color = color;
            image.raycastTarget = true;

            RectTransform rt = Rect(go);
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = Vector2.zero;
            rt.offsetMax = Vector2.zero;

            VerticalLayoutGroup layout = go.AddComponent<VerticalLayoutGroup>();
            layout.spacing = spacing;
            layout.childForceExpandWidth = true;
            layout.childForceExpandHeight = false;
            layout.childControlWidth = true;
            layout.childControlHeight = true;
            layout.padding = padded ? new RectOffset(48, 48, 40, 40) : new RectOffset(0, 0, 0, 0);
            return go;
        }

        public static GameObject Column(Transform parent, string name, float spacing = 10f)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            VerticalLayoutGroup layout = go.AddComponent<VerticalLayoutGroup>();
            layout.spacing = spacing;
            layout.childForceExpandWidth = true;
            layout.childForceExpandHeight = false;
            layout.childControlWidth = true;
            layout.childControlHeight = true;
            LayoutElement element = go.AddComponent<LayoutElement>();
            element.flexibleHeight = 0f;
            return go;
        }

        public static GameObject Row(Transform parent, string name, float spacing = 10f)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            HorizontalLayoutGroup layout = go.AddComponent<HorizontalLayoutGroup>();
            layout.spacing = spacing;
            layout.childForceExpandWidth = true;
            layout.childForceExpandHeight = false;
            layout.childControlWidth = true;
            layout.childControlHeight = true;
            LayoutElement element = go.AddComponent<LayoutElement>();
            element.minHeight = 48f;
            return go;
        }

        public static Text Label(Transform parent, string text, int size, TextAnchor anchor, Color? color = null, int height = 32)
        {
            GameObject go = new GameObject("Label");
            go.transform.SetParent(parent, false);
            Text label = go.AddComponent<Text>();
            label.text = text;
            label.font = Localization.ActiveFont;
            label.fontSize = size;
            label.color = color ?? Ink;
            label.alignment = anchor;
            label.horizontalOverflow = HorizontalWrapMode.Wrap;
            label.verticalOverflow = VerticalWrapMode.Overflow;
            label.supportRichText = true;
            label.raycastTarget = false;
            LayoutElement element = go.AddComponent<LayoutElement>();
            element.minHeight = height;
            element.preferredHeight = height;
            return label;
        }

        public static Text Heading(Transform parent, string text, int size = 40)
        {
            return Label(parent, text, size, TextAnchor.UpperLeft, Ink, size + 14);
        }

        public static Button TextButton(Transform parent, string text, Action onClick, int height = 58)
        {
            GameObject go = new GameObject("Button_" + text);
            go.transform.SetParent(parent, false);

            Image image = go.AddComponent<Image>();
            image.color = PanelLight;
            Button button = go.AddComponent<Button>();
            button.targetGraphic = image;

            ColorBlock colors = button.colors;
            colors.normalColor = Color.white;
            colors.highlightedColor = new Color(1.3f, 1.3f, 1.3f, 1f);
            colors.pressedColor = new Color(0.7f, 0.7f, 0.7f, 1f);
            colors.selectedColor = Color.white;
            button.colors = colors;

            LayoutElement element = go.AddComponent<LayoutElement>();
            element.minHeight = height;
            element.preferredHeight = height;

            Text label = Label(go.transform, text, 24, TextAnchor.MiddleCenter, Ink, height);
            RectTransform labelRect = Rect(label.gameObject);
            labelRect.anchorMin = Vector2.zero;
            labelRect.anchorMax = Vector2.one;
            labelRect.offsetMin = new Vector2(10f, 0f);
            labelRect.offsetMax = new Vector2(-10f, 0f);
            LayoutElement labelElement = label.GetComponent<LayoutElement>();
            if (labelElement != null) UnityEngine.Object.Destroy(labelElement);

            if (onClick != null) button.onClick.AddListener(() => onClick());
            return button;
        }

        public static Button SmallButton(Transform parent, string text, Action onClick, int width = 150)
        {
            Button button = TextButton(parent, text, onClick, 46);
            LayoutElement element = button.GetComponent<LayoutElement>();
            element.minWidth = width;
            element.preferredWidth = width;
            element.flexibleWidth = 0f;
            Text label = button.GetComponentInChildren<Text>();
            if (label != null) label.fontSize = 20;
            return button;
        }

        public static Image Divider(Transform parent)
        {
            GameObject go = new GameObject("Divider");
            go.transform.SetParent(parent, false);
            Image image = go.AddComponent<Image>();
            image.color = Line;
            image.raycastTarget = false;
            LayoutElement element = go.AddComponent<LayoutElement>();
            element.minHeight = 1f;
            element.preferredHeight = 1f;
            return image;
        }

        public static Image Fill(Transform parent, string name, Color color)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            Image image = go.AddComponent<Image>();
            image.color = color;
            RectTransform rt = Rect(go);
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = Vector2.zero;
            rt.offsetMax = Vector2.zero;
            return image;
        }

        public static Image Fixed(Transform parent, string name, Color color, Vector2 anchorMin, Vector2 anchorMax,
            Vector2 offsetMin, Vector2 offsetMax)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            Image image = go.AddComponent<Image>();
            image.color = color;
            RectTransform rt = Rect(go);
            rt.anchorMin = anchorMin;
            rt.anchorMax = anchorMax;
            rt.offsetMin = offsetMin;
            rt.offsetMax = offsetMax;
            return image;
        }

        public static Text FreeText(Transform parent, string text, int size, TextAnchor anchor, Vector2 anchorMin,
            Vector2 anchorMax, Vector2 offsetMin, Vector2 offsetMax, Color? color = null)
        {
            GameObject go = new GameObject("Text");
            go.transform.SetParent(parent, false);
            Text label = go.AddComponent<Text>();
            label.text = text;
            label.font = Localization.ActiveFont;
            label.fontSize = size;
            label.color = color ?? Ink;
            label.alignment = anchor;
            label.raycastTarget = false;
            label.horizontalOverflow = HorizontalWrapMode.Wrap;
            label.verticalOverflow = VerticalWrapMode.Overflow;
            RectTransform rt = Rect(go);
            rt.anchorMin = anchorMin;
            rt.anchorMax = anchorMax;
            rt.offsetMin = offsetMin;
            rt.offsetMax = offsetMax;
            return label;
        }

        public static Image Bar(Transform parent, string name, Color background, Color fill, out Image fillImage)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            Image backgroundImage = go.AddComponent<Image>();
            backgroundImage.color = background;
            LayoutElement element = go.AddComponent<LayoutElement>();
            element.minHeight = 14f;
            element.preferredHeight = 14f;

            GameObject fillGo = new GameObject("Fill");
            fillGo.transform.SetParent(go.transform, false);
            fillImage = fillGo.AddComponent<Image>();
            fillImage.color = fill;
            RectTransform rt = Rect(fillGo);
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = Vector2.zero;
            rt.offsetMax = Vector2.zero;
            fillImage.type = Image.Type.Filled;
            fillImage.fillMethod = Image.FillMethod.Horizontal;
            fillImage.fillAmount = 1f;
            return backgroundImage;
        }

        public static ScrollRect Scroll(Transform parent, string name, out RectTransform content, float height = 320f)
        {
            GameObject go = new GameObject(name);
            go.transform.SetParent(parent, false);
            ScrollRect scroll = go.AddComponent<ScrollRect>();
            Image background = go.AddComponent<Image>();
            background.color = new Color(0f, 0f, 0f, 0.35f);
            LayoutElement element = go.AddComponent<LayoutElement>();
            element.minHeight = height;
            element.preferredHeight = height;

            GameObject viewportGo = new GameObject("Viewport");
            viewportGo.transform.SetParent(go.transform, false);
            Image viewportImage = viewportGo.AddComponent<Image>();
            viewportImage.color = new Color(1f, 1f, 1f, 0.02f);
            Mask mask = viewportGo.AddComponent<Mask>();
            mask.showMaskGraphic = false;
            RectTransform viewportRect = Rect(viewportGo);
            viewportRect.anchorMin = Vector2.zero;
            viewportRect.anchorMax = Vector2.one;
            viewportRect.offsetMin = new Vector2(8f, 8f);
            viewportRect.offsetMax = new Vector2(-8f, -8f);

            GameObject contentGo = new GameObject("Content");
            contentGo.transform.SetParent(viewportGo.transform, false);
            content = Rect(contentGo);
            content.anchorMin = new Vector2(0f, 1f);
            content.anchorMax = new Vector2(1f, 1f);
            content.pivot = new Vector2(0.5f, 1f);
            content.offsetMin = Vector2.zero;
            content.offsetMax = Vector2.zero;

            VerticalLayoutGroup layout = contentGo.AddComponent<VerticalLayoutGroup>();
            layout.spacing = 8f;
            layout.childForceExpandWidth = true;
            layout.childForceExpandHeight = false;
            layout.childControlHeight = true;
            layout.childControlWidth = true;
            ContentSizeFitter fitter = contentGo.AddComponent<ContentSizeFitter>();
            fitter.verticalFit = ContentSizeFitter.FitMode.PreferredSize;
            fitter.horizontalFit = ContentSizeFitter.FitMode.Unconstrained;

            scroll.viewport = viewportRect;
            scroll.content = content;
            scroll.horizontal = false;
            scroll.vertical = true;
            scroll.movementType = ScrollRect.MovementType.Clamped;
            scroll.scrollSensitivity = 28f;
            return scroll;
        }

        public static void Clear(Transform parent)
        {
            for (int i = parent.childCount - 1; i >= 0; i--)
            {
                UnityEngine.Object.Destroy(parent.GetChild(i).gameObject);
            }
        }

        public static void SetActive(GameObject go, bool active)
        {
            if (go != null) go.SetActive(active);
        }
    }
}
