using System;
using System.Collections.Generic;
using TillDie.Core;
using TillDie.Data;
using TillDie.Net;
using TillDie.Player;
using TillDie.Progression;
using TillDie.Systems;
using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.UI;

namespace TillDie.UI
{
    /// <summary>
    /// The whole interface, built at runtime: main menu, multiplayer, HUD, journal, equipment,
    /// progress, settings, credits, pause and results. One class owns the screens so navigation stays
    /// predictable, and every value shown is read from the live session.
    /// </summary>
    public sealed partial class GameUI : MonoBehaviour
    {
        private Canvas _canvas;
        private GameObject _menu, _lobby, _hud, _journal, _shop, _progress, _settings, _credits, _pause, _results;
        private Text _objectiveText, _teamText, _sanityText, _promptText, _toastText, _slotText, _statusText, _lobbyStatus;
        private Image _sanityFill;
        private TouchControls _touch;
        private float _toastUntil;
        private bool _paused;

        private InputField _ipField;
        private Text _hostListText;

        private const string PlayerName = "Investigator";

        public void Initialize()
        {
            Localization.Initialize();
            _canvas = UIB.CreateCanvas("UI", 10);
            _canvas.transform.SetParent(transform, false);

            if (FindObjectOfType<EventSystem>() == null)
            {
                GameObject es = new GameObject("EventSystem");
                es.transform.SetParent(transform, false);
                es.AddComponent<EventSystem>();
                es.AddComponent<StandaloneInputModule>();
            }

            BuildMenu();
            BuildLobby();
            BuildHud();
            BuildJournal();
            BuildShop();
            BuildProgress();
            BuildSettings();
            BuildCredits();
            BuildPause();
            BuildResults();

            _touch = gameObject.AddComponent<TouchControls>();
            _touch.Build(_canvas.transform);

            if (Game.Net != null)
            {
                Game.Net.Joined += OnNetJoined;
                Game.Net.JoinFailed += OnNetFailed;
            }

            ShowMenu();
        }

        // ------------------------------------------------------------------ panels

        private GameObject NewPanel(string name, bool padded = true, float spacing = 12f)
        {
            GameObject panel = UIB.Panel(_canvas.transform, name, UIB.PanelDark, padded, spacing);
            return panel;
        }

        private void HideAll()
        {
            UIB.SetActive(_menu, false);
            UIB.SetActive(_lobby, false);
            UIB.SetActive(_hud, false);
            UIB.SetActive(_journal, false);
            UIB.SetActive(_shop, false);
            UIB.SetActive(_progress, false);
            UIB.SetActive(_settings, false);
            UIB.SetActive(_credits, false);
            UIB.SetActive(_pause, false);
            UIB.SetActive(_results, false);
            if (_touch != null) _touch.SetVisible(false);
            TouchInput.Enabled = false;
            Cursor.visible = true;
        }

        private void BuildMenu()
        {
            _menu = NewPanel("Menu", true, 14f);
            UIB.Heading(_menu.transform, "TILL DIE", 64);
            UIB.Label(_menu.transform, Localization.T("A paranormal investigation for one to four investigators."), 20, TextAnchor.UpperLeft, UIB.Dim, 30);
            UIB.Divider(_menu.transform);

            UIB.TextButton(_menu.transform, Localization.T("Play"), StartSinglePlayer);
            UIB.TextButton(_menu.transform, Localization.T("Multiplayer"), ShowLobby);
            UIB.TextButton(_menu.transform, Localization.T("Equipment"), ShowEquipment);
            UIB.TextButton(_menu.transform, Localization.T("Journal"), ShowJournalStandalone);
            UIB.TextButton(_menu.transform, Localization.T("Progress"), ShowProgress);
            UIB.TextButton(_menu.transform, Localization.T("Settings"), ShowSettings);
            UIB.TextButton(_menu.transform, Localization.T("Credits"), ShowCredits);
            UIB.TextButton(_menu.transform, Localization.T("Quit"), QuitGame);

            _statusText = UIB.Label(_menu.transform, "", 18, TextAnchor.LowerLeft, UIB.Dim, 26);
        }

