#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TillDieTypes.h"
#include "TillDieInteractable.h"
#include "TillDieWorldObjects.generated.h"

class ATDCharacter;
class ATDRoomLight;

/**
 * Building electricity (spec section 21). Owns power state, outages and the
 * breaker. Lights query it every time their visible state is recalculated.
 */
UCLASS()
class TILLDIE_API ATDPowerSystem : public AActor
{
	GENERATED_BODY()

public:
	ATDPowerSystem();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void RegisterLight(ATDRoomLight* Light);
	void UnregisterLight(ATDRoomLight* Light);

	/** Server only. bRequireReset forces a manual breaker reset instead of auto-restore. */
	void SetPowerOn(bool bOn, bool bRequireReset = false);
	void TriggerOutage(float DurationSeconds);
	void TripBreaker();

	bool IsPowerOn() const { return bPowerOn; }
	bool IsBreakerTripped() const { return bBreakerTripped; }
	float GetOutageTimeLeft() const;

	UFUNCTION() void OnRep_Power();
	void BroadcastStateChanged();

	DECLARE_MULTICAST_DELEGATE_OneParam(FTDPowerChanged, bool /*bOn*/);
	FTDPowerChanged OnPowerChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 CircuitCount = 3;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(ReplicatedUsing = OnRep_Power) bool bPowerOn = true;
	UPROPERTY(ReplicatedUsing = OnRep_Power) bool bBreakerTripped = false;
	UPROPERTY() TArray<TObjectPtr<ATDRoomLight>> Lights;

	FTimerHandle RestoreTimer;
	double OutageEndsAt = 0.0;
};

/** One room light with a local switch state plus a global power dependency. */
UCLASS()
class TILLDIE_API ATDRoomLight : public AActor
{
	GENERATED_BODY()

public:
	ATDRoomLight();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitLight(FName InRoomId, ATDPowerSystem* InPower, FLinearColor InColour, float InIntensity);
	void SetSwitchOn(bool bNewOn, bool bFlicker = false);
	void EntityFlicker(float DurationSeconds);
	void SetLightEnabledByEntity(bool bEnabled);
	bool IsSwitchOn() const { return bSwitchOn; }
	bool IsEmitting() const;
	FName GetRoomId() const { return RoomId; }

	UFUNCTION() void OnRep_StateChanged();

protected:
	virtual void BeginPlay() override;
	void RecalculateTarget();

	UPROPERTY() TObjectPtr<UPointLightComponent> LightComponent;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BulbMesh;
	UPROPERTY() TObjectPtr<ATDPowerSystem> Power;

	UPROPERTY(ReplicatedUsing = OnRep_StateChanged) bool bSwitchOn = true;
	/** Entity-forced darkness (hunts, manifestations). Overrides the switch. */
	UPROPERTY(ReplicatedUsing = OnRep_StateChanged) bool bEntityDisabled = false;
	UPROPERTY(ReplicatedUsing = OnRep_StateChanged) bool bFlickering = false;

	UPROPERTY(EditAnywhere) FName RoomId = NAME_None;
	UPROPERTY(EditAnywhere) float BaseIntensity = 3.5f;
	FLinearColor LightColour = FLinearColor(1.f, 0.86f, 0.68f);

	float FlickerTimeLeft = 0.f;
	float CurrentIntensity = 0.f;
	float TargetIntensity = 0.f;
	float FlickerClock = 0.f;
};

/** A hinged door that players and the entity can open, close, lock and slam. */
UCLASS()
class TILLDIE_API ATDDoor : public AActor, public ITillDieInteractable
{
	GENERATED_BODY()

public:
	ATDDoor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FText GetInteractionPrompt(const ATDCharacter* Interactor) const override;
	virtual void Interact(ATDCharacter* Interactor) override;
	virtual bool CanInteract(const ATDCharacter* Interactor) const override;

	void SetOpen(bool bNewOpen, bool bByEntity = false);
	void SetLocked(bool bNewLocked);
	void Slam();
	bool IsOpen() const { return bOpen; }

