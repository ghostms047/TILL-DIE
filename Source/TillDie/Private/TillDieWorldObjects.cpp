#include "TillDieWorldObjects.h"
#include "TillDie.h"
#include "TillDieStrings.h"
#include "TillDieCharacter.h"
#include "TillDieGameMode.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	UStaticMesh* LoadCubeMesh()
	{
		static UStaticMesh* Cached = nullptr;
		if (!Cached)
		{
			Cached = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		}
		return Cached;
	}

	FText Prompt(const TCHAR* Key)
	{
		return FTDStrings::Get(Key);
	}
}

// ---------------------------------------------------------------------------
// ATDPowerSystem
// ---------------------------------------------------------------------------

ATDPowerSystem::ATDPowerSystem()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(false);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ATDPowerSystem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDPowerSystem, bPowerOn);
	DOREPLIFETIME(ATDPowerSystem, bBreakerTripped);
}

void ATDPowerSystem::BeginPlay()
{
	Super::BeginPlay();

	// Lights register themselves during location build; seed the initial state.
	BroadcastStateChanged();
}

void ATDPowerSystem::RegisterLight(ATDRoomLight* Light)
{
	if (Light)
	{
		Lights.AddUnique(Light);
	}
}

void ATDPowerSystem::UnregisterLight(ATDRoomLight* Light)
{
	Lights.Remove(Light);
}

void ATDPowerSystem::SetPowerOn(bool bOn, bool bRequireReset)
{
	if (!HasAuthority())
	{
		return;
	}

	bPowerOn = bOn;
	bBreakerTripped = !bOn && bRequireReset;

	if (bOn)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(RestoreTimer);
		}
		OutageEndsAt = 0.0;
	}

	OnRep_Power();
	BroadcastStateChanged();
}

void ATDPowerSystem::TriggerOutage(float DurationSeconds)
{
	if (!HasAuthority())
	{
		return;
	}

	bPowerOn = false;
	bBreakerTripped = false;
	OutageEndsAt = FPlatformTime::Seconds() + DurationSeconds;

	OnRep_Power();
	BroadcastStateChanged();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(RestoreTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!bBreakerTripped)
			{
				SetPowerOn(true, false);
			}
		}), FMath::Max(1.f, DurationSeconds), false);
	}
}

void ATDPowerSystem::TripBreaker()
{
	SetPowerOn(false, true);
}

float ATDPowerSystem::GetOutageTimeLeft() const
{
	return static_cast<float>(FMath::Max(0.0, OutageEndsAt - FPlatformTime::Seconds()));
}

void ATDPowerSystem::OnRep_Power()
{
	BroadcastStateChanged();
}

void ATDPowerSystem::BroadcastStateChanged()
{
	for (ATDRoomLight* Light : Lights)
	{
		if (IsValid(Light))
		{
			Light->OnRep_StateChanged();
		}
	}
	OnPowerChanged.Broadcast(bPowerOn);
}

// ---------------------------------------------------------------------------
// ATDRoomLight
// ---------------------------------------------------------------------------

ATDRoomLight::ATDRoomLight()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickInterval = 0.0f;
	bReplicates = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BulbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bulb"));
	BulbMesh->SetupAttachment(Root);
	BulbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BulbMesh->SetCastShadow(false);
	BulbMesh->SetRelativeLocation(FVector(0.f, 0.f, 250.f));
	BulbMesh->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.12f));

	LightComponent = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	LightComponent->SetupAttachment(Root);
	LightComponent->SetMobility(EComponentMobility::Movable);
	LightComponent->SetRelativeLocation(FVector(0.f, 0.f, 245.f));
	LightComponent->SetAttenuationRadius(620.f);
	LightComponent->SetSourceRadius(8.f);
	LightComponent->SetIntensity(BaseIntensity);
	LightComponent->SetCastShadows(true);
	LightComponent->SetLightColor(LightColour);
	LightComponent->SetUseInverseSquaredFalloff(true);
}

void ATDRoomLight::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDRoomLight, bSwitchOn);
	DOREPLIFETIME(ATDRoomLight, bEntityDisabled);
	DOREPLIFETIME(ATDRoomLight, bFlickering);
}

