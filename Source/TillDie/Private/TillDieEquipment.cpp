#include "TillDieEquipment.h"
#include "TillDie.h"
#include "TillDieCharacter.h"
#include "TillDieGameMode.h"
#include "TillDieGameState.h"
#include "TillDieGameInstance.h"
#include "TillDieEntity.h"
#include "TillDieStrings.h"
#include "TillDieRegistry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	UStaticMesh* Cube()
	{
		static UStaticMesh* Mesh = nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); }
		return Mesh;
	}

	UStaticMesh* Sphere()
	{
		static UStaticMesh* Mesh = nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")); }
		return Mesh;
	}

	UStaticMesh* Cylinder()
	{
		static UStaticMesh* Mesh = nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); }
		return Mesh;
	}

	UStaticMesh* Cone()
	{
		static UStaticMesh* Mesh = nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone")); }
		return Mesh;
	}

	ATDEntity* FindEntityInWorld(const UWorld* World)
	{
		if (!World)
		{
			return nullptr;
		}
		if (const ATDGameState* GameState = World->GetGameState<ATDGameState>())
		{
			return GameState->GetEntity();
		}
		return nullptr;
	}

}

// ---------------------------------------------------------------------------
// ATDEquipmentActor
// ---------------------------------------------------------------------------

ATDEquipmentActor::ATDEquipmentActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	PrimaryActorTick.bStartWithTickEnabled = true;
	bReplicates = true;
	SetReplicateMovement(false);
	SetNetUpdateFrequency(8.f);

	DeviceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Device"));
	RootComponent = DeviceMesh;
	DeviceMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DeviceMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	DeviceMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	DeviceMesh->SetCastShadow(false);
}

void ATDEquipmentActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipmentActor, EquipmentId);
	DOREPLIFETIME(ATDEquipmentActor, Tier);
	DOREPLIFETIME(ATDEquipmentActor, Battery);
	DOREPLIFETIME(ATDEquipmentActor, bActive);
	DOREPLIFETIME(ATDEquipmentActor, bPlaced);
}

void ATDEquipmentActor::BeginPlay()
{
	Super::BeginPlay();
	if (DeviceMesh && DeviceMesh->GetStaticMesh() == nullptr)
	{
		DeviceMesh->SetStaticMesh(Cube());
	}
}

void ATDEquipmentActor::InitEquipment(ETDEquipment InId, int32 InTier, ATDCharacter* InOwner)
{
	EquipmentId = InId;
	Tier = FMath::Max(1, InTier);
	OwningCharacter = InOwner;
	Battery = 100.f;
}

void ATDEquipmentActor::OnEquipped()
{
	bActive = true;
	DetectionAccumulator = 0.f;
}

void ATDEquipmentActor::OnUnequipped()
{
	bActive = false;
}

ATDEntity* ATDEquipmentActor::GetEntity() const
{
	return FindEntityInWorld(GetWorld());
}

float ATDEquipmentActor::GetEvidenceClarity() const
{
	if (const ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		return GameMode->GetDifficulty().EvidenceClarity;
	}
	return 1.f;
}

void ATDEquipmentActor::AddEvidence(ETDEvidence Evidence, ATDCharacter* Source)
{
	if (HasAuthority() && Evidence != ETDEvidence::None)
	{
		if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
		{
			GameMode->ServerRecordEvidence(Evidence, Source ? Source : GetOwnerCharacter());
		}
	}
}

void ATDEquipmentActor::NotifyObjective(ETDObjectiveType Type, FName Param)
{
	if (HasAuthority())
	{
		if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
		{
			GameMode->NotifyObjective(Type, Param, GetOwnerCharacter());
		}
	}
}

void ATDEquipmentActor::ConsumeBattery(float DeltaSeconds)
{
	if (Battery <= 0.f)
	{
		return;
	}

	Battery = FMath::Clamp(Battery - DrainPerSecond * DeltaSeconds, 0.f, 100.f);
	if (Battery <= 0.f)
	{
		bActive = false;
		if (ATDCharacter* Character = GetOwnerCharacter())
		{
			if (Character->IsLocallyControlled())
			{
				if (UTDGameInstance* GameInstance = Character->GetWorld() ? Character->GetWorld()->GetGameInstance<UTDGameInstance>() : nullptr)
				{
					GameInstance->ToastKey(TEXT("EQ_BATTERY_DEAD"));
				}
			}
		}
	}
}

void ATDEquipmentActor::RechargeBattery()
{
	Battery = 100.f;
	bActive = true;
}

void ATDEquipmentActor::ServerUse(ATDCharacter* User)
{
	if (!HasAuthority())
	{
		return;
	}
	bActive = !bActive;
}

void ATDEquipmentActor::ServerStopUse(ATDCharacter* User)
{
	// Default: nothing to stop; devices override when they have hold behaviour.
}