        private void BuildLobby()
        {
            _lobby = NewPanel("Lobby", true, 12f);
            UIB.Heading(_lobby.transform, Localization.T("Multiplayer"), 44);
            UIB.Label(_lobby.transform, Localization.T("Local network only. One host, up to four investigators."), 18, TextAnchor.UpperLeft, UIB.Dim, 28);

            GameObject row = UIB.Row(_lobby.transform, "HostRow");
            UIB.SmallButton(row.transform, Localization.T("Host"), StartHosting, 220);
            UIB.SmallButton(row.transform, Localization.T("Scan for hosts"), ScanForHosts, 220);

            _hostListText = UIB.Label(_lobby.transform, "", 18, TextAnchor.UpperLeft, UIB.Ink, 120);

            GameObject joinRow = UIB.Row(_lobby.transform, "JoinRow");
            _ipField = BuildInput(joinRow.transform, "192.168.1.20");
            UIB.SmallButton(joinRow.transform, Localization.T("Join"), JoinByAddress, 160);

            _lobbyStatus = UIB.Label(_lobby.transform, "", 18, TextAnchor.UpperLeft, UIB.Dim, 44);
            UIB.Divider(_lobby.transform);
            UIB.TextButton(_lobby.transform, Localization.T("Back"), ShowMenu);
        }

        private InputField BuildInput(Transform parent, string placeholder)
        {
            GameObject go = new GameObject("Input");
            go.transform.SetParent(parent, false);
            Image image = go.AddComponent<Image>();
            image.color = new Color(0.08f, 0.08f, 0.09f, 1f);

            InputField field = go.AddComponent<InputField>();
            Text text = UIB.FreeText(go.transform, "", 22, TextAnchor.MiddleLeft,
                Vector2.zero, Vector2.one, new Vector2(12f, 4f), new Vector2(-12f, -4f));
            Text hint = UIB.FreeText(go.transform, placeholder, 22, TextAnchor.MiddleLeft,
                Vector2.zero, Vector2.one, new Vector2(12f, 4f), new Vector2(-12f, -4f), UIB.Dim);

            field.textComponent = text;
            field.placeholder = hint;
            field.targetGraphic = image;
            field.lineType = InputField.LineType.SingleLine;

            LayoutElement element = go.AddComponent<LayoutElement>();
            element.minWidth = 300f;
            element.preferredHeight = 56f;
            element.minHeight = 56f;
            return field;
        }