	UFUNCTION() void OnRep_Open();

protected:
	UPROPERTY() TObjectPtr<USceneComponent> Hinge;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Slab;

	UPROPERTY(ReplicatedUsing = OnRep_Open) bool bOpen = false;
	UPROPERTY(Replicated) bool bLocked = false;
	UPROPERTY(ReplicatedUsing = OnRep_Open) bool bIsExterior = false;

	float ClosedYaw = 0.f;
	float OpenYaw = 88.f;
};

/** Wall switch. Drives one room light. */
UCLASS()
class TILLDIE_API ATDLightSwitch : public AActor, public ITillDieInteractable
{
	GENERATED_BODY()

public:
	ATDLightSwitch();

	virtual FText GetInteractionPrompt(const ATDCharacter* Interactor) const override;
	virtual void Interact(ATDCharacter* Interactor) override;

	void SetRoomLight(ATDRoomLight* InLight) { RoomLight = InLight; }

protected:
	UPROPERTY() TObjectPtr<ATDRoomLight> RoomLight;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> PlateMesh;
};

/** Physics prop the entity (or a panicking player) can knock over and throw. */
UCLASS()
class TILLDIE_API ATDProp : public AActor, public ITillDieInteractable
{
	GENERATED_BODY()

public:
	ATDProp();

	virtual FText GetInteractionPrompt(const ATDCharacter* Interactor) const override;
	virtual void Interact(ATDCharacter* Interactor) override;

	void ThrowFrom(FVector Origin, float Strength);
	void Nudge(FVector Direction, float Strength);

protected:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> MeshComponent;
};

/** Wardrobe / bed / locker. One player at a time, entity can search it. */
UCLASS()
class TILLDIE_API ATDHidingSpot : public AActor, public ITillDieInteractable
{
	GENERATED_BODY()

public:
	ATDHidingSpot();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText GetInteractionPrompt(const ATDCharacter* Interactor) const override;
	virtual void Interact(ATDCharacter* Interactor) override;
	virtual bool CanInteract(const ATDCharacter* Interactor) const override;

	bool TryOccupy(ATDCharacter* Character);
	void Release(ATDCharacter* Character);
	bool IsOccupied() const { return bOccupied; }
	ATDCharacter* GetOccupant() const { return Occupant.Get(); }
	FVector GetHideLocation() const;

protected:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ShellMesh;
	UPROPERTY(Replicated) bool bOccupied = false;
	TWeakObjectPtr<ATDCharacter> Occupant;
};

/** Main breaker panel. Restores power after a trip. */
UCLASS()
class TILLDIE_API ATDBreakerPanel : public AActor, public ITillDieInteractable
{
	GENERATED_BODY()

public:
	ATDBreakerPanel();

	virtual FText GetInteractionPrompt(const ATDCharacter* Interactor) const override;
	virtual bool CanInteract(const ATDCharacter* Interactor) const override;
	virtual void Interact(ATDCharacter* Interactor) override;
	virtual float GetHoldDuration() const override { return 1.5f; }

	void SetPowerSystem(ATDPowerSystem* InPower) { Power = InPower; }

protected:
	UPROPERTY() TObjectPtr<ATDPowerSystem> Power;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BoxMesh;
};

/** The way out. Interacting books extraction for the whole team. */
UCLASS()
class TILLDIE_API ATDExitVan : public AActor, public ITillDieInteractable
{
	GENERATED_BODY()

public:
	ATDExitVan();

	virtual FText GetInteractionPrompt(const ATDCharacter* Interactor) const override;
	virtual void Interact(ATDCharacter* Interactor) override;

protected:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BodyMesh;
};

/** Recharges carried equipment batteries. Always safe. */
UCLASS()
class TILLDIE_API ATDChargingStation : public AActor, public ITillDieInteractable
{
	GENERATED_BODY()

public:
	ATDChargingStation();

	virtual FText GetInteractionPrompt(const ATDCharacter* Interactor) const override;
	virtual void Interact(ATDCharacter* Interactor) override;

protected:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BodyMesh;
};
