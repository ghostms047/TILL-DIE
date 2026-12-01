#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TillDieTypes.h"
#include "TillDieCharacter.generated.h"

class UCameraComponent;
class USpotLightComponent;
class UTDSanityComponent;
class ATDEquipmentActor;
class ATDHidingSpot;
class ITillDieInteractable;

/**
 * First-person investigator. The server owns movement validation, equipment,
 * sanity, hiding and death; clients receive replicated state and send requests.
 */
UCLASS()
class TILLDIE_API ATDCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATDCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PossessedBy(AController* NewController) override;

	// ------------------------------------------------------------------ state
	bool IsAlive() const { return bAlive; }
	bool IsHiding() const { return bIsHiding; }
	bool IsSprinting() const { return bSprinting; }
	bool IsFlashlightOn() const { return bFlashlightOn; }
	float GetSanity() const { return Sanity; }
	float GetSanityMax() const { return SanityMax; }
	float GetSanityNormalized() const { return SanityMax > 0.f ? Sanity / SanityMax : 0.f; }
	float GetDistortion() const;
	bool IsLocalPlayer() const;

	UCameraComponent* GetCameraComponent() const { return Camera; }
	ATDEquipmentActor* GetEquipmentActor() const { return EquipmentActor; }
	ETDEquipment GetCurrentEquipment() const { return CurrentEquipment; }
	const TArray<ETDEquipment>& GetInventory() const { return Inventory; }
	UTDSanityComponent* GetSanityComponent() const { return SanityComponent; }
	float GetFlashlightPower() const { return FlashlightPower; }
	float GetFlashlightRange() const { return FlashlightRange; }

	/** Called by the entity / hazards. Server only; handles death and spectating. */
	void Kill(ATDCharacter* Killer, const FText& Reason);
	/** Server: replicated sanity update, called by the sanity component. */
	void SetSanityForReplication(float InSanity, float InMax);
	/** Server: restores a character to a clean state for a new mission/lobby. */
	void ResetForMission();

	// -------------------------------------------------------------- equipment
	UFUNCTION(Server, Reliable) void ServerEquipItem(ETDEquipment Item);
	UFUNCTION(Server, Reliable) void ServerDropEquipment();
	UFUNCTION(Server, Reliable) void ServerCycleEquipment(int32 Direction);
	UFUNCTION(Server, Reliable) void ServerUseEquipment();
	UFUNCTION(Server, Reliable) void ServerStopUseEquipment();
	UFUNCTION(Server, Reliable) void ServerToggleFlashlight();

	void GrantLoadout(const TArray<ETDEquipment>& InLoadout);
	void RechargeEquipment();
	void CollectEquipment(ATDEquipmentActor* Actor);
	void ApplyFlashlightTier(ETDEquipment Item, int32 Tier);
	void OnEquipmentDestroyed(ATDEquipmentActor* Actor);

	// ------------------------------------------------------------ interaction
	UFUNCTION(Server, Reliable) void ServerInteract();
	UFUNCTION(Server, Reliable) void ServerCancelInteract();
	AActor* FindLookAtActor(float MaxDistance = 340.f) const;
	FText GetInteractionPrompt() const;
	ITillDieInteractable* GetLookAtInteractable(float MaxDistance = 340.f) const;

	// ----------------------------------------------------------------- hiding
	void EnterHiding(ATDHidingSpot* Spot);
	void ExitHiding();
	/** Entity visibility check: hidden players cannot be targeted. */
	bool CanBeTargeted() const { return bAlive && !bIsHiding; }

	// ---------------------------------------------------------------- movement
	void MoveForward(float Value);
	void MoveRight(float Value);
	void NextEquipment();
	void PrevEquipment();
	void StartSprint();
	void StopSprint();
	void ToggleCrouch();

	UFUNCTION(Server, Reliable) void ServerSetSprinting(bool bNewSprinting);
	UFUNCTION(Server, Reliable) void ServerSetCrouching(bool bNewCrouching);

	UPROPERTY(ReplicatedUsing = OnRep_Hiding) bool bIsHiding = false;
	UPROPERTY(Replicated) TObjectPtr<ATDHidingSpot> HidingSpot;

	UFUNCTION() void OnRep_Hiding();
	UFUNCTION() void OnRep_Alive();
	UFUNCTION() void OnRep_Equipment();
	UFUNCTION() void OnRep_Flashlight();

protected:
	void UpdateSprintSpeed();
	void SpawnHeldEquipment(ETDEquipment Item, int32 Tier);
	void DestroyHeldEquipment();

	UPROPERTY(VisibleAnywhere, Category = "Camera") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, Category = "Camera") TObjectPtr<USpotLightComponent> FlashlightBeam;
	UPROPERTY(VisibleAnywhere, Category = "Sanity") TObjectPtr<UTDSanityComponent> SanityComponent;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment) ETDEquipment CurrentEquipment = ETDEquipment::None;
	UPROPERTY(ReplicatedUsing = OnRep_Equipment) TArray<ETDEquipment> Inventory;
	UPROPERTY(ReplicatedUsing = OnRep_Equipment) TObjectPtr<ATDEquipmentActor> EquipmentActor;

	UPROPERTY(Replicated) float Sanity = 100.f;
	UPROPERTY(Replicated) float SanityMax = 100.f;
	UPROPERTY(ReplicatedUsing = OnRep_Alive) bool bAlive = true;
	UPROPERTY(ReplicatedUsing = OnRep_Flashlight) bool bFlashlightOn = true;
	UPROPERTY(Replicated) bool bSprinting = false;
	UPROPERTY(Replicated) float FlashlightPower = 1.f;
	UPROPERTY(Replicated) float FlashlightRange = 320.f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement") float WalkSpeed = 265.f;
	UPROPERTY(EditDefaultsOnly, Category = "Movement") float SprintSpeed = 440.f;
	UPROPERTY(EditDefaultsOnly, Category = "Movement") float CrouchSpeed = 135.f;

	FTimerHandle InteractionTimer;
};