FText ATDEquipmentActor::GetInteractionPrompt(const ATDCharacter* Interactor) const
{
	return FTDStrings::Get(TEXT("EQ_TAKE"));
}

bool ATDEquipmentActor::CanInteract(const ATDCharacter* Interactor) const
{
	return bPlaced;
}

void ATDEquipmentActor::Interact(ATDCharacter* Interactor)
{
	if (!HasAuthority() || !bPlaced)
	{
		return;
	}

	if (ATDCharacter* Character = Interactor ? Interactor : GetOwnerCharacter())
	{
		Character->CollectEquipment(this);
	}
}

void ATDEquipmentActor::PlaceInWorld(ATDCharacter* Placer)
{
	if (!HasAuthority())
	{
		return;
	}

	OnUnequipped();
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

	FVector Target = GetActorLocation();
	if (Placer && Placer->GetCameraComponent())
	{
		const FVector Start = Placer->GetCameraComponent()->GetComponentLocation();
		const FVector End = Start + Placer->GetCameraComponent()->GetForwardVector() * 220.f;
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(TDPlaceTrace), false, Placer);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
		{
			Target = Hit.ImpactPoint;
		}
		else
		{
			Target = End;
		}
	}

	// Front of the device faces back toward the placer.
	const FRotator Facing = Placer ? FRotator(0.f, Placer->GetActorRotation().Yaw + 180.f, 0.f) : GetActorRotation();

	// Snap to a nearby tripod if one exists.
	float ExtraHeight = 0.f;
	for (TActorIterator<ATDEquipment_Tripod> It(GetWorld()); It; ++It)
	{
		if (*It == this)
		{
			continue;
		}
		if (FVector::Dist2D(It->GetActorLocation(), Target) < 260.f)
		{
			Target = It->GetActorLocation();
			ExtraHeight = 125.f;
			break;
		}
	}

	Target.Z += ExtraHeight;
	SetActorLocation(Target, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorRotation(Facing);

	bPlaced = true;
	bActive = true;
	SetNetUpdateFrequency(2.f);
}

void ATDEquipmentActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (DeviceMesh)
	{
		const float HealthAlpha = FMath::Clamp(Battery / 100.f, 0.f, 1.f);
		DeviceMesh->SetVectorParameterValueOnMaterials(TEXT("Color"),
			FVector(0.06f, 0.06f, 0.07f) + FVector(0.15f, 0.15f, 0.12f) * HealthAlpha);
	}

	if (!HasAuthority())
	{
		return;
	}

	if (!bActive)
	{
		return;
	}

	ConsumeBattery(DeltaSeconds);
}

FString ATDEquipmentActor::GetReadoutText() const
{
	return FString();
}

// ---------------------------------------------------------------------------
// EMF
// ---------------------------------------------------------------------------

ATDEquipment_EMF::ATDEquipment_EMF()
{
	DeviceMesh->SetStaticMesh(Cube());
	DeviceMesh->SetRelativeScale3D(FVector(0.16f, 0.1f, 0.26f));
	DrainPerSecond = 0.12f;

	Needle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Needle"));
	Needle->SetupAttachment(DeviceMesh);
	Needle->SetStaticMesh(Cube());
	Needle->SetRelativeScale3D(FVector(0.1f, 0.6f, 0.05f));
	Needle->SetRelativeLocation(FVector(0.f, -60.f, 30.f));
	Needle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATDEquipment_EMF::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipment_EMF, Level);
}

void ATDEquipment_EMF::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || !bActive)
	{
		return;
	}

	const ATDEntity* Entity = GetEntity();
	if (!Entity)
	{
		Level = 0;
		return;
	}

	const float Distance = FVector::Dist(Entity->GetActorLocation(), GetActorLocation());
	const float Raw = Entity->GetEMFStrength(); // 0..5 authored by the entity
	const float Falloff = FMath::Clamp(1.f - (Distance / 900.f), 0.f, 1.f);
	const float Clarity = GetEvidenceClarity();
	const float Value = Raw * Falloff * Clarity;

	Level = FMath::Clamp(FMath::RoundToInt(Value), 0, 5);
	if (Level >= 5)
	{
		AddEvidence(ETDEvidence::Electromagnetic, GetOwnerCharacter());
		NotifyObjective(ETDObjectiveType::DetectActivity);
	}
}

FString ATDEquipment_EMF::GetReadoutText() const
{
	return FString::Printf(TEXT("EMF  %d / 5"), Level);
}

// ---------------------------------------------------------------------------
// Thermometer
// ---------------------------------------------------------------------------

ATDEquipment_Thermometer::ATDEquipment_Thermometer()
{
	DeviceMesh->SetStaticMesh(Cube());
	DeviceMesh->SetRelativeScale3D(FVector(0.12f, 0.05f, 0.24f));
	DrainPerSecond = 0.06f;

	Screen = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Screen"));
	Screen->SetupAttachment(DeviceMesh);
	Screen->SetStaticMesh(Cube());
	Screen->SetRelativeScale3D(FVector(0.8f, 0.15f, 0.4f));
	Screen->SetRelativeLocation(FVector(0.f, -60.f, 20.f));
	Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATDEquipment_Thermometer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipment_Thermometer, Temperature);
}

