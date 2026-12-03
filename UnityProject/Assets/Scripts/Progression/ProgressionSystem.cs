using System.Collections.Generic;
using TillDie.Core;
using TillDie.Data;
using UnityEngine;

namespace TillDie.Progression
{
    [System.Serializable]
    public class SaveData
    {
        public int money = 250;
        public int xp;
        public int level = 1;
        public int contracts;
        public int correctIdentifications;
        public int deaths;
        public int huntsSurvived;
        public int evidenceLogged;
        public int selectedMap;
        public int difficulty;
        public string playerName = "Investigator";
        public int[] unlocked = new int[0];
        public int[] owned = new int[0];
    }

    public struct ContractResult
    {
        public bool Extracted;
        public bool IdentificationCorrect;
        public int EvidenceFound;
        public int EvidenceRequired;
        public bool OptionalComplete;
        public bool OptionalFailed;
        public int Deaths;
        public float TimeTaken;
        public DifficultyTier Difficulty;

        public ContractResult(bool extracted, bool correct, int evidence, int required, int deaths,
            float time, bool optionalComplete, bool optionalFailed, DifficultyTier difficulty)
        {
            Extracted = extracted;
            IdentificationCorrect = correct;
            EvidenceFound = evidence;
            EvidenceRequired = required;
            Deaths = deaths;
            TimeTaken = time;
            OptionalComplete = optionalComplete;
            OptionalFailed = optionalFailed;
            Difficulty = difficulty;
        }
    }

    public static class ProgressionSystem
    {
        public static SaveData Data = new SaveData();
        private static bool _loaded;
        private static readonly HashSet<int> UnlockedCache = new HashSet<int>();

        public static event System.Action OnChanged;

        public static int XpForLevel(int level)
        {
            return 400 + (level - 1) * 260;
        }

        public static float LevelProgress
        {
            get
            {
                int need = XpForLevel(Data.level);
                return need <= 0 ? 0f : Mathf.Clamp01((float)Data.xp / need);
            }
        }

        public static void Load()
        {
            if (_loaded) return;
            _loaded = true;

            string json = PlayerPrefs.GetString(GameInfo.SaveKey, "");
            if (!string.IsNullOrEmpty(json))
            {
                try
                {
                    SaveData loaded = JsonUtility.FromJson<SaveData>(json);
                    if (loaded != null) Data = loaded;
                }
                catch (System.Exception e)
                {
                    Debug.LogWarning("[TILL DIE] Save file could not be read, starting fresh: " + e.Message);
                    Data = new SaveData();
                }
            }

            if (Data.unlocked == null) Data.unlocked = new int[0];
            if (Data.owned == null) Data.owned = new int[0];

            UnlockedCache.Clear();
            for (int i = 0; i < Data.unlocked.Length; i++) UnlockedCache.Add(Data.unlocked[i]);

            // Starting kit is always available, whatever the save says.
            GrantStartingKit();
        }

        private static void GrantStartingKit()
        {
            Unlock((int)EquipmentId.Flashlight);
            Unlock((int)EquipmentId.FieldMeter);
            Unlock((int)EquipmentId.ThermalProbe);
            Unlock((int)EquipmentId.SpiritRadio);
            Unlock((int)EquipmentId.Camera);
            Unlock((int)EquipmentId.UvTorch);
        }

        public static void Save()
        {
            List<int> unlocked = new List<int>(UnlockedCache);
            unlocked.Sort();
            Data.unlocked = unlocked.ToArray();
            PlayerPrefs.SetString(GameInfo.SaveKey, JsonUtility.ToJson(Data));
            PlayerPrefs.Save();
            if (OnChanged != null) OnChanged();
        }

        public static bool IsUnlocked(EquipmentId id)
        {
            return UnlockedCache.Contains((int)id);
        }

        public static bool IsLevelUnlocked(EquipmentId id)
        {
            return Data.level >= EquipmentCatalog.Get(id).UnlockLevel;
        }

        public static void Unlock(int id) { UnlockedCache.Add(id); }

        public static bool TryPurchase(EquipmentId id)
        {
            EquipmentDefinition def = EquipmentCatalog.Get(id);
            if (IsUnlocked(id)) return false;
            if (Data.level < def.UnlockLevel)
            {
                Game.Toast("Requires investigation level " + def.UnlockLevel);
                return false;
            }
            if (Data.money < def.Price)
            {
                Game.Toast("Not enough money");
                return false;
            }
            Data.money -= def.Price;
            Unlock((int)id);
            Save();
            return true;
        }

        public static void AddMoney(int amount)
        {
            Data.money = Mathf.Max(0, Data.money + amount);
            Save();
        }

        public static void AddXp(int amount)
        {
            if (amount <= 0) return;
            Data.xp += amount;
            while (Data.xp >= XpForLevel(Data.level))
            {
                Data.xp -= XpForLevel(Data.level);
                Data.level++;
                Game.Toast("Investigation level " + Data.level);
                CheckLevelUnlocks();
            }
            Save();
        }

        private static void CheckLevelUnlocks()
        {
            List<EquipmentDefinition> all = EquipmentCatalog.All;
            for (int i = 0; i < all.Count; i++)
            {
                EquipmentDefinition def = all[i];
                if (def.Price == 0 && def.UnlockLevel <= Data.level) Unlock((int)def.Id);
            }
        }

        public static int HighestUnlockedMapIndex()
        {
            List<MapDefinition> maps = MapDatabase.All;
            int highest = 0;
            for (int i = 0; i < maps.Count; i++)
            {
                if (Data.level >= MapDatabase.UnlockLevel(i)) highest = i;
            }
            return highest;
        }

        public static bool IsMapUnlocked(int index)
        {
            return Data.level >= MapDatabase.UnlockLevel(index);
        }

        /// <summary>Applies a finished contract and returns the money awarded.</summary>
        public static int ApplyContract(ContractResult result)
        {
            float diff = DifficultySettings.For(result.Difficulty).RewardMultiplier;
            int money = 0;

            if (result.Extracted) money += Mathf.RoundToInt(GameInfo.BaseContractPay * diff);
            money += Mathf.RoundToInt(result.EvidenceFound * GameInfo.EvidencePay * diff);
            if (result.IdentificationCorrect) money += Mathf.RoundToInt(GameInfo.CorrectIdentificationPay * diff);
            if (result.OptionalComplete && !result.OptionalFailed) money += Mathf.RoundToInt(180 * diff);
            money -= result.Deaths * Mathf.RoundToInt(GameInfo.SurvivePenalty * diff);
            if (money < 0) money = 0;

            int xp = Mathf.RoundToInt((result.Extracted ? 120 : 40)
                                      + result.EvidenceFound * 35
                                      + (result.IdentificationCorrect ? 200 : 0)
                                      + (result.OptionalComplete ? 60 : 0));
            xp = Mathf.RoundToInt(xp * DifficultySettings.For(result.Difficulty).XpMultiplier);

            Data.contracts++;
            Data.evidenceLogged += result.EvidenceFound;
            Data.deaths += result.Deaths;
            if (result.IdentificationCorrect) Data.correctIdentifications++;
            if (result.Extracted) Data.huntsSurvived++;

            AddMoney(money);
            AddXp(xp);
            Save();
            return money;
        }

        public static void ResetAll()
        {
            Data = new SaveData();
            UnlockedCache.Clear();
            GrantStartingKit();
            Save();
        }
    }
}