        private void BuildHud()
        {
            _hud = new GameObject("HUD");
            _hud.transform.SetParent(_canvas.transform, false);
            RectTransform rect = UIB.Rect(_hud);
            rect.anchorMin = Vector2.zero;
            rect.anchorMax = Vector2.one;
            rect.offsetMin = Vector2.zero;
            rect.offsetMax = Vector2.zero;

            _objectiveText = UIB.FreeText(_hud.transform, "", 19, TextAnchor.UpperLeft,
                new Vector2(0f, 1f), new Vector2(0f, 1f), new Vector2(24f, -300f), new Vector2(430f, -24f));

            _sanityText = UIB.FreeText(_hud.transform, "", 22, TextAnchor.UpperRight,
                new Vector2(1f, 1f), new Vector2(1f, 1f), new Vector2(-300f, -60f), new Vector2(-24f, -24f));

            Image barBg = UIB.Fixed(_hud.transform, "SanityBar", new Color(1f, 1f, 1f, 0.10f),
                new Vector2(1f, 1f), new Vector2(1f, 1f), new Vector2(-240f, -74f), new Vector2(-24f, -60f));
            GameObject fillGo = new GameObject("Fill");
            fillGo.transform.SetParent(barBg.transform, false);
            _sanityFill = fillGo.AddComponent<Image>();
            _sanityFill.color = new Color(0.55f, 0.75f, 0.75f);
            _sanityFill.type = Image.Type.Filled;
            _sanityFill.fillMethod = Image.FillMethod.Horizontal;
            RectTransform fillRect = UIB.Rect(fillGo);
            fillRect.anchorMin = Vector2.zero;
            fillRect.anchorMax = Vector2.one;
            fillRect.offsetMin = Vector2.zero;
            fillRect.offsetMax = Vector2.zero;

            _teamText = UIB.FreeText(_hud.transform, "", 17, TextAnchor.UpperLeft,
                new Vector2(0f, 1f), new Vector2(0f, 1f), new Vector2(24f, -430f), new Vector2(360f, -310f), UIB.Dim);

            _promptText = UIB.FreeText(_hud.transform, "", 22, TextAnchor.LowerCenter,
                new Vector2(0.5f, 0f), new Vector2(0.5f, 0f), new Vector2(-260f, 150f), new Vector2(260f, 196f));

            _toastText = UIB.FreeText(_hud.transform, "", 22, TextAnchor.UpperCenter,
                new Vector2(0.5f, 1f), new Vector2(0.5f, 1f), new Vector2(-420f, -110f), new Vector2(420f, -60f), UIB.Accent);

            _slotText = UIB.FreeText(_hud.transform, "", 16, TextAnchor.LowerCenter,
                new Vector2(0.5f, 0f), new Vector2(0.5f, 0f), new Vector2(-300f, 20f), new Vector2(300f, 60f), UIB.Dim);

            Button journalButton = UIB.TextButton(_hud.transform, Localization.T("Journal"), ToggleJournal, 52);
            RectTransform jb = UIB.Rect(journalButton.gameObject);
            jb.anchorMin = new Vector2(1f, 1f);
            jb.anchorMax = new Vector2(1f, 1f);
            jb.pivot = new Vector2(1f, 1f);
            jb.sizeDelta = new Vector2(170f, 56f);
            jb.anchoredPosition = new Vector2(-24f, -104f);

            Button pauseButton = UIB.TextButton(_hud.transform, "II", TogglePause, 56);
            RectTransform pb = UIB.Rect(pauseButton.gameObject);
            pb.anchorMin = new Vector2(1f, 1f);
            pb.anchorMax = new Vector2(1f, 1f);
            pb.pivot = new Vector2(1f, 1f);
            pb.sizeDelta = new Vector2(56f, 56f);
            pb.anchoredPosition = new Vector2(-24f, -168f);
        }

        private void BuildResults()
        {
            _results = NewPanel("Results", true, 10f);
            UIB.Heading(_results.transform, Localization.T("Investigation"), 46);
            _resultsText = UIB.Label(_results.transform, "", 20, TextAnchor.UpperLeft, UIB.Ink, 300);
            GameObject row = UIB.Row(_results.transform, "Buttons");
            UIB.SmallButton(row.transform, Localization.T("Continue"), ReturnToMenu, 220);
            UIB.SmallButton(row.transform, Localization.T("Credits"), ShowCredits, 200);
        }

        private Text _resultsText;

        private void BuildPause()
        {
            _pause = NewPanel("Pause", true, 12f);
            UIB.Heading(_pause.transform, Localization.T("Settings"), 40);
            UIB.TextButton(_pause.transform, Localization.T("Resume"), TogglePause);
            UIB.TextButton(_pause.transform, Localization.T("Journal"), ToggleJournal);
            UIB.TextButton(_pause.transform, Localization.T("Settings"), ShowSettingsFromPause);
            UIB.TextButton(_pause.transform, Localization.T("Abandon contract"), AbandonContract);
        }

        private void BuildCredits()
        {
            _credits = NewPanel("Credits", true, 10f);
            UIB.Heading(_credits.transform, "TILL DIE", 52);
            UIB.Label(_credits.transform, Localization.T("Created by") + " GHOST", 26, TextAnchor.UpperLeft, UIB.Ink, 40);
            UIB.Label(_credits.transform, Localization.T("Telegram") + ": @Mah_S_5", 26, TextAnchor.UpperLeft, UIB.Ink, 40);
            UIB.Divider(_credits.transform);
            UIB.Label(_credits.transform,
                "Design, code, level generation, entity writing, sound synthesis and UI: original work created for this project. " +
                "No third-party art, audio, maps, text or code is included. Engine: Unity.",
                18, TextAnchor.UpperLeft, UIB.Dim, 90);
            UIB.Label(_credits.transform, "Version " + GameInfo.Version + " · " + GameInfo.BuildTag, 16, TextAnchor.UpperLeft, UIB.Dim, 28);
            UIB.TextButton(_credits.transform, Localization.T("Back"), ReturnToMenu);
        }

