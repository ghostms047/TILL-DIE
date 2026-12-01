#include "TillDieLocations.h"

namespace
{
	FTDRoomDef MakeRoom(FName Id, FName Function, FVector2D Min, FVector2D Max, bool bDark = false, bool bOutdoors = false)
	{
		FTDRoomDef Room;
		Room.Id = Id;
		Room.Function = Function;
		Room.Centre = (Min + Max) * 0.5f;
		Room.Size = Max - Min;
		Room.Height = 285.f;
		Room.bPitchBlack = bDark;
		Room.bOutdoors = bOutdoors;
		return Room;
	}

	TArray<FTDLocationDef> BuildLocations()
	{
		TArray<FTDLocationDef> Out;

		// ---------------------------------------------------------- 1. Suburban
		{
			FTDLocationDef Def;
			Def.Id = TEXT("maple_street");
			Def.DisplayName = FText::FromString(TEXT("Maple Street House"));
			Def.Story = FText::FromString(TEXT("A family of four left in one night and never listed the property. The neighbours still hear the bathroom tap running."));
			Def.BuildingSize = FVector2D(2400.f, 1800.f);
			Def.WallColour = FLinearColor(0.34f, 0.31f, 0.27f);
			Def.FloorColour = FLinearColor(0.18f, 0.15f, 0.12f);
			Def.FogDensity = 0.02f;
			Def.Rooms = {
				MakeRoom(TEXT("entry"), TEXT("Entrance"), FVector2D(0, 0), FVector2D(800, 600)),
				MakeRoom(TEXT("hall"), TEXT("Hallway"), FVector2D(800, 0), FVector2D(1600, 600)),
				MakeRoom(TEXT("kitchen"), TEXT("Kitchen"), FVector2D(1600, 0), FVector2D(2400, 600)),
				MakeRoom(TEXT("living"), TEXT("LivingRoom"), FVector2D(0, 600), FVector2D(1200, 1800)),
				MakeRoom(TEXT("bedroom"), TEXT("Bedroom"), FVector2D(1200, 600), FVector2D(1800, 1500), true),
				MakeRoom(TEXT("bathroom"), TEXT("Bathroom"), FVector2D(1800, 600), FVector2D(2400, 1200)),
				MakeRoom(TEXT("study"), TEXT("Office"), FVector2D(1800, 1200), FVector2D(2400, 1800), true)
			};
			Def.ExteriorDoors = { FVector2D(400.f, 0.f) };
			Def.RandomSeed = 1101;
			Out.Add(Def);
		}

		// ----------------------------------------------------- 2. Abandoned house
		{
			FTDLocationDef Def;
			Def.Id = TEXT("hollis_manor");
			Def.DisplayName = FText::FromString(TEXT("Hollis Manor"));
			Def.Story = FText::FromString(TEXT("Three generations of the Hollis family, one locked chapel, and a cellar the county sealed twice."));
			Def.BuildingSize = FVector2D(3000.f, 2200.f);
			Def.WallColour = FLinearColor(0.27f, 0.26f, 0.28f);
			Def.FloorColour = FLinearColor(0.13f, 0.12f, 0.13f);
			Def.FogDensity = 0.03f;
			Def.Rooms = {
				MakeRoom(TEXT("foyer"), TEXT("Entrance"), FVector2D(0, 0), FVector2D(900, 700)),
				MakeRoom(TEXT("westhall"), TEXT("Hallway"), FVector2D(900, 0), FVector2D(1500, 700)),
				MakeRoom(TEXT("dining"), TEXT("Kitchen"), FVector2D(1500, 0), FVector2D(2400, 700)),
				MakeRoom(TEXT("servant"), TEXT("Storage"), FVector2D(2400, 0), FVector2D(3000, 700), true),
				MakeRoom(TEXT("parlor"), TEXT("Lounge"), FVector2D(0, 700), FVector2D(900, 1500)),
				MakeRoom(TEXT("grandhall"), TEXT("Hallway"), FVector2D(900, 700), FVector2D(1500, 1500)),
				MakeRoom(TEXT("library"), TEXT("Office"), FVector2D(1500, 700), FVector2D(2400, 1500)),
				MakeRoom(TEXT("chapel"), TEXT("Chapel"), FVector2D(2400, 700), FVector2D(3000, 1500), true),
				MakeRoom(TEXT("cellar"), TEXT("Basement"), FVector2D(0, 1500), FVector2D(1200, 2200), true),
				MakeRoom(TEXT("study"), TEXT("Bedroom"), FVector2D(1200, 1500), FVector2D(2000, 2200)),
				MakeRoom(TEXT("attic"), TEXT("Attic"), FVector2D(2000, 1500), FVector2D(3000, 2200), true)
			};
			Def.ExteriorDoors = { FVector2D(450.f, 0.f) };
			Def.RandomSeed = 2202;
			Out.Add(Def);
		}

		// --------------------------------------------------------- 3. Farmhouse
		{
			FTDLocationDef Def;
			Def.Id = TEXT("redfern_farm");
			Def.DisplayName = FText::FromString(TEXT("Redfern Farmhouse"));
			Def.Story = FText::FromString(TEXT("The Redferns sold grain for forty years. The ledger stops mid-sentence in October 1974."));
			Def.BuildingSize = FVector2D(2600.f, 2000.f);
			Def.WallColour = FLinearColor(0.36f, 0.3f, 0.24f);
			Def.FloorColour = FLinearColor(0.2f, 0.16f, 0.12f);
			Def.FogDensity = 0.035f;
			Def.bPowerStartsOn = false;
			Def.Rooms = {
				MakeRoom(TEXT("porch"), TEXT("Entrance"), FVector2D(0, 0), FVector2D(800, 500)),
				MakeRoom(TEXT("kitchen"), TEXT("Kitchen"), FVector2D(800, 0), FVector2D(1700, 800)),
				MakeRoom(TEXT("scullery"), TEXT("Storage"), FVector2D(1700, 0), FVector2D(2600, 800)),
				MakeRoom(TEXT("living"), TEXT("LivingRoom"), FVector2D(0, 500), FVector2D(800, 1400)),
				MakeRoom(TEXT("hall"), TEXT("Hallway"), FVector2D(800, 800), FVector2D(1700, 1400)),
				MakeRoom(TEXT("bedroom"), TEXT("Bedroom"), FVector2D(0, 1400), FVector2D(1000, 2000)),
				MakeRoom(TEXT("cellar"), TEXT("Basement"), FVector2D(1000, 1400), FVector2D(1700, 2000), true),
				MakeRoom(TEXT("barn"), TEXT("Lounge"), FVector2D(1700, 800), FVector2D(2600, 2000))
			};
			Def.ExteriorDoors = { FVector2D(400.f, 0.f) };
			Def.RandomSeed = 3303;
			Out.Add(Def);
		}

		// ------------------------------------------------------------- 4. Motel
		{
			FTDLocationDef Def;
			Def.Id = TEXT("sunset_motel");
			Def.DisplayName = FText::FromString(TEXT("Sunset Rest Motel"));
			Def.Story = FText::FromString(TEXT("Twelve rooms, one corridor, and a night clerk who signed in every guest with the same pen."));
			Def.BuildingSize = FVector2D(3200.f, 1600.f);
			Def.WallColour = FLinearColor(0.31f, 0.29f, 0.26f);
			Def.FloorColour = FLinearColor(0.17f, 0.15f, 0.14f);
			Def.FogDensity = 0.03f;
			Def.Rooms = {
				MakeRoom(TEXT("lobby"), TEXT("Entrance"), FVector2D(0, 0), FVector2D(700, 600)),
				MakeRoom(TEXT("room101"), TEXT("Bedroom"), FVector2D(700, 0), FVector2D(1300, 600)),
				MakeRoom(TEXT("room102"), TEXT("Bedroom"), FVector2D(1300, 0), FVector2D(1900, 600)),
				MakeRoom(TEXT("room103"), TEXT("Bedroom"), FVector2D(1900, 0), FVector2D(2500, 600), true),
				MakeRoom(TEXT("laundry"), TEXT("Storage"), FVector2D(2500, 0), FVector2D(3200, 600)),
				MakeRoom(TEXT("corridor"), TEXT("Hallway"), FVector2D(0, 600), FVector2D(3200, 1000)),
				MakeRoom(TEXT("room104"), TEXT("Bedroom"), FVector2D(0, 1000), FVector2D(600, 1600)),
				MakeRoom(TEXT("room105"), TEXT("Bedroom"), FVector2D(600, 1000), FVector2D(1200, 1600)),
				MakeRoom(TEXT("room106"), TEXT("Bedroom"), FVector2D(1200, 1000), FVector2D(1800, 1600), true),
				MakeRoom(TEXT("room107"), TEXT("Bedroom"), FVector2D(1800, 1000), FVector2D(2400, 1600)),
				MakeRoom(TEXT("office"), TEXT("Office"), FVector2D(2400, 1000), FVector2D(3200, 1600))
			};
			Def.ExteriorDoors = { FVector2D(350.f, 0.f) };
			Def.RandomSeed = 4404;
			Out.Add(Def);
		}

		// ------------------------------------------------------------- 5. Clinic
		{
			FTDLocationDef Def;
			Def.Id = TEXT("ward_nine");
			Def.DisplayName = FText::FromString(TEXT("Ward 9 Clinic"));
			Def.Story = FText::FromString(TEXT("Decommissioned after a single night in 1993, when every nurse on shift called in sick at the same minute."));
			Def.BuildingSize = FVector2D(2800.f, 2000.f);
			Def.WallColour = FLinearColor(0.32f, 0.34f, 0.33f);
			Def.FloorColour = FLinearColor(0.15f, 0.17f, 0.16f);
			Def.FogDensity = 0.025f;
			Def.Rooms = {
				MakeRoom(TEXT("reception"), TEXT("Entrance"), FVector2D(0, 0), FVector2D(800, 900)),
				MakeRoom(TEXT("exam_a"), TEXT("Office"), FVector2D(800, 0), FVector2D(1500, 900)),
				MakeRoom(TEXT("exam_b"), TEXT("Office"), FVector2D(1500, 0), FVector2D(2200, 900)),
				MakeRoom(TEXT("storage"), TEXT("Storage"), FVector2D(2200, 0), FVector2D(2800, 900), true),
				MakeRoom(TEXT("corridor"), TEXT("Hallway"), FVector2D(0, 900), FVector2D(2800, 1200)),
				MakeRoom(TEXT("ward"), TEXT("Bedroom"), FVector2D(0, 1200), FVector2D(1000, 2000)),
				MakeRoom(TEXT("surgery"), TEXT("Kitchen"), FVector2D(1000, 1200), FVector2D(1900, 2000)),
				MakeRoom(TEXT("morgue"), TEXT("Basement"), FVector2D(1900, 1200), FVector2D(2400, 2000), true),
				MakeRoom(TEXT("office"), TEXT("Office"), FVector2D(2400, 1200), FVector2D(2800, 2000))
			};
			Def.ExteriorDoors = { FVector2D(400.f, 0.f) };
			Def.RandomSeed = 5505;
			Out.Add(Def);
		}

		// ------------------------------------------------------------- 6. School
		{
			FTDLocationDef Def;
			Def.Id = TEXT("ravenhall_school");
			Def.DisplayName = FText::FromString(TEXT("Ravenhall School"));
			Def.Story = FText::FromString(TEXT("Closed for structural reasons in 2001. The attendance register is still filled in every morning."));
			Def.BuildingSize = FVector2D(3200.f, 2400.f);
			Def.WallColour = FLinearColor(0.3f, 0.32f, 0.29f);
			Def.FloorColour = FLinearColor(0.16f, 0.18f, 0.15f);
			Def.FogDensity = 0.025f;
			Def.Rooms = {
				MakeRoom(TEXT("hall"), TEXT("Hallway"), FVector2D(1000, 0), FVector2D(2200, 2400)),
				MakeRoom(TEXT("class_a"), TEXT("Office"), FVector2D(0, 0), FVector2D(1000, 800)),
				MakeRoom(TEXT("class_b"), TEXT("Bedroom"), FVector2D(0, 800), FVector2D(1000, 1600)),
				MakeRoom(TEXT("gym"), TEXT("Lounge"), FVector2D(0, 1600), FVector2D(1000, 2400)),
				MakeRoom(TEXT("class_c"), TEXT("Office"), FVector2D(2200, 0), FVector2D(3200, 800)),
				MakeRoom(TEXT("library"), TEXT("Office"), FVector2D(2200, 800), FVector2D(3200, 1600)),
				MakeRoom(TEXT("cafeteria"), TEXT("Kitchen"), FVector2D(2200, 1600), FVector2D(3200, 2400), true)
			};
			Def.ExteriorDoors = { FVector2D(1600.f, 0.f) };
			Def.RandomSeed = 6606;
			Out.Add(Def);
		}

		// ---------------------------------------------------------- 7. Warehouse
		{
			FTDLocationDef Def;
			Def.Id = TEXT("pier_four");
			Def.DisplayName = FText::FromString(TEXT("Pier 4 Warehouse"));
			Def.Story = FText::FromString(TEXT("Cargo manifests from 1988 list crates that were never unloaded and never signed for."));
			Def.BuildingSize = FVector2D(3000.f, 2200.f);
			Def.WallColour = FLinearColor(0.25f, 0.28f, 0.3f);
			Def.FloorColour = FLinearColor(0.12f, 0.14f, 0.16f);
			Def.FogDensity = 0.035f;
			Def.Rooms = {
				MakeRoom(TEXT("bay"), TEXT("Entrance"), FVector2D(0, 0), FVector2D(3000, 700)),
				MakeRoom(TEXT("mainfloor"), TEXT("Lounge"), FVector2D(0, 700), FVector2D(3000, 1600), true),
				MakeRoom(TEXT("office"), TEXT("Office"), FVector2D(0, 1600), FVector2D(1000, 2200)),
				MakeRoom(TEXT("breakroom"), TEXT("Kitchen"), FVector2D(1000, 1600), FVector2D(1800, 2200)),
				MakeRoom(TEXT("storage"), TEXT("Storage"), FVector2D(1800, 1600), FVector2D(3000, 2200), true)
			};
			Def.ExteriorDoors = { FVector2D(400.f, 0.f) };
			Def.RandomSeed = 7707;
			Out.Add(Def);
		}

		// --------------------------------------------------------- 8. Apartments
		{
			FTDLocationDef Def;
			Def.Id = TEXT("cedar_block");
			Def.DisplayName = FText::FromString(TEXT("Cedar Block Apartments"));
			Def.Story = FText::FromString(TEXT("Eight units, one stairwell, and a landlord who still collects rent in person."));
			Def.BuildingSize = FVector2D(3000.f, 1800.f);
			Def.WallColour = FLinearColor(0.29f, 0.27f, 0.29f);
			Def.FloorColour = FLinearColor(0.14f, 0.13f, 0.15f);
			Def.FogDensity = 0.025f;
			Def.Rooms = {
				MakeRoom(TEXT("lobby"), TEXT("Entrance"), FVector2D(0, 0), FVector2D(800, 700)),
				MakeRoom(TEXT("apt1a"), TEXT("Bedroom"), FVector2D(800, 0), FVector2D(1600, 700)),
				MakeRoom(TEXT("apt1b"), TEXT("LivingRoom"), FVector2D(1600, 0), FVector2D(2400, 700)),
				MakeRoom(TEXT("laundry"), TEXT("Storage"), FVector2D(2400, 0), FVector2D(3000, 700), true),
				MakeRoom(TEXT("corridor"), TEXT("Hallway"), FVector2D(0, 700), FVector2D(3000, 1100)),
				MakeRoom(TEXT("apt2a"), TEXT("Bedroom"), FVector2D(0, 1100), FVector2D(900, 1800)),
				MakeRoom(TEXT("apt2b"), TEXT("Kitchen"), FVector2D(900, 1100), FVector2D(1800, 1800)),
				MakeRoom(TEXT("apt2c"), TEXT("LivingRoom"), FVector2D(1800, 1100), FVector2D(2600, 1800)),
				MakeRoom(TEXT("stairwell"), TEXT("Attic"), FVector2D(2600, 1100), FVector2D(3000, 1800), true)
			};
			Def.ExteriorDoors = { FVector2D(400.f, 0.f) };
			Def.RandomSeed = 8808;
			Out.Add(Def);
		}

		for (FTDLocationDef& Def : Out)
		{
			FTDLocations::GenerateDoorways(Def);
		}

		return Out;
	}
}

