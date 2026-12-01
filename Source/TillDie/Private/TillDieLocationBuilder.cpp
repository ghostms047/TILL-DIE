#include "TillDieLocationBuilder.h"
#include "TillDie.h"
#include "TillDieLocations.h"
#include "TillDieWorldObjects.h"
#include "TillDieEquipment.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"

namespace
{
	UStaticMesh* BasicCube()
	{
		static UStaticMesh* Mesh = nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); }
		return Mesh;
	}

	UMaterialInterface* BasicMaterial()
	{
		static UMaterialInterface* Material = nullptr;
		if (!Material) { Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")); }
		return Material;
	}

	constexpr float WallThickness = 14.f;
	constexpr float DoorHeight = 212.f;

}

ATDLocationBuilder::ATDLocationBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(false);

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	FloorInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Floors"));
	FloorInstances->SetupAttachment(Root);
	FloorInstances->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	FloorInstances->SetCollisionResponseToAllChannels(ECR_Block);
	FloorInstances->SetCastShadow(false);
	FloorInstances->SetMobility(EComponentMobility::Movable);

	WallInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Walls"));
	WallInstances->SetupAttachment(Root);
	WallInstances->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	WallInstances->SetCollisionResponseToAllChannels(ECR_Block);
	WallInstances->SetCastShadow(true);
	WallInstances->SetMobility(EComponentMobility::Movable);

	CeilingInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Ceilings"));
	CeilingInstances->SetupAttachment(Root);
	CeilingInstances->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CeilingInstances->SetCollisionResponseToAllChannels(ECR_Block);
	CeilingInstances->SetCastShadow(false);
	CeilingInstances->SetMobility(EComponentMobility::Movable);

	PropInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("StaticProps"));
	PropInstances->SetupAttachment(Root);
	PropInstances->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PropInstances->SetCollisionResponseToAllChannels(ECR_Block);
	PropInstances->SetCastShadow(true);
	PropInstances->SetMobility(EComponentMobility::Movable);
}

void ATDLocationBuilder::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDLocationBuilder, LocationIndex);
	DOREPLIFETIME(ATDLocationBuilder, Seed);
	DOREPLIFETIME(ATDLocationBuilder, bGeometryReady);
}

void ATDLocationBuilder::BeginPlay()
{
	Super::BeginPlay();

	if (bGeometryReady || LocationIndex != 0)
	{
		Definition = FTDLocations::Get(LocationIndex);
		if (!bBuiltGeometry)
		{
			BuildGeometry();
		}
	}
}

void ATDLocationBuilder::BuildServer(uint8 InLocationIndex, int32 InSeed)
{
	if (!HasAuthority())
	{
		return;
	}

	LocationIndex = InLocationIndex;
	Seed = InSeed;
	Definition = FTDLocations::Get(LocationIndex);
	ClearGeometry();

	BuildGeometry();
	BuildNavGrid();

	bGeometryReady = true;
	FRandomStream Stream(Seed);
	BuildGameplayActors(Stream);
	OnRep_Location();
}

void ATDLocationBuilder::OnRep_Location()
{
	Definition = FTDLocations::Get(LocationIndex);
	if (!bBuiltGeometry)
	{
		BuildGeometry();
	}
}