void ATDRoomLight::BeginPlay()
{
	Super::BeginPlay();

	if (BulbMesh)
	{
		BulbMesh->SetStaticMesh(LoadCubeMesh());
	}

	CurrentIntensity = IsEmitting() ? BaseIntensity : 0.f;
	if (LightComponent)
	{
		LightComponent->SetIntensity(CurrentIntensity);
		LightComponent->SetLightColor(LightColour);
	}

	// Recalculate whenever building power changes.
	if (ATDPowerSystem* FoundPower = Cast<ATDPowerSystem>(UGameplayStatics::GetActorOfClass(this, ATDPowerSystem::StaticClass())))
	{
		Power = FoundPower;
	}
	if (Power.IsValid())
	{
		Power->RegisterLight(this);
		Power->OnPowerChanged.AddWeakLambda(this, [this](bool) { RecalculateTarget(); });
	}
}

void ATDRoomLight::InitLight(FName InRoomId, ATDPowerSystem* InPower, FLinearColor InColour, float InIntensity)
{
	RoomId = InRoomId;
	Power = InPower;
	LightColour = InColour;
	BaseIntensity = InIntensity;

	if (LightComponent)
	{
		LightComponent->SetLightColor(LightColour);
		LightComponent->SetIntensity(BaseIntensity);
	}
	if (Power.IsValid())
	{
		Power->RegisterLight(this);
	}
}

bool ATDRoomLight::IsEmitting() const
{
	const bool bPowered = Power.IsValid() ? Power->IsPowerOn() : true;
	return bSwitchOn && !bEntityDisabled && bPowered;
}

void ATDRoomLight::RecalculateTarget()
{
	TargetIntensity = IsEmitting() ? BaseIntensity : 0.f;
	if (!FMath::IsNearlyEqual(CurrentIntensity, TargetIntensity, 0.01f))
	{
		SetActorTickEnabled(true);
	}
}

void ATDRoomLight::SetSwitchOn(bool bNewOn, bool bFlicker)
{
	if (!HasAuthority())
	{
		return;
	}

	bSwitchOn = bNewOn;
	if (bFlicker && bNewOn)
	{
		EntityFlicker(1.6f);
	}
	OnRep_StateChanged();
}

void ATDRoomLight::SetLightEnabledByEntity(bool bEnabled)
{
	if (!HasAuthority())
	{
		return;
	}

	bEntityDisabled = !bEnabled;
	OnRep_StateChanged();
}

void ATDRoomLight::EntityFlicker(float DurationSeconds)
{
	if (!HasAuthority())
	{
		return;
	}

	bFlickering = true;
	FlickerTimeLeft = DurationSeconds;
	OnRep_StateChanged();

	if (UWorld* World = GetWorld())
	{
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (HasAuthority())
			{
				bFlickering = false;
				OnRep_StateChanged();
			}
		}), FMath::Max(0.25f, DurationSeconds), false);
	}
}

void ATDRoomLight::OnRep_StateChanged()
{
	FlickerClock = 0.f;
	RecalculateTarget();
	SetActorTickEnabled(true);
}

void ATDRoomLight::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!LightComponent)
	{
		SetActorTickEnabled(false);
		return;
	}

	float Desired = TargetIntensity;

	if (bFlickering)
	{
		FlickerClock += DeltaSeconds;
		FlickerTimeLeft -= DeltaSeconds;
		// Cheap pseudo-random flicker; two blended sine waves avoid a pattern.
		const float Noise = FMath::Sin(FlickerClock * 37.f) * 0.5f + FMath::Sin(FlickerClock * 61.f + 1.7f) * 0.5f;
		Desired = (Noise > -0.2f) ? BaseIntensity * FMath::Clamp(0.35f + Noise * 0.65f, 0.f, 1.f) : 0.f;

		if (FlickerTimeLeft <= 0.f)
		{
			bFlickering = false;
			FlickerClock = 0.f;
		}
	}

	CurrentIntensity = FMath::FInterpTo(CurrentIntensity, Desired, DeltaSeconds, 12.f);
	LightComponent->SetIntensity(CurrentIntensity);
	if (BulbMesh)
	{
		BulbMesh->SetVectorParameterValueOnMaterials(TEXT("Color"),
			FVector(LightColour.R, LightColour.G, LightColour.B) * FMath::Clamp(CurrentIntensity / FMath::Max(0.1f, BaseIntensity), 0.05f, 1.f));
	}

	if (!bFlickering && FMath::IsNearlyEqual(CurrentIntensity, TargetIntensity, 0.02f))
	{
		SetActorTickEnabled(false);
	}
}

// ---------------------------------------------------------------------------
// ATDDoor
// ---------------------------------------------------------------------------

ATDDoor::ATDDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	RootComponent = Hinge;

	Slab = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Slab"));
	Slab->SetupAttachment(Hinge);
	Slab->SetRelativeLocation(FVector(60.f, 0.f, 105.f));
	Slab->SetRelativeScale3D(FVector(1.18f, 0.07f, 2.08f));
	Slab->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Slab->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void ATDDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDDoor, bOpen);
	DOREPLIFETIME(ATDDoor, bLocked);
	DOREPLIFETIME(ATDDoor, bIsExterior);
}