        // ------------------------------------------------------------------ settings

        private GameObject _settingsContent;

        private void BuildSettings()
        {
            _settings = NewPanel("Settings", true, 10f);
            UIB.Heading(_settings.transform, Localization.T("Settings"), 42);
            RectTransform content;
            UIB.Scroll(_settings.transform, "SettingsScroll", out content, 430f);
            _settingsContent = content.gameObject;
            RebuildSettings();
            UIB.TextButton(_settings.transform, Localization.T("Back"), ReturnToMenu);
        }

        private void RebuildSettings()
        {
            if (_settingsContent == null) return;
            UIB.Clear(_settingsContent.transform);

            GameObject row1 = UIB.Row(_settingsContent.transform, "Graphics");
            UIB.Label(row1.transform, Localization.T("Graphics") + ": " + GameSettings.PresetName(GameSettings.Preset), 20, TextAnchor.MiddleLeft, UIB.Ink, 46);
            UIB.SmallButton(row1.transform, "<", () => CyclePreset(-1), 56);
            UIB.SmallButton(row1.transform, ">", () => CyclePreset(1), 56);

            GameObject row2 = UIB.Row(_settingsContent.transform, "Difficulty");
            UIB.Label(row2.transform, Localization.T("Difficulty") + ": " + Localization.T(DifficultySettings.Current.Name), 20, TextAnchor.MiddleLeft, UIB.Ink, 46);
            UIB.SmallButton(row2.transform, "<", () => CycleDifficulty(-1), 56);
            UIB.SmallButton(row2.transform, ">", () => CycleDifficulty(1), 56);

            GameObject row3 = UIB.Row(_settingsContent.transform, "Language");
            UIB.Label(row3.transform, Localization.T("Language") + ": " + Localization.LanguageName(GameSettings.Language), 20, TextAnchor.MiddleLeft, UIB.Ink, 46);
            UIB.SmallButton(row3.transform, "EN", () => SetLanguage(Language.English), 72);
            UIB.SmallButton(row3.transform, "FA", () => SetLanguage(Language.Persian), 72);

            GameObject row4 = UIB.Row(_settingsContent.transform, "Sensitivity");
            UIB.Label(row4.transform, Localization.T("Sensitivity") + ": " + GameSettings.LookSensitivity.ToString("0.0"), 20, TextAnchor.MiddleLeft, UIB.Ink, 46);
            UIB.SmallButton(row4.transform, "-", () => ChangeSensitivity(-0.1f), 56);
            UIB.SmallButton(row4.transform, "+", () => ChangeSensitivity(0.1f), 56);

            GameObject row5 = UIB.Row(_settingsContent.transform, "Volume");
            UIB.Label(row5.transform, Localization.T("Master volume") + ": " + Mathf.RoundToInt(GameSettings.MasterVolume * 100) + "%", 20, TextAnchor.MiddleLeft, UIB.Ink, 46);
            UIB.SmallButton(row5.transform, "-", () => ChangeVolume(-0.1f), 56);
            UIB.SmallButton(row5.transform, "+", () => ChangeVolume(0.1f), 56);

            UIB.TextButton(_settingsContent.transform,
                Localization.T("Invert look") + ": " + (GameSettings.InvertLookY ? "ON" : "OFF"),
                () => { GameSettings.InvertLookY = !GameSettings.InvertLookY; GameSettings.Save(); RebuildSettings(); }, 52);

            UIB.TextButton(_settingsContent.transform,
                Localization.T("Show FPS") + ": " + (GameSettings.ShowFps ? "ON" : "OFF"),
                () => { GameSettings.ShowFps = !GameSettings.ShowFps; GameSettings.Save(); RebuildSettings(); }, 52);

            UIB.TextButton(_settingsContent.transform, Localization.T("Subtitles") + ": " + (GameSettings.Subtitles ? "ON" : "OFF"),
                () => { GameSettings.Subtitles = !GameSettings.Subtitles; GameSettings.Save(); RebuildSettings(); }, 52);

            UIB.TextButton(_settingsContent.transform, "Reset progress", ResetProgress, 52);
        }

        private void CyclePreset(int direction)
        {
            int next = Mathf.Clamp((int)GameSettings.Preset + direction, 0, 2);
            GameSettings.SetPreset((GraphicsPreset)next);
            RebuildSettings();
        }