void ATDEquipment_Thermometer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || !bActive)
	{
		return;
	}

	const ATDEntity* Entity = GetEntity();
	const float Base = 21.5f;
	float Value = Base;

	if (Entity)
	{
		Value = Entity->GetTemperatureAt(GetActorLocation());
	}

	// Small sensor noise scaled by tier: higher tiers are steadier.
	const float Noise = FMath::FRandRange(-0.35f, 0.35f) / FMath::Max(1, Tier);
	Temperature = FMath::FInterpTo(Temperature, Value + Noise, DeltaSeconds, 2.5f);

	if (Temperature < 3.f)
	{
		AddEvidence(ETDEvidence::Freezing, GetOwnerCharacter());
		NotifyObjective(ETDObjectiveType::RecordTemperature);
	}
}

FString ATDEquipment_Thermometer::GetReadoutText() const
{
	return FString::Printf(TEXT("%.1f °C"), Temperature);
}

// ---------------------------------------------------------------------------
// UV
// ---------------------------------------------------------------------------

ATDEquipment_UV::ATDEquipment_UV()
{
	DeviceMesh->SetStaticMesh(Cylinder());
	DeviceMesh->SetRelativeScale3D(FVector(0.07f, 0.07f, 0.26f));
	DeviceMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	DrainPerSecond = 0.35f;

	UVBeam = CreateDefaultSubobject<USpotLightComponent>(TEXT("UVBeam"));
	UVBeam->SetupAttachment(DeviceMesh);
	UVBeam->SetRelativeLocation(FVector(0.f, 30.f, 0.f));
	UVBeam->SetIntensity(0.9f);
	UVBeam->SetAttenuationRadius(600.f);
	UVBeam->SetInnerConeAngle(10.f);
	UVBeam->SetOuterConeAngle(28.f);
	UVBeam->SetLightColor(FLinearColor(0.55f, 0.2f, 1.f));
	UVBeam->SetCastShadows(false);
	UVBeam->SetVisibility(false);
}

void ATDEquipment_UV::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipment_UV, bActiveUV);
}

void ATDEquipment_UV::OnEquipped()
{
	Super::OnEquipped();
	bActive = false;
	bActiveUV = false;
}

void ATDEquipment_UV::ServerUse(ATDCharacter* User)
{
	if (!HasAuthority())
	{
		return;
	}
	bActiveUV = !bActiveUV;
	bActive = bActiveUV && Battery > 0.f;
}

void ATDEquipment_UV::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (UVBeam)
	{
		UVBeam->SetVisibility(bActiveUV && Battery > 0.f);
	}

	if (!HasAuthority() || !bActiveUV || Battery <= 0.f)
	{
		return;
	}

	const ATDCharacter* Owner = GetOwnerCharacter();
	const FVector Forward = Owner && Owner->GetCameraComponent() ? Owner->GetCameraComponent()->GetForwardVector() : GetActorForwardVector();

	for (TActorIterator<ATDUVTrace> It(GetWorld()); It; ++It)
	{
		if (It->IsRevealed())
		{
			continue;
		}
		const FVector ToTrace = It->GetActorLocation() - GetActorLocation();
		const float Distance = ToTrace.Size();
		if (Distance > 650.f)
		{
			continue;
		}
		if (FVector::DotProduct(Forward, ToTrace.GetSafeNormal()) < 0.55f)
		{
			continue;
		}

		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(TDUVTrace), false, this);
		Params.AddIgnoredActor(Owner);
		const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), It->GetActorLocation(), ECC_Visibility, Params);
		if (bBlocked && Hit.GetActor() != &*It)
		{
			continue;
		}

		It->Reveal();
		AddEvidence(ETDEvidence::UVResidue, GetOwnerCharacter());
	}
}

FString ATDEquipment_UV::GetReadoutText() const
{
	return bActiveUV ? TEXT("UV: ON") : TEXT("UV: OFF");
}

// ---------------------------------------------------------------------------
// UV trace
// ---------------------------------------------------------------------------

ATDUVTrace::ATDUVTrace()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	RootComponent = Marker;
	Marker->SetStaticMesh(Sphere());
	Marker->SetRelativeScale3D(FVector(0.22f, 0.22f, 0.05f));
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetVisibility(false);
	Marker->SetCastShadow(false);
}

void ATDUVTrace::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDUVTrace, bRevealed);
	DOREPLIFETIME(ATDUVTrace, TraceKind);
}

void ATDUVTrace::Reveal()
{
	if (HasAuthority())
	{
		bRevealed = true;
		OnRep_Revealed();
	}
}