void ATDDoor::BeginPlay()
{
	Super::BeginPlay();
	ClosedYaw = GetActorRotation().Yaw;
	OpenYaw = ClosedYaw + 88.f;

	if (bIsExterior)
	{
		ClosedYaw = GetActorRotation().Yaw;
	}
}

FText ATDDoor::GetInteractionPrompt(const ATDCharacter* Interactor) const
{
	if (bLocked)
	{
		return Prompt(TEXT("INT_LOCKED"));
	}
	return bOpen ? Prompt(TEXT("INT_CLOSE")) : Prompt(TEXT("INT_OPEN"));
}

bool ATDDoor::CanInteract(const ATDCharacter* Interactor) const
{
	return !bLocked;
}

void ATDDoor::Interact(ATDCharacter* Interactor)
{
	if (!HasAuthority() || bLocked)
	{
		return;
	}

	SetOpen(!bOpen);
}

void ATDDoor::SetOpen(bool bNewOpen, bool bByEntity)
{
	if (!HasAuthority())
	{
		return;
	}

	if (bNewOpen && bLocked && !bByEntity)
	{
		return;
	}

	bOpen = bNewOpen;
	OnRep_Open();
}

void ATDDoor::SetLocked(bool bNewLocked)
{
	if (HasAuthority())
	{
		bLocked = bNewLocked;
	}
}

void ATDDoor::Slam()
{
	if (!HasAuthority())
	{
		return;
	}
	SetOpen(false, true);
	// Audio is triggered locally by the OnRep so every client hears the slam.
}

void ATDDoor::OnRep_Open()
{
	// Smooth rotation on every machine; only the boolean crosses the wire.
	SetActorTickEnabled(true);
}

void ATDDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float TargetYaw = bOpen ? OpenYaw : ClosedYaw;
	FRotator Current = GetActorRotation();
	Current.Yaw = FMath::FInterpTo(Current.Yaw, TargetYaw, DeltaSeconds, 9.f);
	SetActorRotation(Current);

	if (FMath::IsNearlyEqual(Current.Yaw, TargetYaw, 0.35f))
	{
		Current.Yaw = TargetYaw;
		SetActorRotation(Current);
		SetActorTickEnabled(false);
	}
}

// ---------------------------------------------------------------------------
// ATDLightSwitch
// ---------------------------------------------------------------------------

ATDLightSwitch::ATDLightSwitch()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	PlateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
	PlateMesh->SetupAttachment(Root);
	PlateMesh->SetRelativeScale3D(FVector(0.12f, 0.02f, 0.2f));
	PlateMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PlateMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	PlateMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

FText ATDLightSwitch::GetInteractionPrompt(const ATDCharacter* Interactor) const
{
	const bool bOn = RoomLight.IsValid() && RoomLight->IsSwitchOn();
	return bOn ? Prompt(TEXT("INT_LIGHT_OFF")) : Prompt(TEXT("INT_LIGHT_ON"));
}

void ATDLightSwitch::Interact(ATDCharacter* Interactor)
{
	if (!HasAuthority() || !RoomLight.IsValid())
	{
		return;
	}
	RoomLight->SetSwitchOn(!RoomLight->IsSwitchOn(), true);
}

// ---------------------------------------------------------------------------
// ATDProp
// ---------------------------------------------------------------------------

ATDProp::ATDProp()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = MeshComponent;
	MeshComponent->SetStaticMesh(LoadCubeMesh());
	MeshComponent->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.4f));
	MeshComponent->SetSimulatePhysics(true);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MeshComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	MeshComponent->SetLinearDamping(0.6f);
	MeshComponent->SetAngularDamping(0.8f);
}

FText ATDProp::GetInteractionPrompt(const ATDCharacter* Interactor) const
{
	return Prompt(TEXT("INT_USE"));
}

void ATDProp::Interact(ATDCharacter* Interactor)
{
	if (!HasAuthority() || !MeshComponent)
	{
		return;
	}

	// A player can shove a prop out of the way (useful for finding traces).
	const FVector Direction = Interactor ? (GetActorLocation() - Interactor->GetActorLocation()).GetSafeNormal() : FVector::ForwardVector;
	Nudge(Direction, 22000.f);
}

