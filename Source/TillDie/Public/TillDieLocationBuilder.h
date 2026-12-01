#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TillDieTypes.h"
#include "TillDieLocationBuilder.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class ATDPowerSystem;
class ATDExitVan;
class ATDChargingStation;

/**
 * Builds one investigation location at runtime from the authored room layout.
 * Geometry is deterministic from (LocationIndex, Seed) and is rebuilt locally on
 * every machine; only gameplay actors (doors, lights, props, breaker, van) are
 * spawned by the server and replicated.
 *
 * Also owns the navigation grid the entity walks on. This avoids a NavMesh
 * dependency and keeps pathfinding cheap on mobile.
 */
UCLASS()
class TILLDIE_API ATDLocationBuilder : public AActor
{
	GENERATED_BODY()

public:
	ATDLocationBuilder();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: choose layout + build everything (geometry and gameplay actors). */
	void BuildServer(uint8 InLocationIndex, int32 InSeed);
	/** Camera/entity spawn points derived from the authored location. */
	FTransform GetPlayerSpawnTransform(int32 PlayerIndex) const;
	FVector GetEntitySpawnLocation(FRandomStream& Stream) const;

	// ------------------------------------------------------------------- nav
	bool FindPath(const FVector& From, const FVector& To, TArray<FVector>& OutPath) const;
	bool IsWalkableLocation(const FVector& Location) const;
	FVector GetRandomPointInRoomFunction(FName Function, FRandomStream& Stream) const;
	FVector GetRoomCentre(FName Function) const;
	FName GetRandomRoomFunction(FRandomStream& Stream) const;
	FName GetRoomFunctionAt(const FVector& Location) const;
	const TArray<FTDRoomDef>& GetRooms() const;

	const FTDLocationDef* GetDefinition() const { return Definition; }
	ATDPowerSystem* GetPowerSystem() const { return PowerSystem; }
	/** Spawns UV residue markers in one room (used after the entity picks its lair). */
	void SpawnResidueForRoom(FName RoomFunction, int32 Count);
	ATDExitVan* GetExitVan() const { return ExitVan; }

	UFUNCTION() void OnRep_Location();

protected:
	void BuildGeometry();
	void BuildGameplayActors(FRandomStream& Stream);
	void BuildNavGrid();
	void ClearGeometry();

	void AddBox(UInstancedStaticMeshComponent* Component, const FVector& Centre, const FVector& Size, float YawDegrees);
	void AddWallWithOpenings(const FVector2D& Start, const FVector2D& End, float Height, float Thickness, bool bHorizontalWall);
	void SpawnRoomContents(const FTDRoomDef& Room, FRandomStream& Stream);
	void DetermineDoorOrientation(const FVector2D& Position, float& OutYaw, bool& bOutVerticalWall) const;

	UPROPERTY(ReplicatedUsing = OnRep_Location) uint8 LocationIndex = 0;
	UPROPERTY(Replicated) int32 Seed = 0;
	UPROPERTY(Replicated) bool bGeometryReady = false;

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> FloorInstances;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> WallInstances;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CeilingInstances;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PropInstances;
	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WallMaterial;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FloorMaterial;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CeilingMaterial;

	UPROPERTY() TObjectPtr<ATDPowerSystem> PowerSystem;
	UPROPERTY() TObjectPtr<ATDExitVan> ExitVan;
	UPROPERTY() TObjectPtr<ATDChargingStation> ChargingStation;

	const FTDLocationDef* Definition = nullptr;
	bool bBuiltGeometry = false;
	bool bBuiltGameplay = false;

	// Navigation grid (server only).
	FVector2D NavOrigin = FVector2D::ZeroVector;
	float NavCellSize = 100.f;
	int32 NavWidth = 0;
	int32 NavHeight = 0;
	TArray<uint8> NavWalkable;

	int32 WorldToCellX(float X) const { return FMath::FloorToInt((X - NavOrigin.X) / NavCellSize); }
	int32 WorldToCellY(float Y) const { return FMath::FloorToInt((Y - NavOrigin.Y) / NavCellSize); }
	FVector CellToWorld(int32 X, int32 Y) const;
	bool IsCellWalkable(int32 X, int32 Y) const;
	bool FindPathCells(const FIntPoint& Start, const FIntPoint& End, TArray<FIntPoint>& OutCells) const;
};
