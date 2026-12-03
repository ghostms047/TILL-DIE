using UnityEngine;

namespace TillDie.Data
{
    public static partial class MapDatabase
    {
        // ---------------------------------------------------------------------------------
        // 5. MERCY WARD — decommissioned hospital wing
        // ---------------------------------------------------------------------------------
        private static MapDefinition BuildMercyWard()
        {
            MapDefinition m = new MapDefinition("mercyward", "Mercy Ward",
                "One ward still has bedpans out. The theatre lights were never unplugged and the morgue " +
                "refrigeration unit hums at a frequency that makes your teeth ache.",
                "ambient_hospital", 36, 26);

            m.Add("Reception", 3, 4, 8, 6);
            m.Add("Ward A", 12, 4, 9, 6);
            m.Add("Ward B", 22, 4, 5, 6);
            m.Add("Theatre", 28, 4, 6, 6);
            m.AddCorridor("Ward Corridor", 3, 11, 31, 3);
            m.Add("Supply Room", 3, 15, 6, 7);
            m.Add("Ward C", 10, 15, 7, 7);
            m.Add("Morgue", 18, 15, 6, 7);
            m.Add("Chapel", 25, 15, 9, 7);
            m.Wet("Morgue").Wet("Theatre");
            return m.At(new Vector2Int(4, 12), new Vector2Int(29, 5));
        }

        // ---------------------------------------------------------------------------------
        // 6. DOCK 9 WAREHOUSE — port warehouse
        // ---------------------------------------------------------------------------------
        private static MapDefinition BuildDockNine()
        {
            MapDefinition m = new MapDefinition("docknine", "Dock 9 Warehouse",
                "Container shells stacked three high and a loading bay open to the fog. The manifest lists " +
                "one crate that was never unloaded and never left either.",
                "ambient_warehouse", 38, 24);

            m.Add("Main Floor", 3, 3, 20, 11);
            m.Add("Office", 24, 3, 10, 6);
            m.Add("Cold Store", 24, 10, 10, 4);
            m.AddCorridor("Loading Bay", 3, 15, 31, 4);
            m.Add("Break Room", 3, 20, 10, 4);
            m.Add("Yard Office", 14, 20, 8, 4);
            m.Add("Generator Room", 23, 20, 11, 4);
            m.Wet("Cold Store");
            return m.At(new Vector2Int(4, 16), new Vector2Int(32, 21));
        }

        // ---------------------------------------------------------------------------------
        // 7. SUBLEVEL 4 — underground research facility
        // ---------------------------------------------------------------------------------
        private static MapDefinition BuildSublevelFour()
        {
            MapDefinition m = new MapDefinition("sublevel4", "Sublevel Four",
                "A poured-concrete floor with no windows and one lift that only goes up. Every door has a " +
                "manual seal, and the containment room was sealed from the inside.",
                "ambient_facility", 34, 24);

            m.Add("Control Room", 3, 3, 9, 6);
            m.Add("Lab A", 13, 3, 8, 6);
            m.Add("Lab B", 22, 3, 9, 6);
            m.AddCorridor("Lift Lobby", 3, 10, 28, 4);
            m.Add("Server Room", 3, 15, 7, 7);
            m.Add("Containment", 11, 15, 9, 7);
            m.Add("Incinerator", 21, 15, 6, 7);
            m.Add("Hatch", 28, 15, 3, 7);
            m.Wet("Incinerator");
            return m.At(new Vector2Int(4, 11), new Vector2Int(5, 16));
        }

        // ---------------------------------------------------------------------------------
        // 8. VEYRA APARTMENTS — six flats above a dead lobby
        // ---------------------------------------------------------------------------------
        private static MapDefinition BuildVeyraApartments()
        {
            MapDefinition m = new MapDefinition("veyraapartments", "Veyra Apartments",
                "Six flats sharing one lobby and a stairwell that echoes for too long. Five are empty. The " +
                "sixth has a light on, and the meter for that flat has been cut for eleven years.",
                "ambient_apartment", 32, 26);

            m.Add("Flat 1", 3, 3, 8, 7);
            m.Add("Flat 2", 12, 3, 9, 7);
            m.Add("Flat 3", 22, 3, 7, 7);
            m.AddCorridor("Lobby", 3, 11, 13, 4);
            m.AddCorridor("Stairwell", 19, 11, 10, 4);
            m.Add("Flat 4", 3, 17, 8, 7);
            m.Add("Flat 5", 12, 17, 8, 7);
            m.Add("Flat 6", 21, 17, 8, 7);
            m.Wet("Flat 6");
            return m.At(new Vector2Int(4, 12), new Vector2Int(23, 12));
        }
    }
}