        private void CycleDifficulty(int direction)
        {
            int next = Mathf.Clamp((int)GameSettings.Difficulty + direction, 0, 3);
            GameSettings.Difficulty = (DifficultyTier)next;
            GameSettings.Save();
            RebuildSettings();
        }

        private void SetLanguage(Language language)
        {
            GameSettings.Language = language;
            GameSettings.Save();
            Toast(Localization.T("Language") + ": " + Localization.LanguageName(language));
            RebuildSettings();
        }

        private void ChangeSensitivity(float delta)
        {
            GameSettings.LookSensitivity = Mathf.Clamp(GameSettings.LookSensitivity + delta, 0.3f, 2.5f);
            GameSettings.Save();
            RebuildSettings();
        }

        private void ChangeVolume(float delta)
        {
            GameSettings.MasterVolume = Mathf.Clamp01(GameSettings.MasterVolume + delta);
            GameSettings.Save();
            if (Game.Audio != null) Game.Audio.ApplyVolumes();
            RebuildSettings();
        }

        private void ResetProgress()
        {
            ProgressionSystem.ResetAll();
            Toast("Progress reset");
        }

        // ------------------------------------------------------------------ navigation

        public void ShowMenu()
        {
            HideAll();
            UIB.SetActive(_menu, true);
            if (_statusText != null)
            {
                _statusText.text = Localization.T("Level") + " " + ProgressionSystem.Data.level +
                                   "   ·   " + Localization.T("Money") + " " + ProgressionSystem.Data.money;
            }
            if (Game.Session != null && Game.Session.Active) Game.ClearSession();
            _paused = false;
            Time.timeScale = 1f;
        }

        private void ShowLobby()
        {
            HideAll();
            UIB.SetActive(_lobby, true);
            if (_lobbyStatus != null) _lobbyStatus.text = Game.Net != null ? Game.Net.Status : "offline";
        }

        private void ShowSettingsFromPause()
        {
            HideAll();
            UIB.SetActive(_settings, true);
        }

        private void ShowSettings()
        {
            HideAll();
            UIB.SetActive(_settings, true);
            RebuildSettings();
        }

        private void ShowProgress()
        {
            HideAll();
            UIB.SetActive(_progress, true);
            RebuildProgress();
        }

        private void ShowCredits()
        {
            HideAll();
            UIB.SetActive(_credits, true);
        }

        private void ShowEquipment()
        {
            HideAll();
            UIB.SetActive(_shop, true);
            RebuildShop();
        }

        private void ShowJournalStandalone()
        {
            HideAll();
            UIB.SetActive(_journal, true);
            RebuildJournal();
        }

        private void ReturnToMenu()
        {
            if (Game.Session != null) Game.ClearSession();
            ShowMenu();
        }

        private void QuitGame()
        {
            Application.Quit();
        }

        public void TogglePause()
        {
            if (Game.Session == null || !Game.Session.Active) return;
            _paused = !_paused;
            Time.timeScale = _paused ? 0f : 1f;
            if (_paused)
            {
                UIB.SetActive(_pause, true);
                Cursor.visible = true;
                if (_touch != null) _touch.SetVisible(false);
            }
            else
            {
                UIB.SetActive(_pause, false);
                if (_touch != null) _touch.SetVisible(Application.isMobilePlatform);
                Cursor.visible = !Application.isMobilePlatform;
            }
        }

        private void AbandonContract()
        {
            if (Game.Session == null) return;
            Time.timeScale = 1f;
            Game.Session.ForceFinish(false);
        }

        private void ToggleJournal()
        {
            if (_journal.activeSelf)
            {
                UIB.SetActive(_journal, false);
                if (Game.Session != null && Game.Session.Active)
                {
                    UIB.SetActive(_hud, true);
                    if (_touch != null) _touch.SetVisible(Application.isMobilePlatform);
                    Cursor.visible = !Application.isMobilePlatform;
                }
                else
                {
                    ShowMenu();
                }
                return;
            }
            UIB.SetActive(_journal, true);
            if (_touch != null) _touch.SetVisible(false);
            Cursor.visible = true;
            RebuildJournal();
        }