void FTDLocations::GenerateDoorways(FTDLocationDef& Def)
{
	// Interior doorways sit at the midpoint of every shared wall segment long
	// enough to hold a door. This keeps openings aligned with both rooms.
	const float DoorWidth = 120.f;
	const float MinOverlap = 240.f;

	for (int32 A = 0; A < Def.Rooms.Num(); ++A)
	{
		const FTDRoomDef& RoomA = Def.Rooms[A];
		const FVector2D AMin = RoomA.Centre - RoomA.Size * 0.5f;
		const FVector2D AMax = RoomA.Centre + RoomA.Size * 0.5f;

		for (int32 B = A + 1; B < Def.Rooms.Num(); ++B)
		{
			const FTDRoomDef& RoomB = Def.Rooms[B];
			const FVector2D BMin = RoomB.Centre - RoomB.Size * 0.5f;
			const FVector2D BMax = RoomB.Centre + RoomB.Size * 0.5f;

			auto AddDoor = [&Def](const FVector2D& Position, float Width)
			{
				for (const FTDLinkDef& Existing : Def.Links)
				{
					if (FVector2D::Distance(Existing.Position, Position) < 40.f)
					{
						return;
					}
				}
				FTDLinkDef Link;
				Link.Position = Position;
				Link.Width = Width;
				Link.bHasDoor = true;
				Def.Links.Add(Link);
			};

			// Vertical shared edge.
			if (FMath::Abs(AMax.X - BMin.X) < 1.f || FMath::Abs(BMax.X - AMin.X) < 1.f)
			{
				const float X = FMath::Abs(AMax.X - BMin.X) < 1.f ? AMax.X : AMin.X;
				const float MinY = FMath::Max(AMin.Y, BMin.Y);
				const float MaxY = FMath::Min(AMax.Y, BMax.Y);
				if (MaxY - MinY >= MinOverlap)
				{
					AddDoor(FVector2D(X, (MinY + MaxY) * 0.5f), DoorWidth);
				}
			}

			// Horizontal shared edge.
			if (FMath::Abs(AMax.Y - BMin.Y) < 1.f || FMath::Abs(BMax.Y - AMin.Y) < 1.f)
			{
				const float Y = FMath::Abs(AMax.Y - BMin.Y) < 1.f ? AMax.Y : AMin.Y;
				const float MinX = FMath::Max(AMin.X, BMin.X);
				const float MaxX = FMath::Min(AMax.X, BMax.X);
				if (MaxX - MinX >= MinOverlap)
				{
					AddDoor(FVector2D((MinX + MaxX) * 0.5f, Y), DoorWidth);
				}
			}
		}
	}

	for (const FVector2D& ExteriorDoor : Def.ExteriorDoors)
	{
		FTDLinkDef Link;
		Link.Position = ExteriorDoor;
		Link.Width = 150.f;
		Link.bHasDoor = true;
		Link.bExterior = true;
		Def.Links.Add(Link);
	}
}

