namespace TillDie.Core
{
    public static class GameInfo
    {
        public const string Title = "TILL DIE";
        public const string Version = "1.0.0";
        public const string Creator = "GHOST";
        public const string Telegram = "@Mah_S_5";
        public const string BuildTag = "unity-android-arm64";

        public const int MaxPlayers = 4;
        public const int GamePort = 7777;
        public const int DiscoveryPort = 27101;
        public const int ProtocolVersion = 4;

        public const int EquipSlots = 4;
        public const int MaxEvidencePerEntity = 3;

        public const string PrefPrefix = "tilldie.";
        public const string SaveKey = "tilldie.save.v1";

        // Difficulty and economy tuning live in one place so the whole session stays consistent.
        public const int CarryCapacity = 2;              // extra items held in the pack
        public const float BaseContractPay = 240f;
        public const float EvidencePay = 90f;
        public const float CorrectIdentificationPay = 700f;
        public const float SurvivePenalty = 120f;        // per dead teammate
        public const float ExtractionTimeSeconds = 8f;

        public static string CreditsBlock()
        {
            return Title + "\nCreated by " + Creator + "\nTelegram: " + Telegram;
        }
    }
}
