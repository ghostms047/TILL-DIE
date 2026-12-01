#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TillDieTypes.h"
#include "TillDieInteractable.h"
#include "TillDieEquipment.generated.h"

class ATDCharacter;
class UStaticMeshComponent;
class USpotLightComponent;
class UPointLightComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class ATDEntity;

/**
 * Base class for every field device. The server owns detection and batteries;
 * clients receive replicated readouts for the HUD. Placed devices stay in the
 * world and can be picked up again.
 */
UCLASS(Abstract)
class TILLDIE_API ATDEquipmentActor : public AActor, public ITillDieInteractable
{
	GENERATED_BODY()

public:
	ATDEquipmentActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitEquipment(ETDEquipment InId, int32 InTier, ATDCharacter* InOwner);

	virtual void OnEquipped();
	virtual void OnUnequipped();

	virtual FVector GetHoldOffset() const { return FVector(36.f, 15.f, -15.f); }
	virtual FRotator GetHoldRotation() const { return FRotator::ZeroRotator; }

	virtual bool CanBePlaced() const { return false; }
	virtual void PlaceInWorld(ATDCharacter* Placer);
	virtual void ServerUse(ATDCharacter* User);
	virtual void ServerStopUse(ATDCharacter* User);

	void RechargeBattery();
	float GetBatteryPercent() const { return Battery; }
	bool IsDeviceActive() const { return bActive; }
	bool IsPlacedInWorld() const { return bPlaced; }

	virtual FString GetReadoutText() const { return FString(); }
	/** Optional secondary line, e.g. spirit box answer. */
	virtual FString GetReadoutSubtext() const { return FString(); }

	ETDEquipment GetEquipmentId() const { return EquipmentId; }
	int32 GetTier() const { return Tier; }
	ATDCharacter* GetOwnerCharacter() const { return OwningCharacter.Get(); }

	// ITillDieInteractable
	virtual FText GetInteractionPrompt(const ATDCharacter* Interactor) const override;
	virtual bool CanInteract(const ATDCharacter* Interactor) const override;
	virtual void Interact(ATDCharacter* Interactor) override;

	UPROPERTY(EditAnywhere, Category = "Battery") float DrainPerSecond = 0.18f;

protected:
	ATDEntity* GetEntity() const;
	void ConsumeBattery(float DeltaSeconds);
	void AddEvidence(ETDEvidence Evidence, ATDCharacter* Source);
	void NotifyObjective(ETDObjectiveType Type, FName Param = NAME_None);
	float GetEvidenceClarity() const;

	UPROPERTY() TObjectPtr<UStaticMeshComponent> DeviceMesh;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> DetailMesh;

	UPROPERTY(Replicated) ETDEquipment EquipmentId = ETDEquipment::None;
	UPROPERTY(Replicated) int32 Tier = 1;
	UPROPERTY(Replicated) float Battery = 100.f;
	UPROPERTY(Replicated) bool bActive = false;
	UPROPERTY(Replicated) bool bPlaced = false;

	TWeakObjectPtr<ATDCharacter> OwningCharacter;
	float DetectionAccumulator = 0.f;
};

/** Reads an EMF level from 0 to 5. Level 5 near the source is evidence. */
UCLASS()
class TILLDIE_API ATDEquipment_EMF : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_EMF();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetReadoutText() const override;
	virtual FVector GetHoldOffset() const override { return FVector(34.f, 14.f, -12.f); }

	int32 GetLevel() const { return Level; }

protected:
	UPROPERTY(Replicated) int32 Level = 0;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Needle;
};

/** Room temperature scale. Below 3°C near the entity is evidence. */
UCLASS()
class TILLDIE_API ATDEquipment_Thermometer : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_Thermometer();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetReadoutText() const override;
	virtual FVector GetHoldOffset() const override { return FVector(32.f, 12.f, -14.f); }

	float GetTemperature() const { return Temperature; }

protected:
	UPROPERTY(Replicated) float Temperature = 21.f;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Screen;
};

/** UV torch which reveals residue left in the entity's favourite room. */
UCLASS()
class TILLDIE_API ATDEquipment_UV : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_UV();

	virtual void OnEquipped() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void ServerUse(ATDCharacter* User) override;
	virtual FString GetReadoutText() const override;
	virtual FVector GetHoldOffset() const override { return FVector(30.f, 16.f, -18.f); }

	bool IsUVAiming() const { return bActive; }

protected:
	UPROPERTY(Replicated) bool bActiveUV = false;
	UPROPERTY() TObjectPtr<USpotLightComponent> UVBeam;
};

/** A UV-visible trace. Hidden until a UV light sweeps over it. */
UCLASS()
class TILLDIE_API ATDUVTrace : public AActor
{
	GENERATED_BODY()

public:
	ATDUVTrace();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	bool IsRevealed() const { return bRevealed; }
	void Reveal();
	void SetTraceKind(int32 InKind);

protected:
	UFUNCTION() void OnRep_Revealed();

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Marker;
	UPROPERTY(Replicated) bool bRevealed = false;
	UPROPERTY(Replicated) int32 TraceKind = 0;
};

/** Sweeps radio bands and returns short answers. Only certain entities reply. */
UCLASS()
class TILLDIE_API ATDEquipment_SpiritBox : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_SpiritBox();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void ServerUse(ATDCharacter* User) override;
	virtual FString GetReadoutText() const override;
	virtual FString GetReadoutSubtext() const override { return ResponseText; }
	virtual FVector GetHoldOffset() const override { return FVector(34.f, 18.f, -20.f); }

	bool IsListening() const { return bActive; }

