using System.Collections.Generic;

namespace TillDie.Data
{
    public static partial class MapDatabase
    {
        public const int MapCount = 8;

        private static List<MapDefinition> _all;

        public static List<MapDefinition> All
        {
            get
            {
                if (_all == null)
                {
                    _all = new List<MapDefinition>(MapCount)
                    {
                        BuildRowanHouse(),
                        BuildPinewoodMotel(),
                        BuildHearthCabin(),
                        BuildAshfieldSchool(),
                        BuildMercyWard(),
                        BuildDockNine(),
                        BuildSublevelFour(),
                        BuildVeyraApartments()
                    };
                    for (int i = 0; i < _all.Count; i++) _all[i].Build();
                }
                return _all;
            }
        }

        public static MapDefinition ById(string id)
        {
            List<MapDefinition> list = All;
            for (int i = 0; i < list.Count; i++)
            {
                if (list[i].Id == id) return list[i];
            }
            return list[0];
        }

        /// <summary>
        /// Locations unlock with investigation level, so progression has something concrete to give
        /// besides money.
        /// </summary>
        public static int UnlockLevel(int index)
        {
            switch (index)
            {
                case 0: return 1;
                case 1: return 1;
                case 2: return 2;
                case 3: return 4;
                case 4: return 6;
                case 5: return 8;
                case 6: return 11;
                default: return 14;
            }
        }

        public static MapDefinition Roll(System.Random rng, int maxIndex)
        {
            List<MapDefinition> list = All;
            int limit = maxIndex < 0 || maxIndex >= list.Count ? list.Count - 1 : maxIndex;
            int pick = rng.Next(0, limit + 1);
            return list[pick];
        }
    }
}