void ATDUVTrace::SetTraceKind(int32 InKind)
{
	TraceKind = InKind;
}

void ATDUVTrace::OnRep_Revealed()
{
	if (Marker)
	{
		Marker->SetVisibility(bRevealed);
		if (bRevealed)
		{
			Marker->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.6f, 0.25f, 1.f));
		}
	}
}

// ---------------------------------------------------------------------------
// Spirit box
// ---------------------------------------------------------------------------

ATDEquipment_SpiritBox::ATDEquipment_SpiritBox()
{
	DeviceMesh->SetStaticMesh(Cube());
	DeviceMesh->SetRelativeScale3D(FVector(0.16f, 0.08f, 0.12f));
	DrainPerSecond = 0.4f;
}

void ATDEquipment_SpiritBox::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipment_SpiritBox, ResponseText);
	DOREPLIFETIME(ATDEquipment_SpiritBox, ResponseTimeLeft);
}

void ATDEquipment_SpiritBox::ServerUse(ATDCharacter* User)
{
	if (!HasAuthority())
	{
		return;
	}

	bActive = !bActive;
	if (!bActive)
	{
		ResponseText.Reset();
		return;
	}

	AskQuestion(User);
}

void ATDEquipment_SpiritBox::AskQuestion(ATDCharacter* User)
{
	const ATDEntity* Entity = GetEntity();
	const ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr;
	const float Clarity = GetEvidenceClarity();

	static const TCHAR* Neutral[] = { TEXT("...static..."), TEXT("..."), TEXT("no answer"), TEXT("hiss") };
	static const TCHAR* Answers[] = { TEXT("here"), TEXT("leave"), TEXT("cold"), TEXT("under"), TEXT("listen"), TEXT("not alone"), TEXT("behind") };
	static const TCHAR* Lying[] = { TEXT("kitchen"), TEXT("upstairs"), TEXT("nobody here"), TEXT("you are alone") };

	// Baseline static, always useful for atmosphere.
	ResponseText = Neutral[FMath::RandRange(0, 3)];
	ResponseTimeLeft = 6.f;

	if (!Entity || !User)
	{
		return;
	}

	const float Distance = FVector::Dist(Entity->GetActorLocation(), GetActorLocation());
	if (Distance > 900.f)
	{
		return;
	}

	const bool bSpeaks = Entity->GetDefinition().Evidence.Contains(ETDEvidence::VoiceResponse);
	const float SanityDistortion = 1.f - FMath::Clamp(User->GetSanityNormalized(), 0.f, 1.f);

	// Low composure produces believable but false answers.
	if (!bSpeaks)
	{
		if (FMath::FRand() < 0.35f + SanityDistortion * 0.4f)
		{
			ResponseText = Lying[FMath::RandRange(0, 3)];
		}
		return;
	}

	if (FMath::FRand() < 0.45f * Clarity + 0.25f)
	{
		ResponseText = Answers[FMath::RandRange(0, 6)];
		AddEvidence(ETDEvidence::VoiceResponse, User);
		NotifyObjective(ETDObjectiveType::TriggerInteraction);
		if (ATDEntity* MutableEntity = const_cast<ATDEntity*>(Entity))
		{
			MutableEntity->OnProvoked(User);
		}
	}
	else if (SanityDistortion > 0.5f)
	{
		ResponseText = Lying[FMath::RandRange(0, 3)];
	}
}

void ATDEquipment_SpiritBox::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}

	if (!bActive)
	{
		ResponseTimeLeft = 0.f;
		return;
	}

	if (ResponseTimeLeft > 0.f)
	{
		ResponseTimeLeft = FMath::Max(0.f, ResponseTimeLeft - DeltaSeconds);
	}

	DetectionAccumulator += DeltaSeconds;
	if (DetectionAccumulator >= 4.f)
	{
		DetectionAccumulator = 0.f;
		AskQuestion(GetOwnerCharacter());
	}
}

FString ATDEquipment_SpiritBox::GetReadoutText() const
{
	return bActive ? TEXT("ECHO BOX  •  LISTENING") : TEXT("ECHO BOX  •  OFF");
}

// ---------------------------------------------------------------------------
// Notebook
// ---------------------------------------------------------------------------

ATDEquipment_Notebook::ATDEquipment_Notebook()
{
	DeviceMesh->SetStaticMesh(Cube());
	DeviceMesh->SetRelativeScale3D(FVector(0.24f, 0.18f, 0.03f));
	DrainPerSecond = 0.f;
}

void ATDEquipment_Notebook::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipment_Notebook, WrittenText);
	DOREPLIFETIME(ATDEquipment_Notebook, Scribbles);
}

