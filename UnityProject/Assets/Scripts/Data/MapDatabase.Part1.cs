using UnityEngine;

namespace TillDie.Data
{
    public static partial class MapDatabase
    {
        // ---------------------------------------------------------------------------------
        // 1. ROWAN HOUSE — abandoned family home
        // ---------------------------------------------------------------------------------
        private static MapDefinition BuildRowanHouse()
        {
            MapDefinition m = new MapDefinition("rowanhouse", "Rowan House",
                "A two-storey family home abandoned mid-renovation. Furniture is stacked against walls, " +
                "dust sheets cover the mirrors, and the kitchen still smells faintly of gas.",
                "ambient_house", 30, 20);

            m.Add("Kitchen", 2, 2, 9, 5);
            m.Add("Pantry", 11, 2, 5, 4);
            m.Add("Dining Room", 17, 2, 11, 6);
            m.Add("Living Room", 2, 8, 9, 7);
            m.AddCorridor("Main Hall", 11, 7, 5, 9);
            m.Add("Bathroom", 17, 9, 6, 5);
            m.Add("Study", 23, 9, 5, 5);
            m.Add("Bedroom", 2, 16, 9, 3);
            m.AddCorridor("Foyer", 11, 16, 5, 3);
            m.Add("Master Bedroom", 17, 15, 11, 4);
            m.Wet("Bathroom").Wet("Kitchen");
            return m.At(new Vector2Int(13, 17), new Vector2Int(3, 3));
        }

        // ---------------------------------------------------------------------------------
        // 2. PINEWOOD MOTEL — roadside motel, wing closed for years
        // ---------------------------------------------------------------------------------
        private static MapDefinition BuildPinewoodMotel()
        {
            MapDefinition m = new MapDefinition("pinewoodmotel", "Pinewood Motel",
                "Eight rooms along an open walkway, six of them permanently locked. The office ledger " +
                "stops mid-sentence in nineteen eighty-nine and the ice machine never stopped running.",
                "ambient_motel", 34, 24);

            m.Add("Office", 3, 3, 8, 6);
            m.Add("Room 4", 12, 3, 6, 6);
            m.Add("Room 5", 19, 3, 6, 6);
            m.Add("Room 6", 26, 3, 6, 6);
            m.AddCorridor("Walkway", 3, 10, 29, 3);
            m.Add("Room 7", 3, 14, 6, 7);
            m.Add("Room 8", 10, 14, 6, 7);
            m.Add("Laundry", 17, 14, 6, 7);
            m.Add("Storage", 24, 14, 5, 7);
            m.Add("Utility", 30, 14, 3, 7);
            m.Wet("Laundry");
            return m.At(new Vector2Int(4, 11), new Vector2Int(31, 15));
        }

        // ---------------------------------------------------------------------------------
        // 3. HEARTH CABIN — rural cabin in the woods
        // ---------------------------------------------------------------------------------
        private static MapDefinition BuildHearthCabin()
        {
            MapDefinition m = new MapDefinition("hearthcabin", "Hearth Cabin",
                "A single-storey hunting cabin built around one enormous stone fireplace. The chimney " +
                "draws even when there is no fire, and something below the floor keeps moving furniture.",
                "ambient_cabin", 26, 18);

            m.Add("Great Room", 2, 2, 9, 7);
            m.Add("Kitchen", 12, 2, 6, 6);
            m.Add("Back Room", 19, 2, 5, 6);
            m.AddCorridor("Hallway", 2, 10, 22, 2);
            m.Add("Bedroom", 2, 13, 7, 4);
            m.Add("Cellar", 10, 13, 6, 4);
            m.Add("Washroom", 17, 13, 6, 4);
            m.Wet("Washroom").Wet("Cellar");
            return m.At(new Vector2Int(2, 11), new Vector2Int(20, 3));
        }

        // ---------------------------------------------------------------------------------
        // 4. ASHFIELD SCHOOL — rural school, closed after one term
        // ---------------------------------------------------------------------------------
        private static MapDefinition BuildAshfieldSchool()
        {
            MapDefinition m = new MapDefinition("ashfieldschool", "Ashfield School",
                "Two rows of classrooms off a single long corridor, with a gym at the back and a " +
                "cafeteria that still smells of boiled milk. Attendance records show one extra pupil.",
                "ambient_school", 36, 26);

            m.Add("Class 1A", 3, 4, 8, 6);
            m.Add("Class 1B", 12, 4, 8, 6);
            m.Add("Library", 21, 4, 6, 6);
            m.Add("Staff Room", 28, 4, 5, 6);
            m.AddCorridor("Corridor", 3, 11, 30, 3);
            m.Add("Class 2A", 3, 15, 8, 7);
            m.Add("Class 2B", 12, 15, 8, 7);
            m.Add("Gym", 21, 15, 7, 7);
            m.Add("Cafeteria", 29, 15, 5, 7);
            m.Wet("Cafeteria");
            return m.At(new Vector2Int(4, 12), new Vector2Int(29, 5));
        }
    }
}