protected:
	void AskQuestion(ATDCharacter* User);

	UPROPERTY(Replicated) FString ResponseText;
	UPROPERTY(Replicated) float ResponseTimeLeft = 0.f;
	FTimerHandle ResponseTimer;
};

/** Placeable notebook. The entity may write in it when unobserved. */
UCLASS()
class TILLDIE_API ATDEquipment_Notebook : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_Notebook();

	virtual bool CanBePlaced() const override { return true; }
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetReadoutText() const override;
	virtual FString GetReadoutSubtext() const override { return WrittenText; }
	virtual FVector GetHoldOffset() const override { return FVector(36.f, 14.f, -22.f); }

protected:
	UPROPERTY(Replicated) FString WrittenText;
	UPROPERTY(Replicated) int32 Scribbles = 0;
};

/** Handheld camera. Photographs manifestations as evidence. */
UCLASS()
class TILLDIE_API ATDEquipment_PhotoCamera : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_PhotoCamera();

	virtual void OnEquipped() override;
	virtual void ServerUse(ATDCharacter* User) override;
	virtual FString GetReadoutText() const override;
	virtual FVector GetHoldOffset() const override { return FVector(32.f, 12.f, -10.f); }

protected:
	UPROPERTY(Replicated) int32 PhotosTaken = 0;
	UPROPERTY(Replicated) bool bFlashReady = true;
	FTimerHandle FlashCooldown;
};

/** Placeable night-vision camera with local remote monitoring. */
UCLASS()
class TILLDIE_API ATDEquipment_VideoCamera : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_VideoCamera();

	virtual bool CanBePlaced() const override { return true; }
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void ServerUse(ATDCharacter* User) override;
	virtual FString GetReadoutText() const override;
	virtual FVector GetHoldOffset() const override { return FVector(40.f, 10.f, -14.f); }

	/** Local-only remote feed. Returns null unless monitoring is on. */
	UTextureRenderTarget2D* GetMonitorFeed() const;
	void SetMonitoringLocal(bool bMonitor);
	bool IsMonitoring() const { return bMonitoringLocal; }
	void ToggleNightVision();
	bool IsNightVisionOn() const { return bNightVision; }

protected:
	UPROPERTY(Replicated) bool bNightVision = true;
	UPROPERTY(Replicated) bool bPowered = true;
	UPROPERTY(Replicated) int32 Sightings = 0;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> SceneCapture;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> RenderTarget;
	bool bMonitoringLocal = false;
};

/** Placeable motion sensor. Trips only count as evidence when the entity crosses. */
UCLASS()
class TILLDIE_API ATDEquipment_MotionSensor : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_MotionSensor();

	virtual bool CanBePlaced() const override { return true; }
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetReadoutText() const override;

protected:
	UPROPERTY(Replicated) bool bTripped = false;
	UPROPERTY(Replicated) int32 Trips = 0;
	UPROPERTY(Replicated) float TripTimeLeft = 0.f;
};

/** Placeable microphone. Detects knocks, whispers and thrown objects. */
UCLASS()
class TILLDIE_API ATDEquipment_SoundSensor : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_SoundSensor();

	virtual bool CanBePlaced() const override { return true; }
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FString GetReadoutText() const override;

protected:
	UPROPERTY(Replicated) float PeakDecibels = 0.f;
	UPROPERTY(Replicated) bool bTriggered = false;
	UPROPERTY(Replicated) float TriggerTimeLeft = 0.f;
};

/** Handheld flashlight viewmodel. Beam is owned by the character. */
UCLASS()
class TILLDIE_API ATDEquipment_Flashlight : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_Flashlight();

	virtual void OnEquipped() override;
	virtual void ServerUse(ATDCharacter* User) override;
	virtual FString GetReadoutText() const override;
	virtual FVector GetHoldOffset() const override { return FVector(30.f, 16.f, -18.f); }

protected:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Lens;
};

/** Placeable tripod. Elevates cameras and sensors placed near it. */
UCLASS()
class TILLDIE_API ATDEquipment_Tripod : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_Tripod();

	virtual bool CanBePlaced() const override { return true; }
	virtual void PlaceInWorld(ATDCharacter* Placer) override;

protected:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Top;
};

/** Burns cold, seals a room briefly, and drives the entity away. */
UCLASS()
class TILLDIE_API ATDEquipment_WardCharm : public ATDEquipmentActor
{
	GENERATED_BODY()

public:
	ATDEquipment_WardCharm();

	virtual void OnEquipped() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void ServerUse(ATDCharacter* User) override;
	virtual FString GetReadoutText() const override;
	virtual FVector GetHoldOffset() const override { return FVector(32.f, 14.f, -16.f); }

protected:
	UPROPERTY(Replicated) float CooldownLeft = 0.f;
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
};

/** Spawns the correct device class for an ID. Server only. */
namespace TDEquipmentFactory
{
	TILLDIE_API ATDEquipmentActor* Spawn(UWorld* World, ETDEquipment Id, int32 Tier, ATDCharacter* Owner);
	TILLDIE_API TSubclassOf<ATDEquipmentActor> ClassFor(ETDEquipment Id);
}
