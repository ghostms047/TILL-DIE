using System.Collections.Generic;
using System.Text;
using TillDie.Core;
using UnityEngine;

namespace TillDie.UI
{
    /// <summary>
    /// Two languages, one lookup keyed by the English string. Persian needs an OS font with Arabic
    /// glyphs and a manual right-to-left reorder, both handled here so every label gets it for free.
    /// </summary>
    public static class Localization
    {
        public static Font DefaultFont { get; private set; }
        public static Font PersianFont { get; private set; }
        public static bool Rtl { get { return GameSettings.Language == Language.Persian; } }

        private static readonly Dictionary<string, string> Fa = new Dictionary<string, string>
        {
            { "TILL DIE", "تیل دای" },
            { "Play", "بازی" },
            { "Multiplayer", "بازی چندنفره" },
            { "Equipment", "تجهیزات" },
            { "Journal", "دفترچه" },
            { "Progress", "پیشرفت" },
            { "Settings", "تنظیمات" },
            { "Credits", "سازندگان" },
            { "Quit", "خروج" },
            { "Back", "بازگشت" },
            { "Resume", "ادامه" },
            { "Abandon contract", "رها کردن ماموریت" },
            { "Host", "میزبانی" },
            { "Join", "پیوستن" },
            { "Scan for hosts", "جستجوی میزبان" },
            { "Start investigation", "شروع بررسی" },
            { "Single player", "بازی تک‌نفره" },
            { "Investigation", "بررسی" },
            { "Location", "مکان" },
            { "Difficulty", "سختی" },
            { "Easy", "آسان" },
            { "Normal", "معمولی" },
            { "Hard", "سخت" },
            { "Nightmare", "کابوس" },
            { "Objectives", "اهداف" },
            { "Sanity", "سلامت روان" },
            { "Team", "تیم" },
            { "Evidence", "شواهد" },
            { "Unknown", "نامشخص" },
            { "Confirmed", "تایید شده" },
            { "Possible", "احتمالی" },
            { "Impossible", "غیرممکن" },
            { "Identify entity", "شناسایی موجودیت" },
            { "Remaining entities", "موجودیت‌های باقی‌مانده" },
            { "Observations", "مشاهدات" },
            { "Submit", "ثبت" },
            { "Money", "پول" },
            { "Level", "سطح" },
            { "XP", "تجربه" },
            { "Unlock", "باز کردن" },
            { "Owned", "خریداری شده" },
            { "Buy", "خرید" },
            { "Loadout", "تجهیزات همراه" },
            { "Equip", "انتخاب" },
            { "Graphics", "گرافیک" },
            { "Low", "کم" },
            { "Medium", "متوسط" },
            { "High", "زیاد" },
            { "Language", "زبان" },
            { "English", "انگلیسی" },
            { "Persian", "فارسی" },
            { "Sensitivity", "حساسیت" },
            { "Invert look", "برگشت دید" },
            { "Master volume", "صدای کل" },
            { "Show FPS", "نمایش فریم" },
            { "Subtitles", "زیرنویس" },
            { "Extracted", "خروج موفق" },
            { "Contract failed", "شکست ماموریت" },
            { "Reward", "پاداش" },
            { "Total", "مجموع" },
            { "Continue", "ادامه" },
            { "Created by", "ساخته‌ی" },
            { "Telegram", "تلگرام" },
            { "Connecting", "در حال اتصال" },
            { "Hosting on port", "میزبانی روی پورت" },
            { "No hosts found", "میزبانی یافت نشد" },
            { "Press use to photograph", "برای عکس دکمه استفاده را بزنید" },
            { "Leave hiding place", "خروج از مخفیگاه" },
            { "Open door", "باز کردن در" },
            { "Close door", "بستن در" },
            { "Sealed", "قفل شده" },
            { "Hide", "پنهان شدن" },
            { "Revive", "احیای هم‌تیمی" },
            { "Straighten", "مرتب کردن" },
            { "Inspect", "بررسی" },
            { "Restore power", "روشن کردن برق" },
            { "Pick up", "برداشتن" },
            { "The entity is hunting", "موجودیت در حال شکار است" },
            { "Welcome", "خوش آمدید" }
        };

        public static void Initialize()
        {
            DefaultFont = LoadBuiltin();
            PersianFont = LoadPersian();
        }

        private static Font LoadBuiltin()
        {
            Font font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
            if (font == null) font = Resources.GetBuiltinResource<Font>("Arial.ttf");
            return font;
        }

        private static Font LoadPersian()
        {
            string[] candidates = { "Noto Naskh Arabic", "Noto Sans Arabic", "Vazirmatn", "Tahoma", "Arial Unicode MS", "DejaVu Sans" };
            for (int i = 0; i < candidates.Length; i++)
            {
                Font font = Font.CreateDynamicFontFromOSFont(candidates[i], 28);
                if (font != null) return font;
            }
            Font fallback = Font.CreateDynamicFontFromOSFont(candidates, 28);
            return fallback != null ? fallback : DefaultFont;
        }

        public static Font ActiveFont
        {
            get
            {
                if (Rtl && PersianFont != null) return PersianFont;
                return DefaultFont;
            }
        }

        public static string T(string english)
        {
            if (!Rtl) return english;
            string translated;
            if (Fa.TryGetValue(english, out translated)) return Fix(translated);
            return Fix(english);
        }

        /// <summary>
        /// Unity's legacy text renderer has no bidi pass, so a Persian run has to be reordered by hand:
        /// each line reversed, longer Latin/number runs kept in place.
        /// </summary>
        public static string Fix(string text)
        {
            if (string.IsNullOrEmpty(text) || !Rtl) return text;

            StringBuilder result = new StringBuilder(text.Length + 8);
            string[] lines = text.Split('\n');
            for (int l = 0; l < lines.Length; l++)
            {
                if (l > 0) result.Append('\n');
                string line = lines[l];
                StringBuilder lineBuffer = new StringBuilder(line.Length);
                for (int i = line.Length - 1; i >= 0; i--)
                {
                    char c = line[i];
                    lineBuffer.Append(c);
                }
                result.Append(lineBuffer);
            }
            return result.ToString();
        }

        public static string LanguageName(Language language)
        {
            return language == Language.Persian ? "فارسی" : "English";
        }
    }
}