void ATDEquipment_Notebook::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || !bPlaced)
	{
		return;
	}

	const ATDEntity* Entity = GetEntity();
	if (!Entity)
	{
		return;
	}

	const float Distance = FVector::Dist(Entity->GetActorLocation(), GetActorLocation());
	if (Distance > 700.f)
	{
		return;
	}

	// Writing only happens when nobody is looking at the book.
	if (const ATDCharacter* Owner = GetOwnerCharacter())
	{
		if (Owner->FindLookAtActor(900.f) == this)
		{
			return;
		}
	}

	DetectionAccumulator += DeltaSeconds;
	if (DetectionAccumulator < 7.f)
	{
		return;
	}
	DetectionAccumulator = 0.f;

	if (FMath::FRand() > 0.35f * GetEvidenceClarity())
	{
		return;
	}

	static const TCHAR* Lines[] =
	{
		TEXT("GET OUT"),
		TEXT("I WAS HERE FIRST"),
		TEXT("DON'T OPEN THE LAST DOOR"),
		TEXT("SHE IS STILL UPSTAIRS"),
		TEXT("COUNT THE KNOCKS"),
		TEXT("YOU BROUGHT TOO FEW LIGHTS")
	};

	Scribbles++;
	const TCHAR* NewLine = Lines[FMath::RandRange(0, 5)];
	WrittenText = WrittenText.IsEmpty() ? FString(NewLine) : WrittenText + TEXT("  /  ") + NewLine;

	AddEvidence(ETDEvidence::SpectralWriting, GetOwnerCharacter());
}

FString ATDEquipment_Notebook::GetReadoutText() const
{
	return bPlaced ? FString::Printf(TEXT("NOTES: %d"), Scribbles) : TEXT("PLACE THE NOTEBOOK (DROP)");
}

// ---------------------------------------------------------------------------
// Photo camera
// ---------------------------------------------------------------------------

ATDEquipment_PhotoCamera::ATDEquipment_PhotoCamera()
{
	DeviceMesh->SetStaticMesh(Cube());
	DeviceMesh->SetRelativeScale3D(FVector(0.18f, 0.12f, 0.14f));
	DrainPerSecond = 0.f;
}

void ATDEquipment_PhotoCamera::OnEquipped()
{
	Super::OnEquipped();
	bFlashReady = true;
}

void ATDEquipment_PhotoCamera::ServerUse(ATDCharacter* User)
{
	if (!HasAuthority() || !User || !bFlashReady || Battery < 3.f)
	{
		return;
	}

	bFlashReady = false;
	Battery = FMath::Max(0.f, Battery - 3.f);
	PhotosTaken++;

	const ATDEntity* Entity = GetEntity();
	if (!Entity)
	{
		return;
	}

	const FVector CameraLocation = User->GetCameraComponent() ? User->GetCameraComponent()->GetComponentLocation() : User->GetActorLocation();
	const FVector Forward = User->GetCameraComponent() ? User->GetCameraComponent()->GetForwardVector() : User->GetActorForwardVector();
	const FVector ToEntity = Entity->GetActorLocation() - CameraLocation;
	const float Distance = ToEntity.Size();

	const float MinimumDot = Entity->IsManifested() ? 0.5f : 0.9f;
	if (Distance < 2400.f && FVector::DotProduct(Forward, ToEntity.GetSafeNormal()) > MinimumDot)
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(TDPhotoTrace), false, User);
		const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, CameraLocation, Entity->GetActorLocation(), ECC_Visibility, Params);
		if (!bBlocked && Entity->IsManifested())
		{
			AddEvidence(ETDEvidence::Apparition, User);
			NotifyObjective(ETDObjectiveType::PhotographEvent);
			if (ATDEntity* MutableEntity = const_cast<ATDEntity*>(Entity))
			{
				MutableEntity->OnPhotographed(User);
			}
		}
	}

	if (UWorld* World = GetWorld())
	{
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(FlashCooldown, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			bFlashReady = true;
		}), 3.f, false);
	}
}

FString ATDEquipment_PhotoCamera::GetReadoutText() const
{
	return FString::Printf(TEXT("PHOTOS  %d%s"), PhotosTaken, bFlashReady ? TEXT("") : TEXT("  •  charging"));
}

// ---------------------------------------------------------------------------
// Video camera
// ---------------------------------------------------------------------------

ATDEquipment_VideoCamera::ATDEquipment_VideoCamera()
{
	DeviceMesh->SetStaticMesh(Cube());
	DeviceMesh->SetRelativeScale3D(FVector(0.22f, 0.16f, 0.18f));
	DetailMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lens"));
	DetailMesh->SetupAttachment(DeviceMesh);
	DetailMesh->SetStaticMesh(Cylinder());
	DetailMesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.35f));
	DetailMesh->SetRelativeLocation(FVector(-30.f, 0.f, 0.f));
	DetailMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	DetailMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DrainPerSecond = 0.25f;
}

void ATDEquipment_VideoCamera::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipment_VideoCamera, bNightVision);
	DOREPLIFETIME(ATDEquipment_VideoCamera, bPowered);
	DOREPLIFETIME(ATDEquipment_VideoCamera, Sightings);
}