const TArray<FTDLocationDef>& FTDLocations::All()
{
	static const TArray<FTDLocationDef> Data = BuildLocations();
	return Data;
}

const FTDLocationDef* FTDLocations::Get(uint8 Index)
{
	const TArray<FTDLocationDef>& AllLocations = All();
	return AllLocations.IsValidIndex(Index) ? &AllLocations[Index] : nullptr;
}

int32 FTDLocations::Count()
{
	return All().Num();
}

FString FTDLocations::NameOf(uint8 Index)
{
	if (const FTDLocationDef* Def = Get(Index))
	{
		return Def->DisplayName.ToString();
	}
	return FString();
}

FTransform FTDLocations::GetSpawnTransform(const FTDLocationDef& Def, int32 PlayerIndex)
{
	const FVector2D Door = Def.ExteriorDoors.IsValidIndex(0) ? Def.ExteriorDoors[0] : FVector2D(Def.BuildingSize.X * 0.5f, 0.f);
	const float Spread = 90.f;
	const float Offset = (PlayerIndex - (TD_MAX_PLAYERS - 1) * 0.5f) * Spread;
	const FVector Location(Door.X + Offset, Door.Y - 320.f, 95.f);
	return FTransform(FRotator(0.f, 90.f, 0.f), Location);
}