        // ------------------------------------------------------------------ single player & networking

        private void StartSinglePlayer()
        {
            int difficulty = (int)GameSettings.Difficulty;
            int seed = Environment.TickCount;
            System.Random rng = new System.Random(seed);
            MapDefinition map = MapDatabase.Roll(rng, ProgressionSystem.HighestUnlockedMapIndex());
            EntityDefinition entity = EntityDatabase.RollForDifficulty(rng, difficulty + 1);

            if (Game.Net != null) Game.Net.Leave();
            GameSession.Create(map.Id, entity.Id, difficulty, seed, true, PlayerName, 0);
        }

        private void StartHosting()
        {
            int difficulty = (int)GameSettings.Difficulty;
            int seed = Environment.TickCount;
            System.Random rng = new System.Random(seed);
            MapDefinition map = MapDatabase.Roll(rng, ProgressionSystem.HighestUnlockedMapIndex());
            EntityDefinition entity = EntityDatabase.RollForDifficulty(rng, difficulty + 1);

            Game.Net.HostGame(PlayerName, map.Id, entity.Id, difficulty, seed);
            GameSession.Create(map.Id, entity.Id, difficulty, seed, true, PlayerName, 0);
            EnterHud();
        }

        private void ScanForHosts()
        {
            if (Game.Net == null) return;
            Toast("Scanning…");
            Game.Net.ScanForHosts(1.5f);
            UpdateHostList();
        }

        private void UpdateHostList()
        {
            if (_hostListText == null || Game.Net == null) return;
            if (Game.Net.DiscoveredHosts.Count == 0)
            {
                _hostListText.text = Localization.T("No hosts found");
                return;
            }
            string text = "";
            for (int i = 0; i < Game.Net.DiscoveredHosts.Count; i++)
            {
                LanHost host = Game.Net.DiscoveredHosts[i];
                text += host.Name + "  " + host.Address + "  (" + host.Players + "/4)\n";
            }
            _hostListText.text = text;
            if (_ipField != null && Game.Net.DiscoveredHosts.Count > 0)
            {
                _ipField.text = Game.Net.DiscoveredHosts[0].Address;
            }
        }

        private void JoinByAddress()
        {
            if (Game.Net == null) return;
            string address = _ipField != null && !string.IsNullOrEmpty(_ipField.text) ? _ipField.text : "127.0.0.1";
            Game.Net.JoinGame(PlayerName, address);
            if (_lobbyStatus != null) _lobbyStatus.text = Localization.T("Connecting") + "…";
        }

        private void OnNetJoined()
        {
            if (Game.Net == null) return;
            GameSession.Create(Game.Net.MapId, Game.Net.EntityId, Game.Net.Difficulty, Game.Net.Seed,
                false, PlayerName, Game.Net.LocalPlayerId);
            EnterHud();
        }

        private void OnNetFailed(string reason)
        {
            Toast(reason);
            if (_lobbyStatus != null) _lobbyStatus.text = reason;
        }

        // ------------------------------------------------------------------ session hooks

        public void OnSessionStarted(GameSession session)
        {
            EnterHud();
        }

        private void EnterHud()
        {
            HideAll();
            UIB.SetActive(_hud, true);
            bool mobile = Application.isMobilePlatform;
            TouchInput.Enabled = true;
            if (_touch != null) _touch.SetVisible(mobile);
            Cursor.visible = !mobile;
            Time.timeScale = 1f;
            _paused = false;
        }