void ATDEquipment_VideoCamera::ToggleNightVision()
{
	if (HasAuthority())
	{
		bNightVision = !bNightVision;
	}
}

void ATDEquipment_VideoCamera::ServerUse(ATDCharacter* User)
{
	if (!HasAuthority())
	{
		return;
	}
	ToggleNightVision();
}

void ATDEquipment_VideoCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		return;
	}

	bPowered = Battery > 1.f;
	if (!bActive || !bPowered || !bPlaced)
	{
		return;
	}

	const ATDEntity* Entity = GetEntity();
	if (!Entity)
	{
		return;
	}

	const FVector ToEntity = Entity->GetActorLocation() - GetActorLocation();
	const float Distance = ToEntity.Size();
	if (Distance > 1800.f)
	{
		return;
	}

	const FVector Forward = GetActorForwardVector();
	if (FVector::DotProduct(Forward, ToEntity.GetSafeNormal()) < 0.72f)
	{
		return;
	}

	DetectionAccumulator += DeltaSeconds;
	if (DetectionAccumulator < 4.f)
	{
		return;
	}
	DetectionAccumulator = 0.f;

	Sightings++;
	if (Entity->IsManifested())
	{
		AddEvidence(ETDEvidence::Apparition, GetOwnerCharacter());
	}
}

FString ATDEquipment_VideoCamera::GetReadoutText() const
{
	if (!bPlaced)
	{
		return TEXT("DROP TO MOUNT");
	}
	return FString::Printf(TEXT("%s  •  SIGHTINGS %d"), bPowered ? (bNightVision ? TEXT("IR") : TEXT("VIS")) : TEXT("DEAD"), Sightings);
}

UTextureRenderTarget2D* ATDEquipment_VideoCamera::GetMonitorFeed() const
{
	return bMonitoringLocal ? RenderTarget : nullptr;
}

void ATDEquipment_VideoCamera::SetMonitoringLocal(bool bMonitor)
{
	bMonitoringLocal = bMonitor;

	if (!bMonitor)
	{
		if (SceneCapture)
		{
			SceneCapture->SetComponentTickEnabled(false);
			SceneCapture->bCaptureEveryFrame = false;
		}
		return;
	}

	if (!RenderTarget)
	{
		RenderTarget = NewObject<UTextureRenderTarget2D>(this);
		RenderTarget->RenderTargetFormat = RTF_RGBA8;
		RenderTarget->InitAutoFormat(256, 144);
		RenderTarget->ClearColor = FLinearColor::Black;
		RenderTarget->UpdateResourceImmediate(true);
	}

	if (!SceneCapture)
	{
		SceneCapture = NewObject<USceneCaptureComponent2D>(this, TEXT("MonitorCapture"));
		SceneCapture->SetupAttachment(DeviceMesh);
		SceneCapture->RegisterComponent();
		SceneCapture->TextureTarget = RenderTarget;
		SceneCapture->CaptureSource = SCS_FinalColorLDR;
		SceneCapture->bCaptureEveryFrame = true;
		SceneCapture->bCaptureOnMovement = false;
		SceneCapture->FOVAngle = 80.f;
		SceneCapture->PostProcessSettings.bOverride_AutoExposureBias = true;
		SceneCapture->PostProcessSettings.AutoExposureBias = bNightVision ? 7.f : 1.f;
		SceneCapture->PostProcessSettings.bOverride_VignetteIntensity = true;
		SceneCapture->PostProcessSettings.VignetteIntensity = 0.6f;
	}

	SceneCapture->SetComponentTickEnabled(true);
	SceneCapture->bCaptureEveryFrame = true;
}

// ---------------------------------------------------------------------------
// Motion sensor
// ---------------------------------------------------------------------------

ATDEquipment_MotionSensor::ATDEquipment_MotionSensor()
{
	DeviceMesh->SetStaticMesh(Cylinder());
	DeviceMesh->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.16f));
	DrainPerSecond = 0.08f;
}

void ATDEquipment_MotionSensor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipment_MotionSensor, bTripped);
	DOREPLIFETIME(ATDEquipment_MotionSensor, Trips);
	DOREPLIFETIME(ATDEquipment_MotionSensor, TripTimeLeft);
}

