using System.Collections.Generic;
using TillDie.Core;
using TillDie.Data;
using TillDie.Progression;
using TillDie.Systems;
using UnityEngine;
using UnityEngine.UI;

namespace TillDie.UI
{
    public sealed partial class GameUI
    {
        private GameObject _journalContent;
        private GameObject _shopContent;
        private GameObject _progressContent;

        // ------------------------------------------------------------------ journal

        private void BuildJournal()
        {
            _journal = NewPanel("JournalPanel", true, 8f);
            UIB.Heading(_journal.transform, Localization.T("Journal"), 40);
            RectTransform content;
            UIB.Scroll(_journal.transform, "JournalScroll", out content, 430f);
            _journalContent = content.gameObject;
            UIB.TextButton(_journal.transform, Localization.T("Back"), ToggleJournal, 52);
        }

        private void RebuildJournal()
        {
            if (_journalContent == null) return;
            UIB.Clear(_journalContent.transform);

            GameSession session = Game.Session;
            JournalSystem journal = session != null ? session.Journal : new JournalSystem();

            UIB.Label(_journalContent.transform,
                session != null
                    ? Localization.T("Location") + ": " + session.Map.DisplayName + "   ·   " +
                      Localization.T("Difficulty") + ": " + Localization.T(DifficultySettings.Current.Name)
                    : Localization.T("Investigation") + ": none",
                18, TextAnchor.UpperLeft, UIB.Dim, 26);

            UIB.Divider(_journalContent.transform);

            // ---- evidence rows ------------------------------------------------------
            for (int i = 0; i < EvidenceCatalog.All.Length; i++)
            {
                EvidenceType type = EvidenceCatalog.All[i];
                EvidenceInfo info = EvidenceCatalog.Info(type);
                EvidenceMark mark = journal.MarkOf(type);

                GameObject row = UIB.Row(_journalContent.transform, "Evidence_" + type);
                string color = mark == EvidenceMark.Confirmed ? "#8fd18f"
                    : mark == EvidenceMark.Impossible ? "#d18888"
                    : mark == EvidenceMark.Possible ? "#d1c188" : "#b9bcc2";

                Text label = UIB.Label(row.transform,
                    "<color=" + color + ">" + info.Name + "</color>\n<size=14>" + info.Equipment + "</size>",
                    19, TextAnchor.MiddleLeft, UIB.Ink, 52);
                label.supportRichText = true;

                string markLabel = mark == EvidenceMark.Confirmed ? Localization.T("Confirmed")
                    : mark == EvidenceMark.Possible ? Localization.T("Possible")
                    : mark == EvidenceMark.Impossible ? Localization.T("Impossible")
                    : Localization.T("Unknown");

                UIB.SmallButton(row.transform, markLabel, () =>
                {
                    JournalSystem active = Game.Session != null ? Game.Session.Journal : null;
                    if (active == null) return;
                    active.CycleMark(type);
                    RebuildJournal();
                }, 150);
            }

            UIB.Divider(_journalContent.transform);

            // ---- remaining entities -------------------------------------------------
            List<EntityDefinition> remaining = journal.Remaining();
            UIB.Label(_journalContent.transform,
                Localization.T("Remaining entities") + ": " + remaining.Count + " / " + EntityDatabase.All.Count,
                22, TextAnchor.UpperLeft, UIB.Ink, 30);

            for (int i = 0; i < remaining.Count; i++)
            {
                EntityDefinition entity = remaining[i];
                GameObject row = UIB.Row(_journalContent.transform, "Entity_" + entity.Id);
                string stars = new string('*', entity.Threat);
                Text label = UIB.Label(row.transform,
                    "<b>" + entity.Name + "</b>  <size=14>(" + entity.Archetype + ", threat " + stars + ")</size>\n" +
                    "<size=14>" + entity.EvidenceSummary() + "</size>",
                    19, TextAnchor.MiddleLeft, UIB.Ink, 56);
                label.supportRichText = true;

                EntityDefinition captured = entity;
                UIB.SmallButton(row.transform, Localization.T("Submit"), () =>
                {
                    if (Game.Session == null) return;
                    bool correct = Game.Session.Journal.Submit(captured, true);
                    Toast(correct ? "Correct identification" : "Wrong entity — recorded");
                    RebuildJournal();
                }, 130);
            }

            UIB.Divider(_journalContent.transform);

            // ---- observations -------------------------------------------------------
            UIB.Label(_journalContent.transform, Localization.T("Observations"), 22, TextAnchor.UpperLeft, UIB.Ink, 30);
            if (journal.Observations.Count == 0)
            {
                UIB.Label(_journalContent.transform, "—", 17, TextAnchor.UpperLeft, UIB.Dim, 24);
            }
            for (int i = 0; i < journal.Observations.Count; i++)
            {
                UIB.Label(_journalContent.transform, "· " + journal.Observations[i], 17, TextAnchor.UpperLeft, UIB.Dim, 24);
            }

            if (session != null && session.TeamIdentified)
            {
                UIB.Label(_journalContent.transform,
                    session.IdentificationCorrect ? Localization.T("Confirmed") : Localization.T("Unknown"),
                    20, TextAnchor.UpperLeft, UIB.Accent, 30);
            }
        }

        // ------------------------------------------------------------------ equipment

        private void BuildShop()
        {
            _shop = NewPanel("EquipmentPanel", true, 8f);
            UIB.Heading(_shop.transform, Localization.T("Equipment"), 40);
            RectTransform content;
            UIB.Scroll(_shop.transform, "ShopScroll", out content, 440f);
            _shopContent = content.gameObject;
            UIB.TextButton(_shop.transform, Localization.T("Back"), ReturnToMenu, 52);
        }