        public void RefreshHud(GameSession session)
        {
            if (session == null || !_hud.activeSelf) return;

            if (_objectiveText != null)
            {
                string text = "<b>" + Localization.T("Objectives") + "</b>\n";
                for (int i = 0; i < session.Objectives.Objectives.Count; i++)
                {
                    text += session.Objectives.Objectives[i].Display() + "\n";
                }
                _objectiveText.text = text;
            }

            PlayerRig local = session.LocalPlayer;
            if (local != null && local.Sanity != null)
            {
                if (_sanityText != null)
                    _sanityText.text = Localization.T("Sanity") + ": " + Mathf.RoundToInt(local.Sanity.Value) + "%";
                if (_sanityFill != null) _sanityFill.fillAmount = Mathf.Clamp01(local.Sanity.Value / 100f);
            }

            if (_teamText != null)
            {
                string text = "<b>" + Localization.T("Team") + "</b>\n";
                for (int i = 0; i < session.Players.Count; i++)
                {
                    PlayerRig p = session.Players[i];
                    if (p == null) continue;
                    text += (p.IsAlive ? "+ " : "x ") + p.DisplayName +
                            (p.IsAlive ? "  " + Mathf.RoundToInt(p.Sanity != null ? p.Sanity.Value : 0) + "%" : "  down") + "\n";
                }
                text += "\n" + Localization.T("Evidence") + ": " + session.Evidence.Count + "/3";
                if (session.Hunt != null && session.Hunt.Active) text += "\n<b>HUNT</b>";
                _teamText.text = text;
            }

            if (_promptText != null)
            {
                string prompt = local != null && local.Interaction != null ? local.Interaction.Prompt : "";
                if (string.IsNullOrEmpty(prompt) && local != null && local.Life != null && local.Life.Dead)
                    prompt = "Spectating — waiting for a teammate to revive the team";
                _promptText.text = Localization.T(prompt);
            }

            if (_slotText != null)
            {
                string text = "";
                if (local != null && local.Inventory != null)
                {
                    string[] names = new string[4];
                    for (int i = 0; i < local.Inventory.Slots.Length; i++)
                    {
                        var item = local.Inventory.Slots[i];
                        names[i] = item != null ? item.Definition.Name : "";
                        if (item != null && i == local.Inventory.ActiveSlot)
                            text += "[" + item.Definition.Name + " " + Mathf.RoundToInt(item.BatteryPercent) + "%]  ";
                    }
                    if (_touch != null) _touch.SetSlotNames(names);
                }
                _slotText.text = text;
            }

            if (_toastText != null && Time.unscaledTime > _toastUntil && !string.IsNullOrEmpty(_toastText.text))
            {
                _toastText.text = "";
            }

            if (_lobbyStatus != null && Game.Net != null) _lobbyStatus.text = Game.Net.Status;
        }

        public void OnPlayerDied(PlayerRig player)
        {
            Toast(player.DisplayName + " was reached by the entity");
        }

        public void OnPeerJoined(string name)
        {
            Toast(name + " joined");
        }

        public void Toast(string message)
        {
            if (_toastText == null) return;
            _toastText.text = Localization.T(message);
            _toastUntil = Time.unscaledTime + 4f;
        }

        public void ShowResults(GameSession session, ContractResult result, int money)
        {
            HideAll();
            UIB.SetActive(_results, true);
            Time.timeScale = 0f;

            if (_resultsText != null)
            {
                string title = result.Extracted ? Localization.T("Extracted") : Localization.T("Contract failed");
                string body = "<b>" + title + "</b>\n\n";
                body += Localization.T("Evidence") + ": " + result.EvidenceFound + "/" + result.EvidenceRequired + "\n";
                body += Localization.T("Identify entity") + ": " +
                        (result.IdentificationCorrect ? Localization.T("Confirmed") : Localization.T("Unknown")) + "\n";
                if (session != null) body += "Entity: " + session.EntityName + "\n";
                body += "\n" + Localization.T("Reward") + ": " + money + "  " + Localization.T("Money") + "\n";
                body += Localization.T("Level") + ": " + ProgressionSystem.Data.level +
                        "  (" + ProgressionSystem.Data.xp + "/" + ProgressionSystem.XpForLevel(ProgressionSystem.Data.level) + " XP)\n";
                _resultsText.text = Localization.Fix(body);
            }

            if (Game.Net != null) Game.Net.Leave();
            if (session != null) session.Stop();
            Game.Session = null;
        }

        private void Update()
        {
            if (Game.Net != null && _lobby != null && _lobby.activeSelf) UpdateHostList();

            if (Input.GetKeyDown(KeyCode.J) && Game.Session != null && Game.Session.Active) ToggleJournal();

            if (GameSettings.ShowFps && _statusText != null && _menu.activeSelf)
            {
                _statusText.text = Mathf.RoundToInt(1f / Mathf.Max(0.0001f, Time.smoothDeltaTime)) + " FPS";
            }
        }
    }
}