void ATDEquipment_MotionSensor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || !bPlaced || Battery <= 0.f)
	{
		return;
	}

	if (TripTimeLeft > 0.f)
	{
		TripTimeLeft = FMath::Max(0.f, TripTimeLeft - DeltaSeconds);
		bTripped = TripTimeLeft > 0.f;
	}

	const ATDEntity* Entity = GetEntity();
	if (!Entity)
	{
		return;
	}

	const ETDEntityState State = Entity->GetEntityState();
	const bool bEntityMobile = State == ETDEntityState::Roaming || State == ETDEntityState::Interacting
		|| State == ETDEntityState::Manifesting || State == ETDEntityState::Hunting;

	if (bEntityMobile && FVector::Dist2D(Entity->GetActorLocation(), GetActorLocation()) < 480.f)
	{
		if (!bTripped)
		{
			Trips++;
			bTripped = true;
			TripTimeLeft = 3.f;
			AddEvidence(ETDEvidence::MotionAnomaly, GetOwnerCharacter());
		}
	}
	else if (!bTripped)
	{
		// Players crossing the beam are reported but never count as evidence.
		if (const ATDCharacter* Owner = GetOwnerCharacter())
		{
			if (FVector::Dist2D(Owner->GetActorLocation(), GetActorLocation()) < 480.f)
			{
				bTripped = true;
				TripTimeLeft = 1.5f;
			}
		}
	}
}

FString ATDEquipment_MotionSensor::GetReadoutText() const
{
	if (!bPlaced) { return TEXT("DROP TO MOUNT"); }
	return bTripped ? FString::Printf(TEXT("MOTION DETECTED  (%d)"), Trips) : FString::Printf(TEXT("CLEAR  (%d)"), Trips);
}

// ---------------------------------------------------------------------------
// Sound sensor
// ---------------------------------------------------------------------------

ATDEquipment_SoundSensor::ATDEquipment_SoundSensor()
{
	DeviceMesh->SetStaticMesh(Sphere());
	DeviceMesh->SetRelativeScale3D(FVector(0.16f, 0.16f, 0.16f));
	DrainPerSecond = 0.07f;
}

void ATDEquipment_SoundSensor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipment_SoundSensor, PeakDecibels);
	DOREPLIFETIME(ATDEquipment_SoundSensor, bTriggered);
	DOREPLIFETIME(ATDEquipment_SoundSensor, TriggerTimeLeft);
}

void ATDEquipment_SoundSensor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || !bPlaced || Battery <= 0.f)
	{
		return;
	}

	if (TriggerTimeLeft > 0.f)
	{
		TriggerTimeLeft = FMath::Max(0.f, TriggerTimeLeft - DeltaSeconds);
		bTriggered = TriggerTimeLeft > 0.f;
	}

	const ATDEntity* Entity = GetEntity();
	if (!Entity)
	{
		return;
	}

	const ETDEntityState State = Entity->GetEntityState();
	const bool bNoisy = State == ETDEntityState::Interacting || State == ETDEntityState::Manifesting || State == ETDEntityState::Hunting;

	if (bNoisy && FVector::Dist(Entity->GetActorLocation(), GetActorLocation()) < 1000.f)
	{
		if (!bTriggered)
		{
			PeakDecibels = FMath::FRandRange(62.f, 91.f);
			bTriggered = true;
			TriggerTimeLeft = 3.f;
			AddEvidence(ETDEvidence::Disturbance, GetOwnerCharacter());
		}
	}
}

FString ATDEquipment_SoundSensor::GetReadoutText() const
{
	if (!bPlaced) { return TEXT("DROP TO MOUNT"); }
	return bTriggered ? FString::Printf(TEXT("%.0f dB  •  ALERT"), PeakDecibels) : TEXT("QUIET");
}

// ---------------------------------------------------------------------------
// Flashlight
// ---------------------------------------------------------------------------

ATDEquipment_Flashlight::ATDEquipment_Flashlight()
{
	DeviceMesh->SetStaticMesh(Cylinder());
	DeviceMesh->SetRelativeScale3D(FVector(0.08f, 0.08f, 0.24f));
	DeviceMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	DrainPerSecond = 0.2f;

	Lens = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lens"));
	Lens->SetupAttachment(DeviceMesh);
	Lens->SetStaticMesh(Cylinder());
	Lens->SetRelativeScale3D(FVector(1.1f, 1.1f, 0.12f));
	Lens->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	Lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Lens->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(1.f, 0.95f, 0.8f));
}

void ATDEquipment_Flashlight::OnEquipped()
{
	Super::OnEquipped();
	if (ATDCharacter* Character = GetOwnerCharacter())
	{
		Character->ApplyFlashlightTier(EquipmentId, Tier);
	}
}

void ATDEquipment_Flashlight::ServerUse(ATDCharacter* User)
{
	if (HasAuthority() && User)
	{
		User->ServerToggleFlashlight();
	}
}

FString ATDEquipment_Flashlight::GetReadoutText() const
{
	return FString::Printf(TEXT("BATTERY  %.0f%%"), Battery);
}

// ---------------------------------------------------------------------------
// Tripod
// ---------------------------------------------------------------------------