const TArray<FTDRoomDef>& ATDLocationBuilder::GetRooms() const
{
	static const TArray<FTDRoomDef> Empty;
	return Definition ? Definition->Rooms : Empty;
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

void ATDLocationBuilder::ClearGeometry()
{
	if (FloorInstances) { FloorInstances->ClearInstances(); }
	if (WallInstances) { WallInstances->ClearInstances(); }
	if (CeilingInstances) { CeilingInstances->ClearInstances(); }
	if (PropInstances) { PropInstances->ClearInstances(); }
	bBuiltGeometry = false;
}

void ATDLocationBuilder::AddBox(UInstancedStaticMeshComponent* Component, const FVector& Centre, const FVector& Size, float YawDegrees)
{
	if (!Component)
	{
		return;
	}

	// Engine cube is 100cm; instance scale is in metres.
	const FVector Scale(FMath::Max(0.01f, Size.X / 100.f), FMath::Max(0.01f, Size.Y / 100.f), FMath::Max(0.01f, Size.Z / 100.f));
	const FTransform Transform(FRotator(0.f, YawDegrees, 0.f), Centre, Scale);
	Component->AddInstance(Transform, true);
}

void ATDLocationBuilder::BuildGeometry()
{
	if (bBuiltGeometry || !Definition)
	{
		return;
	}

	BaseMaterial = BasicMaterial();
	if (BaseMaterial)
	{
		WallMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		FloorMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		CeilingMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		WallMaterial->SetVectorParameterValue(TEXT("Color"), Definition->WallColour);
		FloorMaterial->SetVectorParameterValue(TEXT("Color"), Definition->FloorColour);
		CeilingMaterial->SetVectorParameterValue(TEXT("Color"), Definition->WallColour * 0.7f);
	}
	if (UStaticMesh* Cube = BasicCube())
	{
		FloorInstances->SetStaticMesh(Cube);
		WallInstances->SetStaticMesh(Cube);
		CeilingInstances->SetStaticMesh(Cube);
		PropInstances->SetStaticMesh(Cube);
	}
	if (WallMaterial) { WallInstances->SetMaterial(0, WallMaterial); }
	if (FloorMaterial) { FloorInstances->SetMaterial(0, FloorMaterial); }
	if (CeilingMaterial) { CeilingInstances->SetMaterial(0, CeilingMaterial); }

	TSet<FString> BuiltWalls;

	for (const FTDRoomDef& Room : Definition->Rooms)
	{
		const FVector2D Min = Room.Centre - Room.Size * 0.5f;
		const FVector2D Max = Room.Centre + Room.Size * 0.5f;

		// Floor and ceiling slabs.
		AddBox(FloorInstances, FVector((Min.X + Max.X) * 0.5f, (Min.Y + Max.Y) * 0.5f, -8.f),
			FVector(Room.Size.X, Room.Size.Y, 16.f), 0.f);

		if (!Room.bOutdoors)
		{
			AddBox(CeilingInstances, FVector((Min.X + Max.X) * 0.5f, (Min.Y + Max.Y) * 0.5f, Room.Height + 8.f),
				FVector(Room.Size.X, Room.Size.Y, 16.f), 0.f);
		}

		// Four walls, deduplicated against neighbouring rooms, with door holes.
		struct FEdge { FVector2D Start; FVector2D End; };
		const FEdge Edges[4] =
		{
			{ FVector2D(Min.X, Min.Y), FVector2D(Max.X, Min.Y) },
			{ FVector2D(Max.X, Min.Y), FVector2D(Max.X, Max.Y) },
			{ FVector2D(Max.X, Max.Y), FVector2D(Min.X, Max.Y) },
			{ FVector2D(Min.X, Max.Y), FVector2D(Min.X, Min.Y) }
		};

		for (const FEdge& Edge : Edges)
		{
			const bool bHorizontal = FMath::IsNearlyEqual(Edge.Start.Y, Edge.End.Y, 1.f);
			const FString Key = bHorizontal
				? FString::Printf(TEXT("H|%.0f|%.0f|%.0f"), Edge.Start.Y, FMath::Min(Edge.Start.X, Edge.End.X), FMath::Max(Edge.Start.X, Edge.End.X))
				: FString::Printf(TEXT("V|%.0f|%.0f|%.0f"), Edge.Start.X, FMath::Min(Edge.Start.Y, Edge.End.Y), FMath::Max(Edge.Start.Y, Edge.End.Y));

			if (BuiltWalls.Contains(Key))
			{
				continue;
			}
			BuiltWalls.Add(Key);

			AddWallWithOpenings(Edge.Start, Edge.End, Room.Height, WallThickness, bHorizontal);
		}
	}

	bBuiltGeometry = true;
	UE_LOG(LogTillDie, Log, TEXT("Built location %s (%d rooms, %d wall instances)"),
		Definition ? *Definition->Id.ToString() : TEXT("?"),
		Definition ? Definition->Rooms.Num() : 0,
		WallInstances ? WallInstances->GetInstanceCount() : 0);
}

void ATDLocationBuilder::AddWallWithOpenings(const FVector2D& Start, const FVector2D& End, float Height, float Thickness, bool bHorizontal)
{
	const float Length = FVector2D::Distance(Start, End);
	if (Length < 20.f)
	{
		return;
	}

	FVector2D Direction = (End - Start) / Length;
	const float SpanMinX = FMath::Min(Start.X, End.X) - 2.f;
	const float SpanMaxX = FMath::Max(Start.X, End.X) + 2.f;
	const float SpanMinY = FMath::Min(Start.Y, End.Y) - 2.f;
	const float SpanMaxY = FMath::Max(Start.Y, End.Y) + 2.f;

	// Collect openings lying on this wall line.
	TArray<TPair<float, float>> Openings; // start/end along the wall, 0..Length
	for (const FTDLinkDef& Link : Definition->Links)
	{
		const bool bOnWall = bHorizontal
			? (FMath::Abs(Link.Position.Y - Start.Y) < 4.f && Link.Position.X > SpanMinX && Link.Position.X < SpanMaxX)
			: (FMath::Abs(Link.Position.X - Start.X) < 4.f && Link.Position.Y > SpanMinY && Link.Position.Y < SpanMaxY);
		if (!bOnWall)
		{
			continue;
		}

		const float Along = bHorizontal ? (Link.Position.X - Start.X) : (Link.Position.Y - Start.Y);
		const float Half = Link.Width * 0.5f;
		Openings.Add(TPair<float, float>(Along - Half, Along + Half));
	}

	Openings.Sort([](const TPair<float, float>& A, const TPair<float, float>& B) { return A.Key < B.Key; });

	float Cursor = 0.f;
	const float WallZ = Height * 0.5f;

	auto AddSegment = [&](float From, float To)
	{
		const float SegmentLength = To - From;
		if (SegmentLength < 8.f)
		{
			return;
		}
		const FVector2D Centre2D = Start + Direction * ((From + To) * 0.5f);
		AddBox(WallInstances, FVector(Centre2D.X, Centre2D.Y, WallZ),
			bHorizontal ? FVector(SegmentLength, Thickness, Height) : FVector(Thickness, SegmentLength, Height), 0.f);
	};

	for (const TPair<float, float>& Opening : Openings)
	{
		const float From = FMath::Clamp(Opening.Key, 0.f, Length);
		const float To = FMath::Clamp(Opening.Value, 0.f, Length);
		if (To <= Cursor)
		{
			continue;
		}
		AddSegment(Cursor, FMath::Max(Cursor, From));

		// Lintel above the doorway.
		const float LintelHeight = Height - DoorHeight;
		if (LintelHeight > 10.f)
		{
			const float LintelLength = To - From;
			const FVector2D LintelCentre = Start + Direction * ((From + To) * 0.5f);
			AddBox(WallInstances, FVector(LintelCentre.X, LintelCentre.Y, DoorHeight + LintelHeight * 0.5f),
				bHorizontal ? FVector(LintelLength, Thickness, LintelHeight) : FVector(Thickness, LintelLength, LintelHeight), 0.f);
		}
		Cursor = FMath::Max(Cursor, To);
	}
	AddSegment(Cursor, Length);
}

// ---------------------------------------------------------------------------
// Gameplay actors
// ---------------------------------------------------------------------------

void ATDLocationBuilder::BuildGameplayActors(FRandomStream& Stream)
{
	if (!HasAuthority() || bBuiltGameplay || !Definition)
	{
		return;
	}
	bBuiltGameplay = true;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;

	PowerSystem = GetWorld()->SpawnActor<ATDPowerSystem>(ATDPowerSystem::StaticClass(), FTransform::Identity, Params);
	if (PowerSystem)
	{
		PowerSystem->SetPowerOn(Definition->bPowerStartsOn, false);
	}

	// Doors.
	for (const FTDLinkDef& Link : Definition->Links)
	{
		float Yaw = 0.f;
		bool bVertical = false;
		DetermineDoorOrientation(Link.Position, Yaw, bVertical);

		const FVector HingeLocation(Link.Position.X - (bVertical ? 0.f : Link.Width * 0.5f),
			Link.Position.Y - (bVertical ? Link.Width * 0.5f : 0.f), 0.f);

		ATDDoor* Door = GetWorld()->SpawnActor<ATDDoor>(ATDDoor::StaticClass(),
			FTransform(FRotator(0.f, Yaw, 0.f), HingeLocation), Params);
		if (Door)
		{
			if (Link.bExterior)
			{
				Door->SetLocked(false);
			}
		}
	}

	// Room lights, switches and furniture.
	for (const FTDRoomDef& Room : Definition->Rooms)
	{
		SpawnRoomContents(Room, Stream);
	}

	// Breaker panel in the most service-like room available.
	FName BreakerRoom = TEXT("Basement");
	auto RoomExists = [this](FName Function) { return Definition->Rooms.ContainsByPredicate([Function](const FTDRoomDef& R) { return R.Function == Function; }); };
	if (!RoomExists(BreakerRoom)) { BreakerRoom = TEXT("Storage"); }
	if (!RoomExists(BreakerRoom)) { BreakerRoom = TEXT("Hallway"); }
	if (!RoomExists(BreakerRoom) && Definition->Rooms.Num() > 0) { BreakerRoom = Definition->Rooms[0].Function; }

	const FVector BreakerLocation = GetRoomCentre(BreakerRoom) + FVector(-60.f, 0.f, 0.f);
	ATDBreakerPanel* Breaker = GetWorld()->SpawnActor<ATDBreakerPanel>(ATDBreakerPanel::StaticClass(),
		FTransform(FRotator(0.f, 180.f, 0.f), BreakerLocation), Params);
	if (Breaker)
	{
		Breaker->SetPowerSystem(PowerSystem);
	}

	// Exit van and charging station outside the entrance.
	const FVector2D ExteriorDoor = Definition->ExteriorDoors.IsValidIndex(0) ? Definition->ExteriorDoors[0] : FVector2D(Definition->BuildingSize.X * 0.5f, 0.f);
	ExitVan = GetWorld()->SpawnActor<ATDExitVan>(ATDExitVan::StaticClass(),
		FTransform(FRotator(0.f, 90.f, 0.f), FVector(ExteriorDoor.X - 420.f, ExteriorDoor.Y - 760.f, 130.f)), Params);

	ChargingStation = GetWorld()->SpawnActor<ATDChargingStation>(ATDChargingStation::StaticClass(),
		FTransform(FRotator::ZeroRotator, FVector(ExteriorDoor.X + 160.f, ExteriorDoor.Y - 560.f, 45.f)), Params);
}

void ATDLocationBuilder::DetermineDoorOrientation(const FVector2D& Position, float& OutYaw, bool& bOutVerticalWall) const
{
	bOutVerticalWall = false;
	if (!Definition)
	{
		OutYaw = 0.f;
		return;
	}

	for (const FTDRoomDef& Room : Definition->Rooms)
	{
		const FVector2D Min = Room.Centre - Room.Size * 0.5f;
		const FVector2D Max = Room.Centre + Room.Size * 0.5f;

		if (FMath::IsNearlyEqual(Position.Y, Min.Y, 3.f) || FMath::IsNearlyEqual(Position.Y, Max.Y, 3.f))
		{
			if (Position.X > Min.X - 3.f && Position.X < Max.X + 3.f)
			{
				OutYaw = 0.f;
				bOutVerticalWall = false;
				return;
			}
		}
		if (FMath::IsNearlyEqual(Position.X, Min.X, 3.f) || FMath::IsNearlyEqual(Position.X, Max.X, 3.f))
		{
			if (Position.Y > Min.Y - 3.f && Position.Y < Max.Y + 3.f)
			{
				OutYaw = 90.f;
				bOutVerticalWall = true;
				return;
			}
		}
	}
	OutYaw = 0.f;
}

void ATDLocationBuilder::SpawnRoomContents(const FTDRoomDef& Room, FRandomStream& Stream)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;

	const FVector Min(Room.Centre.X - Room.Size.X * 0.5f, Room.Centre.Y - Room.Size.Y * 0.5f, 0.f);
	const FVector Max(Room.Centre.X + Room.Size.X * 0.5f, Room.Centre.Y + Room.Size.Y * 0.5f, 0.f);

	// Lighting.
	if (!Room.bOutdoors)
	{
		const bool bHasLight = !Room.bPitchBlack;
		if (bHasLight)
		{
			const FLinearColor Warm(1.f, 0.86f, 0.66f, 1.f);
			ATDRoomLight* Light = GetWorld()->SpawnActor<ATDRoomLight>(ATDRoomLight::StaticClass(),
				FTransform(FRotator::ZeroRotator, FVector(Room.Centre.X, Room.Centre.Y, Room.Height - 30.f)), Params);
			if (Light)
			{
				Light->InitLight(Room.Id, PowerSystem, Warm, 3.6f);
			}

			// Switch within reach of the room's first doorway, or a wall.
			FVector SwitchLocation(Room.Centre.X + Room.Size.X * 0.5f - 25.f, Room.Centre.Y + 40.f, 120.f);
			for (const FTDLinkDef& Link : Definition->Links)
			{
				if (FMath::Abs(Link.Position.X - Room.Centre.X) < Room.Size.X * 0.5f + 40.f &&
					FMath::Abs(Link.Position.Y - Room.Centre.Y) < Room.Size.Y * 0.5f + 40.f)
				{
					SwitchLocation = FVector(Link.Position.X + 70.f, Link.Position.Y, 120.f);
					break;
				}
			}
			ATDLightSwitch* LightSwitch = GetWorld()->SpawnActor<ATDLightSwitch>(ATDLightSwitch::StaticClass(),
				FTransform(FRotator::ZeroRotator, SwitchLocation), Params);
			if (LightSwitch)
			{
				LightSwitch->SetRoomLight(Light);
			}
		}
	}

	// Hiding furniture.
	const int32 HidingCount = (Room.Function == TEXT("Bedroom") || Room.Function == TEXT("Storage")) ? 1 : (Stream.FRand() < 0.4f ? 1 : 0);
	for (int32 Index = 0; Index < HidingCount; ++Index)
	{
		const FVector Location(
			Stream.FRandRange(Min.X + 90.f, Max.X - 90.f),
			Stream.FRandRange(Min.Y + 90.f, Max.Y - 90.f),
			0.f);
		GetWorld()->SpawnActor<ATDHidingSpot>(ATDHidingSpot::StaticClass(),
			FTransform(FRotator(0.f, Stream.FRandRange(0.f, 360.f), 0.f), Location), Params);
	}

	// Furniture / loose props.
	const int32 PropCount = 1 + Stream.RandRange(0, 3);
	for (int32 Index = 0; Index < PropCount; ++Index)
	{
		const FVector Location(
			Stream.FRandRange(Min.X + 70.f, Max.X - 70.f),
			Stream.FRandRange(Min.Y + 70.f, Max.Y - 70.f),
			40.f);

		ATDProp* Prop = GetWorld()->SpawnActor<ATDProp>(ATDProp::StaticClass(),
			FTransform(FRotator(0.f, Stream.FRandRange(0.f, 360.f), 0.f), Location), Params);
		if (Prop)
		{
			if (UStaticMeshComponent* Mesh = Prop->FindComponentByClass<UStaticMeshComponent>())
			{
				const float Height = Stream.FRandRange(0.4f, 1.1f);
				Mesh->SetRelativeScale3D(FVector(Stream.FRandRange(0.5f, 1.4f), Stream.FRandRange(0.5f, 1.4f), Height));
				const FLinearColor Tint = Definition->FloorColour * Stream.FRandRange(1.2f, 2.2f);
				Mesh->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(Tint.R, Tint.G, Tint.B));
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Navigation
// ---------------------------------------------------------------------------

void ATDLocationBuilder::BuildNavGrid()
{
	if (!Definition)
	{
		return;
	}

	NavOrigin = FVector2D(-350.f, -900.f);
	NavCellSize = 100.f;
	NavWidth = FMath::CeilToInt((Definition->BuildingSize.X + 700.f) / NavCellSize);
	NavHeight = FMath::CeilToInt((Definition->BuildingSize.Y + 1100.f) / NavCellSize);
	NavWalkable.Init(0, NavWidth * NavHeight);

	auto IsInsideRoom = [this](const FVector2D& Point, float Inset) -> bool
	{
		for (const FTDRoomDef& Room : Definition->Rooms)
		{
			const FVector2D Min = Room.Centre - Room.Size * 0.5f + FVector2D(Inset, Inset);
			const FVector2D Max = Room.Centre + Room.Size * 0.5f - FVector2D(Inset, Inset);
			if (Point.X >= Min.X && Point.X <= Max.X && Point.Y >= Min.Y && Point.Y <= Max.Y)
			{
				return true;
			}
		}
		return false;
	};

	for (int32 Y = 0; Y < NavHeight; ++Y)
	{
		for (int32 X = 0; X < NavWidth; ++X)
		{
			const FVector2D Point = FVector2D(NavOrigin.X + (X + 0.5f) * NavCellSize, NavOrigin.Y + (Y + 0.5f) * NavCellSize);
			bool bWalkable = IsInsideRoom(Point, 46.f);

			// Doorways are walkable through the wall thickness.
			if (!bWalkable)
			{
				for (const FTDLinkDef& Link : Definition->Links)
				{
					const float HalfWidth = Link.Width * 0.55f;
					if (FMath::Abs(Point.X - Link.Position.X) < HalfWidth && FMath::Abs(Point.Y - Link.Position.Y) < HalfWidth)
					{
						bWalkable = true;
						break;
					}
				}
			}

			// Spawn apron outside the entrance.
			if (!bWalkable && Definition->ExteriorDoors.Num() > 0)
			{
				const FVector2D Door = Definition->ExteriorDoors[0];
				if (Point.Y < Door.Y && Point.Y > Door.Y - 650.f && FMath::Abs(Point.X - Door.X) < 280.f)
				{
					bWalkable = true;
				}
			}

			NavWalkable[Y * NavWidth + X] = bWalkable ? 1 : 0;
		}
	}
}

bool ATDLocationBuilder::IsCellWalkable(int32 X, int32 Y) const
{
	if (X < 0 || Y < 0 || X >= NavWidth || Y >= NavHeight)
	{
		return false;
	}
	return NavWalkable[Y * NavWidth + X] != 0;
}

FVector ATDLocationBuilder::CellToWorld(int32 X, int32 Y) const
{
	return FVector(NavOrigin.X + (X + 0.5f) * NavCellSize, NavOrigin.Y + (Y + 0.5f) * NavCellSize, 0.f);
}

bool ATDLocationBuilder::IsWalkableLocation(const FVector& Location) const
{
	return IsCellWalkable(WorldToCellX(Location.X), WorldToCellY(Location.Y));
}

bool ATDLocationBuilder::FindPathCells(const FIntPoint& Start, const FIntPoint& End, TArray<FIntPoint>& OutCells) const
{
	if (!IsCellWalkable(End.X, End.Y) || !IsCellWalkable(Start.X, Start.Y))
	{
		return false;
	}

	struct FNode
	{
		FIntPoint Cell;
		int32 G = 0;
		int32 F = 0;
	};

	const int32 CellCount = NavWidth * NavHeight;
	TArray<int32> GScore;
	GScore.Init(INDEX_NONE, CellCount);
	TArray<int32> CameFrom;
	CameFrom.Init(INDEX_NONE, CellCount);
	TArray<uint8> Closed;
	Closed.Init(0, CellCount);

	auto Heuristic = [&](const FIntPoint& A, const FIntPoint& B)
	{
		const int32 DX = FMath::Abs(A.X - B.X);
		const int32 DY = FMath::Abs(A.Y - B.Y);
		return 10 * (DX + DY) + (14 - 2 * 10) * FMath::Min(DX, DY);
	};

	TArray<FNode> Open;
	FNode First;
	First.Cell = Start;
	First.G = 0;
	First.F = Heuristic(Start, End);
	Open.HeapPush(First, [](const FNode& A, const FNode& B) { return A.F < B.F; });
	GScore[Start.Y * NavWidth + Start.X] = 0;

	const FIntPoint Dirs[8] =
	{
		FIntPoint(1,0), FIntPoint(-1,0), FIntPoint(0,1), FIntPoint(0,-1),
		FIntPoint(1,1), FIntPoint(1,-1), FIntPoint(-1,1), FIntPoint(-1,-1)
	};

	int32 Guard = 0;
	while (Open.Num() > 0 && Guard++ < 20000)
	{
		FNode Current;
		Open.HeapPop(Current, [](const FNode& A, const FNode& B) { return A.F < B.F; });

		const int32 CurrentIndex = Current.Cell.Y * NavWidth + Current.Cell.X;
		if (Closed[CurrentIndex])
		{
			continue;
		}
		Closed[CurrentIndex] = 1;

		if (Current.Cell == End)
		{
			// Reconstruct.
			TArray<FIntPoint> Reversed;
			int32 Index = CurrentIndex;
			while (Index != INDEX_NONE)
			{
				Reversed.Add(FIntPoint(Index % NavWidth, Index / NavWidth));
				Index = CameFrom[Index];
			}
			OutCells.Reset(Reversed.Num());
			for (int32 i = Reversed.Num() - 1; i >= 0; --i)
			{
				OutCells.Add(Reversed[i]);
			}
			return true;
		}

		for (const FIntPoint& Dir : Dirs)
		{
			const FIntPoint Next = Current.Cell + Dir;
			if (!IsCellWalkable(Next.X, Next.Y))
			{
				continue;
			}
			if (Dir.X != 0 && Dir.Y != 0)
			{
				if (!IsCellWalkable(Current.Cell.X + Dir.X, Current.Cell.Y) || !IsCellWalkable(Current.Cell.X, Current.Cell.Y + Dir.Y))
				{
					continue;
				}
			}
			const int32 NextIndex = Next.Y * NavWidth + Next.X;
			const int32 StepCost = (Dir.X != 0 && Dir.Y != 0) ? 14 : 10;
			const int32 Tentative = Current.G + StepCost;
			if (GScore[NextIndex] != INDEX_NONE && Tentative >= GScore[NextIndex])
			{
				continue;
			}
			GScore[NextIndex] = Tentative;
			CameFrom[NextIndex] = CurrentIndex;
			FNode Node;
			Node.Cell = Next;
			Node.G = Tentative;
			Node.F = Tentative + Heuristic(Next, End);
			Open.HeapPush(Node, [](const FNode& A, const FNode& B) { return A.F < B.F; });
		}
	}
	return false;
}

void ATDLocationBuilder::SpawnResidueForRoom(FName RoomFunction, int32 Count)
{
	if (!HasAuthority() || !Definition)
	{
		return;
	}

	FRandomStream Stream(Seed + 991);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Point = GetRandomPointInRoomFunction(RoomFunction, Stream);
		ATDUVTrace* Trace = GetWorld()->SpawnActor<ATDUVTrace>(ATDUVTrace::StaticClass(),
			FTransform(FRotator(0.f, Stream.FRandRange(0.f, 360.f), 0.f), FVector(Point.X, Point.Y, 32.f)), Params);
		if (Trace)
		{
			Trace->SetTraceKind(Index % 3);
		}
	}
}

bool ATDLocationBuilder::FindPath(const FVector& From, const FVector& To, TArray<FVector>& OutPath) const
{
	if (NavWalkable.Num() == 0)
	{
		return false;
	}

	FIntPoint StartCell(WorldToCellX(From.X), WorldToCellY(From.Y));
	FIntPoint EndCell(WorldToCellX(To.X), WorldToCellY(To.Y));

	auto FindNearestWalkable = [this](FIntPoint Cell)
	{
		if (IsCellWalkable(Cell.X, Cell.Y))
		{
			return Cell;
		}
		for (int32 Radius = 1; Radius <= 6; ++Radius)
		{
			for (int32 DX = -Radius; DX <= Radius; ++DX)
			{
				for (int32 DY = -Radius; DY <= Radius; ++DY)
				{
					if (FMath::Abs(DX) != Radius && FMath::Abs(DY) != Radius)
					{
						continue;
					}
					if (IsCellWalkable(Cell.X + DX, Cell.Y + DY))
					{
						return FIntPoint(Cell.X + DX, Cell.Y + DY);
					}
				}
			}
		}
		return Cell;
	};

	StartCell = FindNearestWalkable(StartCell);
	EndCell = FindNearestWalkable(EndCell);

	TArray<FIntPoint> Cells;
	if (!FindPathCells(StartCell, EndCell, Cells))
	{
		return false;
	}

	OutPath.Reset(Cells.Num());
	for (const FIntPoint& Cell : Cells)
	{
		OutPath.Add(CellToWorld(Cell.X, Cell.Y) + FVector(0.f, 0.f, 8.f));
	}
	OutPath.Add(FVector(To.X, To.Y, 8.f));
	return true;
}

FVector ATDLocationBuilder::GetRoomCentre(FName Function) const
{
	if (Definition)
	{
		for (const FTDRoomDef& Room : Definition->Rooms)
		{
			if (Room.Function == Function)
			{
				return FVector(Room.Centre.X, Room.Centre.Y, 10.f);
			}
		}
	}
	return FVector::ZeroVector;
}

FName ATDLocationBuilder::GetRoomFunctionAt(const FVector& Location) const
{
	if (Definition)
	{
		for (const FTDRoomDef& Room : Definition->Rooms)
		{
			const FVector2D Min = Room.Centre - Room.Size * 0.5f;
			const FVector2D Max = Room.Centre + Room.Size * 0.5f;
			if (Location.X >= Min.X && Location.X <= Max.X && Location.Y >= Min.Y && Location.Y <= Max.Y)
			{
				return Room.Function;
			}
		}
	}
	return NAME_None;
}

FName ATDLocationBuilder::GetRandomRoomFunction(FRandomStream& Stream) const
{
	if (!Definition || Definition->Rooms.Num() == 0)
	{
		return NAME_None;
	}
	return Definition->Rooms[Stream.RandRange(0, Definition->Rooms.Num() - 1)].Function;
}

FVector ATDLocationBuilder::GetRandomPointInRoomFunction(FName Function, FRandomStream& Stream) const
{
	if (!Definition)
	{
		return FVector::ZeroVector;
	}

	TArray<const FTDRoomDef*> Matches;
	for (const FTDRoomDef& Room : Definition->Rooms)
	{
		if (Function == NAME_None || Room.Function == Function)
		{
			Matches.Add(&Room);
		}
	}

	if (Matches.Num() == 0)
	{
		return FVector::ZeroVector;
	}

	const FTDRoomDef* Room = Matches[Stream.RandRange(0, Matches.Num() - 1)];
	for (int32 Attempt = 0; Attempt < 24; ++Attempt)
	{
		const FVector2D Candidate(
			Room->Centre.X + Stream.FRandRange(-Room->Size.X * 0.35f, Room->Size.X * 0.35f),
			Room->Centre.Y + Stream.FRandRange(-Room->Size.Y * 0.35f, Room->Size.Y * 0.35f));
		if (IsWalkableLocation(FVector(Candidate.X, Candidate.Y, 0.f)))
		{
			return FVector(Candidate.X, Candidate.Y, 10.f);
		}
	}
	return FVector(Room->Centre.X, Room->Centre.Y, 10.f);
}

FTransform ATDLocationBuilder::GetPlayerSpawnTransform(int32 PlayerIndex) const
{
	if (!Definition)
	{
		return FTransform::Identity;
	}
	FTransform Spawn = FTDLocations::GetSpawnTransform(*Definition, PlayerIndex);
	Spawn.AddToTranslation(GetActorLocation());
	return Spawn;
}

FVector ATDLocationBuilder::GetEntitySpawnLocation(FRandomStream& Stream) const
{
	return GetRandomPointInRoomFunction(NAME_None, Stream);
}