        private void RebuildShop()
        {
            if (_shopContent == null) return;
            UIB.Clear(_shopContent.transform);

            UIB.Label(_shopContent.transform,
                Localization.T("Money") + ": " + ProgressionSystem.Data.money + "    ·    " +
                Localization.T("Level") + ": " + ProgressionSystem.Data.level + "    ·    " +
                Localization.T("Loadout") + ": " + GameSession.Loadout.Count + "/4",
                20, TextAnchor.UpperLeft, UIB.Ink, 28);

            UIB.Divider(_shopContent.transform);

            for (int i = 0; i < EquipmentCatalog.All.Count; i++)
            {
                EquipmentDefinition def = EquipmentCatalog.All[i];
                bool unlocked = ProgressionSystem.IsUnlocked(def.Id);
                bool inLoadout = GameSession.Loadout.Contains(def.Id);
                bool levelOk = ProgressionSystem.Data.level >= def.UnlockLevel;

                GameObject row = UIB.Row(_shopContent.transform, "Item_" + def.Id);
                string status = unlocked
                    ? (inLoadout ? "  [" + Localization.T("Equip") + "]" : "")
                    : (levelOk ? "  " + def.Price + " " + Localization.T("Money") : "  " + Localization.T("Level") + " " + def.UnlockLevel);

                Text label = UIB.Label(row.transform,
                    "<b>" + def.Name + "</b>" + status + "\n<size=14>" + def.Description + "</size>",
                    19, TextAnchor.MiddleLeft, unlocked ? UIB.Ink : UIB.Dim, 58);
                label.supportRichText = true;

                EquipmentDefinition captured = def;
                if (unlocked)
                {
                    UIB.SmallButton(row.transform, inLoadout ? "-" : "+", () =>
                    {
                        if (GameSession.Loadout.Contains(captured.Id)) GameSession.Loadout.Remove(captured.Id);
                        else if (GameSession.Loadout.Count < 4) GameSession.Loadout.Add(captured.Id);
                        else Toast("Loadout is full (4 items)");
                        RebuildShop();
                    }, 70);
                }
                else
                {
                    UIB.SmallButton(row.transform, Localization.T("Buy"), () =>
                    {
                        if (ProgressionSystem.TryPurchase(captured.Id)) RebuildShop();
                    }, 90);
                }
            }

            UIB.Divider(_shopContent.transform);
            UIB.Label(_shopContent.transform, Localization.T("Loadout"), 22, TextAnchor.UpperLeft, UIB.Ink, 28);
            for (int i = 0; i < 4; i++)
            {
                string name = i < GameSession.Loadout.Count ? EquipmentCatalog.Name(GameSession.Loadout[i]) : "—";
                UIB.Label(_shopContent.transform, (i + 1) + ". " + name, 18, TextAnchor.UpperLeft, UIB.Dim, 24);
            }
        }

        // ------------------------------------------------------------------ progress

        private void BuildProgress()
        {
            _progress = NewPanel("ProgressPanel", true, 8f);
            UIB.Heading(_progress.transform, Localization.T("Progress"), 40);
            RectTransform content;
            UIB.Scroll(_progress.transform, "ProgressScroll", out content, 440f);
            _progressContent = content.gameObject;
            UIB.TextButton(_progress.transform, Localization.T("Back"), ReturnToMenu, 52);
        }

        private void RebuildProgress()
        {
            if (_progressContent == null) return;
            UIB.Clear(_progressContent.transform);

            SaveData data = ProgressionSystem.Data;
            UIB.Label(_progressContent.transform,
                Localization.T("Level") + " " + data.level + "   ·   " + data.xp + " / " +
                ProgressionSystem.XpForLevel(data.level) + " " + Localization.T("XP"), 22, TextAnchor.UpperLeft, UIB.Ink, 30);
            Image fill;
            UIB.Bar(_progressContent.transform, "LevelBar", new Color(1f, 1f, 1f, 0.10f), UIB.Accent, out fill);
            fill.fillAmount = ProgressionSystem.LevelProgress;

            UIB.Label(_progressContent.transform, Localization.T("Money") + ": " + data.money, 20, TextAnchor.UpperLeft, UIB.Ink, 28);
            UIB.Divider(_progressContent.transform);

            UIB.Label(_progressContent.transform,
                "Contracts: " + data.contracts + "\n" +
                "Correct identifications: " + data.correctIdentifications + "\n" +
                "Evidence logged: " + data.evidenceLogged + "\n" +
                "Deaths: " + data.deaths + "\n" +
                "Hunts survived: " + data.huntsSurvived,
                19, TextAnchor.UpperLeft, UIB.Dim, 140);

            UIB.Divider(_progressContent.transform);
            UIB.Label(_progressContent.transform, Localization.T("Location"), 22, TextAnchor.UpperLeft, UIB.Ink, 28);

            List<MapDefinition> maps = MapDatabase.All;
            for (int i = 0; i < maps.Count; i++)
            {
                bool unlocked = ProgressionSystem.IsMapUnlocked(i);
                string line = unlocked
                    ? "<b>" + maps[i].DisplayName + "</b> — " + maps[i].Description
                    : "<b>" + maps[i].DisplayName + "</b> — " + Localization.T("Level") + " " + MapDatabase.UnlockLevel(i);
                UIB.Label(_progressContent.transform, line, 17, TextAnchor.UpperLeft,
                    unlocked ? UIB.Ink : UIB.Dim, 46);
            }
        }
    }
}