ATDEquipment_Tripod::ATDEquipment_Tripod()
{
	DeviceMesh->SetStaticMesh(Cylinder());
	DeviceMesh->SetRelativeScale3D(FVector(0.06f, 0.06f, 1.2f));
	DrainPerSecond = 0.f;

	Top = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Top"));
	Top->SetupAttachment(DeviceMesh);
	Top->SetStaticMesh(Cube());
	Top->SetRelativeScale3D(FVector(2.2f, 2.2f, 0.06f));
	Top->SetRelativeLocation(FVector(0.f, 0.f, 55.f));
	Top->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATDEquipment_Tripod::PlaceInWorld(ATDCharacter* Placer)
{
	Super::PlaceInWorld(Placer);
	// The tripod itself is the anchor; cameras snap to it in PlaceInWorld.
}

// ---------------------------------------------------------------------------
// Ward charm
// ---------------------------------------------------------------------------

ATDEquipment_WardCharm::ATDEquipment_WardCharm()
{
	DeviceMesh->SetStaticMesh(Sphere());
	DeviceMesh->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.12f));
	DrainPerSecond = 0.f;

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(DeviceMesh);
	Glow->SetIntensity(0.4f);
	Glow->SetAttenuationRadius(180.f);
	Glow->SetLightColor(FLinearColor(0.4f, 0.7f, 1.f));
	Glow->SetCastShadows(false);
}

void ATDEquipment_WardCharm::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEquipment_WardCharm, CooldownLeft);
}

void ATDEquipment_WardCharm::OnEquipped()
{
	Super::OnEquipped();
}

void ATDEquipment_WardCharm::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority() && CooldownLeft > 0.f)
	{
		CooldownLeft = FMath::Max(0.f, CooldownLeft - DeltaSeconds);
	}

	if (Glow)
	{
		const float Pulse = 0.25f + FMath::Abs(FMath::Sin(GetWorld() ? GetWorld()->GetTimeSeconds() * 3.f : 0.f)) * 0.35f;
		Glow->SetIntensity(CooldownLeft > 0.f ? Pulse : 0.15f);
	}
}

void ATDEquipment_WardCharm::ServerUse(ATDCharacter* User)
{
	if (!HasAuthority() || !User || CooldownLeft > 0.f || Battery < 20.f)
	{
		return;
	}

	CooldownLeft = 75.f;
	Battery = FMath::Max(0.f, Battery - 20.f);

	if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		GameMode->ActivateWard(GetActorLocation(), 650.f, 40.f);
	}
	NotifyObjective(ETDObjectiveType::CleanseRoom);
}

FString ATDEquipment_WardCharm::GetReadoutText() const
{
	return CooldownLeft > 0.f ? FString::Printf(TEXT("RECHARGING  %.0fs"), CooldownLeft) : TEXT("WARD READY");
}

// ---------------------------------------------------------------------------
// Factory
// ---------------------------------------------------------------------------

TSubclassOf<ATDEquipmentActor> TDEquipmentFactory::ClassFor(ETDEquipment Id)
{
	switch (Id)
	{
	case ETDEquipment::EMFReader: return ATDEquipment_EMF::StaticClass();
	case ETDEquipment::Thermometer: return ATDEquipment_Thermometer::StaticClass();
	case ETDEquipment::UVLight: return ATDEquipment_UV::StaticClass();
	case ETDEquipment::SpiritBox: return ATDEquipment_SpiritBox::StaticClass();
	case ETDEquipment::WritingBook: return ATDEquipment_Notebook::StaticClass();
	case ETDEquipment::PhotoCamera: return ATDEquipment_PhotoCamera::StaticClass();
	case ETDEquipment::VideoCamera: return ATDEquipment_VideoCamera::StaticClass();
	case ETDEquipment::MotionSensor: return ATDEquipment_MotionSensor::StaticClass();
	case ETDEquipment::SoundSensor: return ATDEquipment_SoundSensor::StaticClass();
	case ETDEquipment::Flashlight: return ATDEquipment_Flashlight::StaticClass();
	case ETDEquipment::StrongFlashlight: return ATDEquipment_Flashlight::StaticClass();
	case ETDEquipment::Tripod: return ATDEquipment_Tripod::StaticClass();
	case ETDEquipment::WardCharm: return ATDEquipment_WardCharm::StaticClass();
	default: return nullptr;
	}
}

ATDEquipmentActor* TDEquipmentFactory::Spawn(UWorld* World, ETDEquipment Id, int32 Tier, ATDCharacter* Owner)
{
	if (!World)
	{
		return nullptr;
	}

	TSubclassOf<ATDEquipmentActor> Class = ClassFor(Id);
	if (!Class)
	{
		return nullptr;
	}

	const FTransform SpawnTransform = Owner ? FTransform(Owner->GetActorRotation(), Owner->GetActorLocation()) : FTransform::Identity;
	ATDEquipmentActor* Actor = World->SpawnActorDeferred<ATDEquipmentActor>(
		Class, SpawnTransform, Owner, Owner ? Cast<APawn>(Owner) : nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	if (!Actor)
	{
		return nullptr;
	}

	Actor->InitEquipment(Id, Tier, Owner);
	Actor->FinishSpawning(SpawnTransform);
	return Actor;
}