void ATDProp::ThrowFrom(FVector Origin, float Strength)
{
	if (!HasAuthority() || !MeshComponent)
	{
		return;
	}

	FVector Direction = (GetActorLocation() - Origin).GetSafeNormal();
	Direction.Z = FMath::Max(0.25f, Direction.Z);
	MeshComponent->AddImpulse(Direction * Strength, NAME_None, true);
}

void ATDProp::Nudge(FVector Direction, float Strength)
{
	if (!HasAuthority() || !MeshComponent)
	{
		return;
	}
	MeshComponent->AddImpulse(Direction.GetSafeNormal() * Strength, NAME_None, true);
}

// ---------------------------------------------------------------------------
// ATDHidingSpot
// ---------------------------------------------------------------------------

ATDHidingSpot::ATDHidingSpot()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	ShellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shell"));
	ShellMesh->SetupAttachment(Root);
	ShellMesh->SetRelativeScale3D(FVector(1.1f, 0.65f, 2.05f));
	ShellMesh->SetRelativeLocation(FVector(0.f, 0.f, 102.5f));
	ShellMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ShellMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void ATDHidingSpot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDHidingSpot, bOccupied);
}

FText ATDHidingSpot::GetInteractionPrompt(const ATDCharacter* Interactor) const
{
	if (bOccupied && Occupant.Get() == Interactor)
	{
		return Prompt(TEXT("INT_LEAVE_HIDE"));
	}
	return Prompt(TEXT("INT_HIDE"));
}

bool ATDHidingSpot::CanInteract(const ATDCharacter* Interactor) const
{
	return !bOccupied || Occupant.Get() == Interactor;
}

void ATDHidingSpot::Interact(ATDCharacter* Interactor)
{
	if (!HasAuthority() || !Interactor)
	{
		return;
	}

	if (Occupant.Get() == Interactor)
	{
		Interactor->ExitHiding();
		return;
	}

	if (!bOccupied)
	{
		TryOccupy(Interactor);
	}
}

bool ATDHidingSpot::TryOccupy(ATDCharacter* Character)
{
	if (!HasAuthority() || !Character || bOccupied)
	{
		return false;
	}

	bOccupied = true;
	Occupant = Character;
	return true;
}

void ATDHidingSpot::Release(ATDCharacter* Character)
{
	if (!HasAuthority())
	{
		return;
	}
	if (!Character || Occupant.Get() == Character)
	{
		bOccupied = false;
		Occupant = nullptr;
	}
}

FVector ATDHidingSpot::GetHideLocation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, 20.f);
}

// ---------------------------------------------------------------------------
// ATDBreakerPanel
// ---------------------------------------------------------------------------

ATDBreakerPanel::ATDBreakerPanel()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BoxMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Box"));
	BoxMesh->SetupAttachment(Root);
	BoxMesh->SetRelativeScale3D(FVector(0.5f, 0.12f, 0.7f));
	BoxMesh->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	BoxMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}

FText ATDBreakerPanel::GetInteractionPrompt(const ATDCharacter* Interactor) const
{
	return Prompt(TEXT("INT_BREAKER"));
}

bool ATDBreakerPanel::CanInteract(const ATDCharacter* Interactor) const
{
	return Power.IsValid() && (!Power->IsPowerOn() || Power->IsBreakerTripped());
}

void ATDBreakerPanel::Interact(ATDCharacter* Interactor)
{
	if (!HasAuthority() || !Power.IsValid())
	{
		return;
	}

	Power->SetPowerOn(true, false);
	if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		GameMode->NotifyPowerRestored();
	}
}

// ---------------------------------------------------------------------------
// ATDExitVan
// ---------------------------------------------------------------------------

ATDExitVan::ATDExitVan()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = BodyMesh;
	BodyMesh->SetRelativeScale3D(FVector(5.2f, 2.2f, 2.4f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}

FText ATDExitVan::GetInteractionPrompt(const ATDCharacter* Interactor) const
{
	return Prompt(TEXT("INT_EXIT"));
}

void ATDExitVan::Interact(ATDCharacter* Interactor)
{
	if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		GameMode->RequestExtraction(Interactor);
	}
}

// ---------------------------------------------------------------------------
// ATDChargingStation
// ---------------------------------------------------------------------------

ATDChargingStation::ATDChargingStation()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = BodyMesh;
	BodyMesh->SetRelativeScale3D(FVector(0.6f, 0.5f, 0.9f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}

FText ATDChargingStation::GetInteractionPrompt(const ATDCharacter* Interactor) const
{
	return Prompt(TEXT("INT_USE"));
}

void ATDChargingStation::Interact(ATDCharacter* Interactor)
{
	if (HasAuthority() && Interactor)
	{
		Interactor->RechargeEquipment();
	}
}
