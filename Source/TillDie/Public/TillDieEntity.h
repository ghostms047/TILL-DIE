#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TillDieTypes.h"
#include "TillDieEntity.generated.h"

class ATDCharacter;
class ATDLocationBuilder;
class ATDGameMode;
class ATDGameState;
class UCapsuleComponent;
class UStaticMeshComponent;
class UPointLightComponent;

/**
 * The paranormal entity. A server-driven state machine with custom grid
 * pathfinding (no NavMesh asset), environmental interaction, manifestations and
 * hunts. Clients receive state and position; all decisions stay on the server.
 */
UCLASS()
class TILLDIE_API ATDEntity : public APawn
{
	GENERATED_BODY()

public:
	ATDEntity();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitializeEntity(FName InEntityId, ATDLocationBuilder* InBuilder, int32 InSeed, ETDDifficulty InDifficulty);

	const FTDEntityDefinition& GetDefinition() const;
	FName GetEntityId() const { return EntityId; }
	ETDEntityState GetEntityState() const { return EntityState; }
	bool IsManifested() const { return bManifested; }
	bool IsHunting() const;

	/** Equipment sensors read these on the server. */
	float GetEMFStrength() const;
	float GetTemperatureAt(const FVector& Location) const;

	void OnPhotographed(ATDCharacter* Photographer);
	void OnProvoked(ATDCharacter* Provoker);
	void ForceHunt(float DurationBonus = 0.f);

	FName GetFavouriteRoomFunction() const;
	FVector GetFavouriteRoomCentre() const;

	UFUNCTION() void OnRep_State();
	UFUNCTION() void OnRep_Manifested();

protected:
	void SetState(ETDEntityState NewState);
	void TickStateMachine(float DeltaSeconds);
	void TickMovement(float DeltaSeconds);
	void TickHuntTrigger(float DeltaSeconds);

	void BeginHunt(bool bWithWarning, float DurationBonus = 0.f);
	void EndHunt();
	void StartManifestation(float Duration);
	void EndManifestation();

	ATDCharacter* FindNearestCharacter(bool bAllowHidden, float MaxDistance = MAX_flt) const;
	bool CanSee(const AActor* Target) const;
	bool IsTargetProtected(const ATDCharacter* Target) const;
	float GetAverageAliveSanity() const;
	FVector PickRoamTarget();
	void RepathTo(const FVector& Destination);
	void PerformRoomInteraction();
	void ApplyLightsFlicker(float Duration);
	void ApplyOutage(float Duration);
	void PlayCue(FName Cue, FVector Location);
	void Subtitle(const TCHAR* Key);
	void TryKillTarget(ATDCharacter* Target);
	void AdjustActivity(float Delta);

	ATDGameMode* GetTDGameMode() const;
	ATDGameState* GetTDGameState() const;

	UPROPERTY() TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HeadMesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> AuraLight;

	UPROPERTY(ReplicatedUsing = OnRep_State) ETDEntityState EntityState = ETDEntityState::Dormant;
	UPROPERTY(ReplicatedUsing = OnRep_Manifested) bool bManifested = false;
	UPROPERTY(Replicated) FName EntityId;
	UPROPERTY(Replicated) float Activity = 0.f;
	UPROPERTY(Replicated) float HuntTimeLeft = 0.f;

	UPROPERTY() TObjectPtr<ATDLocationBuilder> Builder;
	const FTDEntityDefinition* Definition = nullptr;

	// Server-side state.
	ETDDifficulty Difficulty = ETDDifficulty::Standard;
	FRandomStream Stream;
	TArray<FVector> PathPoints;
	int32 PathIndex = 0;
	FVector CurrentTarget = FVector::ZeroVector;
	float StateTimer = 0.f;
	float RepathTimer = 0.f;
	float HuntTriggerTimer = 0.f;
	float InteractionTimer = 0.f;
	float ManifestTimeLeft = 0.f;
	float HuntDuration = 22.f;
	float HuntSpeed = 330.f;
	bool bHuntWarningActive = false;
};
