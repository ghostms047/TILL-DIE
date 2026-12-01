#include "TillDieCharacter.h"
#include "TillDie.h"
#include "TillDieEquipment.h"
#include "TillDieWorldObjects.h"
#include "TillDieStrings.h"
#include "TillDieRegistry.h"
#include "TillDiePlayerState.h"
#include "TillDiePlayerController.h"
#include "TillDieSanityComponent.h"
#include "TillDieGameInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

// TODO(art): the investigator is a capsule plus a first-person camera; the
// skeletal mesh slot is left empty and there are no animations. This is a
// deliberate code-only placeholder, not a finished character.
ATDCharacter::ATDCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(32.f, 88.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->MaxWalkSpeedCrouched = CrouchSpeed;
	Movement->BrakingDecelerationWalking = 1800.f;
	Movement->GroundFriction = 7.f;
	Movement->AirControl = 0.15f;
	Movement->NavAgentProps.bCanCrouch = true;
	Movement->CrouchedHalfHeight = 52.f;
	Movement->JumpZVelocity = 0.f; // no jumping: horror pacing and simpler netcode

	if (GetMesh())
	{
		// No skeletal body: first person only, keeps mobile draw calls low.
		GetMesh()->SetVisibility(false);
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(88.f);
	Camera->PostProcessBlendWeight = 0.f;

	FlashlightBeam = CreateDefaultSubobject<USpotLightComponent>(TEXT("FlashlightBeam"));
	FlashlightBeam->SetupAttachment(Camera);
	FlashlightBeam->SetMobility(EComponentMobility::Movable);
	FlashlightBeam->SetIntensity(1.4f);
	FlashlightBeam->SetAttenuationRadius(FlashlightRange);
	FlashlightBeam->SetInnerConeAngle(18.f);
	FlashlightBeam->SetOuterConeAngle(32.f);
	FlashlightBeam->SetLightColor(FLinearColor(1.f, 0.95f, 0.85f));
	FlashlightBeam->SetCastShadows(false); // mobile: single shadow caster budget

	SanityComponent = CreateDefaultSubobject<UTDSanityComponent>(TEXT("Sanity"));
}

void ATDCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDCharacter, bIsHiding);
	DOREPLIFETIME(ATDCharacter, HidingSpot);
	DOREPLIFETIME(ATDCharacter, Sanity);
	DOREPLIFETIME(ATDCharacter, SanityMax);
	DOREPLIFETIME(ATDCharacter, bAlive);
	DOREPLIFETIME(ATDCharacter, bFlashlightOn);
	DOREPLIFETIME(ATDCharacter, bSprinting);
	DOREPLIFETIME(ATDCharacter, CurrentEquipment);
	DOREPLIFETIME(ATDCharacter, Inventory);
	DOREPLIFETIME(ATDCharacter, EquipmentActor);
	DOREPLIFETIME(ATDCharacter, FlashlightPower);
	DOREPLIFETIME(ATDCharacter, FlashlightRange);
}

void ATDCharacter::BeginPlay()
{
	Super::BeginPlay();

	FlashlightBeam->SetVisibility(bFlashlightOn);
	SanityMax = SanityComponent ? SanityComponent->Max : 100.f;
	Sanity = SanityMax;
}

void ATDCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
}

bool ATDCharacter::IsLocalPlayer() const
{
	return IsLocallyControlled();
}

float ATDCharacter::GetDistortion() const
{
	return FMath::Clamp(1.f - GetSanityNormalized(), 0.f, 1.f);
}

void ATDCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (HasAuthority() && SanityComponent)
	{
		SanityComponent->RecoverFull();
	}
}

void ATDCharacter::SetSanityForReplication(float InSanity, float InMax)
{
	if (!HasAuthority())
	{
		return;
	}
	Sanity = InSanity;
	SanityMax = FMath::Max(1.f, InMax);
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

void ATDCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!PlayerInputComponent)
	{
		return;
	}

	PlayerInputComponent->BindAxis(TEXT("TD_MoveForward"), this, &ATDCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("TD_MoveRight"), this, &ATDCharacter::MoveRight);

	PlayerInputComponent->BindAction(TEXT("TD_Sprint"), IE_Pressed, this, &ATDCharacter::StartSprint);
	PlayerInputComponent->BindAction(TEXT("TD_Sprint"), IE_Released, this, &ATDCharacter::StopSprint);
	PlayerInputComponent->BindAction(TEXT("TD_Crouch"), IE_Pressed, this, &ATDCharacter::ToggleCrouch);
	PlayerInputComponent->BindAction(TEXT("TD_Interact"), IE_Pressed, this, &ATDCharacter::ServerInteract);
	PlayerInputComponent->BindAction(TEXT("TD_Interact"), IE_Released, this, &ATDCharacter::ServerCancelInteract);
	PlayerInputComponent->BindAction(TEXT("TD_UseEquipment"), IE_Pressed, this, &ATDCharacter::ServerUseEquipment);
	PlayerInputComponent->BindAction(TEXT("TD_UseEquipment"), IE_Released, this, &ATDCharacter::ServerStopUseEquipment);
	PlayerInputComponent->BindAction(TEXT("TD_Flashlight"), IE_Pressed, this, &ATDCharacter::ServerToggleFlashlight);
	PlayerInputComponent->BindAction(TEXT("TD_DropItem"), IE_Pressed, this, &ATDCharacter::ServerDropEquipment);
	PlayerInputComponent->BindAction(TEXT("TD_NextEquipment"), IE_Pressed, this, &ATDCharacter::NextEquipment);
	PlayerInputComponent->BindAction(TEXT("TD_PrevEquipment"), IE_Pressed, this, &ATDCharacter::PrevEquipment);
}

void ATDCharacter::MoveForward(float Value)
{
	if (!bAlive || bIsHiding || FMath::IsNearlyZero(Value))
	{
		return;
	}
	AddMovementInput(GetActorForwardVector(), Value);
}

void ATDCharacter::MoveRight(float Value)
{
	if (!bAlive || bIsHiding || FMath::IsNearlyZero(Value))
	{
		return;
	}
	AddMovementInput(GetActorRightVector(), Value);
}

void ATDCharacter::StartSprint()
{
	if (!bAlive || bIsHiding || bIsCrouched)
	{
		return;
	}
	ServerSetSprinting(true);
	UpdateSprintSpeed();
}

void ATDCharacter::StopSprint()
{
	ServerSetSprinting(false);
	UpdateSprintSpeed();
}

void ATDCharacter::UpdateSprintSpeed()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = bSprinting ? SprintSpeed : WalkSpeed;
	}
}

void ATDCharacter::ServerSetSprinting_Implementation(bool bNewSprinting)
{
	if (!bAlive || bIsHiding)
	{
		return;
	}
	bSprinting = bNewSprinting;
	UpdateSprintSpeed();
}

void ATDCharacter::ToggleCrouch()
{
	if (!bAlive || bIsHiding)
	{
		return;
	}
	const bool bWantCrouch = !bIsCrouched;
	if (bWantCrouch)
	{
		Crouch();
	}
	else
	{
		UnCrouch();
	}
	ServerSetCrouching(bWantCrouch);
}

void ATDCharacter::ServerSetCrouching_Implementation(bool bNewCrouching)
{
	if (!bAlive || bIsHiding)
	{
		return;
	}
	if (bNewCrouching)
	{
		Crouch();
	}
	else
	{
		UnCrouch();
	}
}

// ---------------------------------------------------------------------------
// Equipment
// ---------------------------------------------------------------------------

void ATDCharacter::GrantLoadout(const TArray<ETDEquipment>& InLoadout)
{
	if (!HasAuthority())
	{
		return;
	}

	Inventory.Reset();
	for (ETDEquipment Item : InLoadout)
	{
		if (Item != ETDEquipment::None && !Inventory.Contains(Item) && Inventory.Num() < FTDLibrary::LoadoutSlots)
		{
			Inventory.Add(Item);
		}
	}
	if (Inventory.Num() == 0)
	{
		Inventory.Add(ETDEquipment::Flashlight);
	}

	CurrentEquipment = ETDEquipment::None;
	OnRep_Equipment();
	ServerEquipItem(Inventory[0]);
}

void ATDCharacter::ServerEquipItem_Implementation(ETDEquipment Item)
{
	if (!bAlive || bIsHiding || !Inventory.Contains(Item))
	{
		return;
	}
	if (CurrentEquipment == Item && IsValid(EquipmentActor))
	{
		return;
	}
	if (CurrentEquipment == ETDEquipment::None && Inventory.Contains(Item))
	{
		// keep going, first equip
	}

	DestroyHeldEquipment();
	CurrentEquipment = Item;

	int32 Tier = 1;
	if (const UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		Tier = FMath::Max(1, GameInstance->GetTier(Item));
	}

	SpawnHeldEquipment(Item, Tier);
	OnRep_Equipment();
}

void ATDCharacter::SpawnHeldEquipment(ETDEquipment Item, int32 Tier)
{
	if (!HasAuthority() || !Camera)
	{
		return;
	}

	ATDEquipmentActor* NewActor = TDEquipmentFactory::Spawn(GetWorld(), Item, Tier, this);
	if (!NewActor)
	{
		UE_LOG(LogTillDie, Warning, TEXT("No equipment actor mapped for %s"), *UEnum::GetValueAsString(Item));
		return;
	}

	NewActor->AttachToComponent(Camera, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	NewActor->SetActorRelativeLocation(NewActor->GetHoldOffset());
	NewActor->SetActorRelativeRotation(NewActor->GetHoldRotation());
	NewActor->OnEquipped();

	EquipmentActor = NewActor;

	if (Item == ETDEquipment::Flashlight || Item == ETDEquipment::StrongFlashlight)
	{
		ApplyFlashlightTier(Item, Tier);
	}
}

void ATDCharacter::DestroyHeldEquipment()
{
	if (IsValid(EquipmentActor))
	{
		ATDEquipmentActor* Old = EquipmentActor;
		EquipmentActor = nullptr;
		if (Old->IsPlacedInWorld())
		{
			// Placed devices stay behind when the player swaps tools.
			return;
		}
		Old->Destroy();
	}
	EquipmentActor = nullptr;
}

void ATDCharacter::ApplyFlashlightTier(ETDEquipment Item, int32 Tier)
{
	FlashlightRange = (Item == ETDEquipment::StrongFlashlight) ? 1050.f + Tier * 120.f : 420.f + Tier * 60.f;
	FlashlightPower = (Item == ETDEquipment::StrongFlashlight) ? 4.2f + Tier * 0.6f : 2.0f + Tier * 0.35f;

	if (FlashlightBeam)
	{
		FlashlightBeam->SetAttenuationRadius(FlashlightRange);
		FlashlightBeam->SetIntensity(bFlashlightOn ? FlashlightPower : 0.f);
		FlashlightBeam->SetOuterConeAngle(Item == ETDEquipment::StrongFlashlight ? 38.f : 28.f);
	}
}

void ATDCharacter::ServerDropEquipment_Implementation()
{
	if (!bAlive)
	{
		return;
	}

	if (IsValid(EquipmentActor) && EquipmentActor->CanBePlaced())
	{
		// Place the device at the player's feet / at a nearby tripod.
		ATDEquipmentActor* Placed = EquipmentActor;
		EquipmentActor = nullptr;
		Placed->PlaceInWorld(this);
		return;
	}

	// Non-placeable gear is simply stowed and the next item equipped.
	if (Inventory.Num() > 1)
	{
		const int32 Index = Inventory.IndexOfByKey(CurrentEquipment);
		const int32 NextIndex = (Index + 1) % Inventory.Num();
		ServerEquipItem(Inventory[NextIndex]);
	}
}

void ATDCharacter::NextEquipment()
{
	ServerCycleEquipment(1);
}

void ATDCharacter::PrevEquipment()
{
	ServerCycleEquipment(-1);
}

void ATDCharacter::ServerCycleEquipment_Implementation(int32 Direction)
{
	if (!bAlive || bIsHiding || Inventory.Num() == 0)
	{
		return;
	}
	const int32 Index = Inventory.IndexOfByKey(CurrentEquipment);
	int32 Next = (Index + (Direction >= 0 ? 1 : -1));
	if (Next < 0) { Next = Inventory.Num() - 1; }
	if (Next >= Inventory.Num()) { Next = 0; }
	ServerEquipItem(Inventory[Next]);
}

void ATDCharacter::ServerUseEquipment_Implementation()
{
	if (!bAlive || bIsHiding)
	{
		return;
	}
	if (IsValid(EquipmentActor))
	{
		EquipmentActor->ServerUse(this);
	}
}

void ATDCharacter::ServerStopUseEquipment_Implementation()
{
	if (IsValid(EquipmentActor))
	{
		EquipmentActor->ServerStopUse(this);
	}
}

void ATDCharacter::ServerToggleFlashlight_Implementation()
{
	if (!bAlive)
	{
		return;
	}
	bFlashlightOn = !bFlashlightOn;
	OnRep_Flashlight();
}

void ATDCharacter::OnRep_Flashlight()
{
	if (FlashlightBeam)
	{
		FlashlightBeam->SetVisibility(bFlashlightOn);
		FlashlightBeam->SetIntensity(bFlashlightOn ? FMath::Max(1.2f, FlashlightPower) : 0.f);
		FlashlightBeam->SetAttenuationRadius(FlashlightRange);
	}
}

void ATDCharacter::RechargeEquipment()
{
	if (IsValid(EquipmentActor))
	{
		EquipmentActor->RechargeBattery();
	}
}

void ATDCharacter::CollectEquipment(ATDEquipmentActor* Actor)
{
	if (!HasAuthority() || !Actor)
	{
		return;
	}

	const ETDEquipment Id = Actor->GetEquipmentId();
	if (!Inventory.Contains(Id) && Inventory.Num() < FTDLibrary::LoadoutSlots)
	{
		Inventory.Add(Id);
	}

	if (EquipmentActor == Actor)
	{
		EquipmentActor = nullptr;
	}
	Actor->Destroy();
	ServerEquipItem(Id);
}

void ATDCharacter::OnEquipmentDestroyed(ATDEquipmentActor* Actor)
{
	if (EquipmentActor == Actor)
	{
		EquipmentActor = nullptr;
		OnRep_Equipment();
	}
}

void ATDCharacter::OnRep_Equipment()
{
	// Cosmetic refresh for the owning client (readouts / viewmodel visibility).
}

// ---------------------------------------------------------------------------
// Interaction
// ---------------------------------------------------------------------------

AActor* ATDCharacter::FindLookAtActor(float MaxDistance) const
{
	const UWorld* World = GetWorld();
	if (!World || !Camera)
	{
		return nullptr;
	}

	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Camera->GetForwardVector() * MaxDistance;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(TDInteractTrace), false, this);
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return Hit.GetActor();
	}
	return nullptr;
}

ITillDieInteractable* ATDCharacter::GetLookAtInteractable(float MaxDistance) const
{
	if (AActor* Actor = FindLookAtActor(MaxDistance))
	{
		return Cast<ITillDieInteractable>(Actor);
	}
	return nullptr;
}

FText ATDCharacter::GetInteractionPrompt() const
{
	if (!bAlive)
	{
		return FText::GetEmpty();
	}
	if (bIsHiding)
	{
		return FTDStrings::Get(TEXT("INT_LEAVE_HIDE"));
	}

	if (AActor* Actor = FindLookAtActor())
	{
		ITillDieInteractable* Interactable = Cast<ITillDieInteractable>(Actor);
		if (!Interactable)
		{
			// A door slab or breaker box can be a child component of the actor, so
			// fall back to the actor's owner when the trace hits a component.
			return FText::GetEmpty();
		}
		if (!Interactable->CanInteract(this))
		{
			return Interactable->GetInteractionPrompt(this);
		}
		return Interactable->GetInteractionPrompt(this);
	}
	return FText::GetEmpty();
}

void ATDCharacter::ServerInteract_Implementation()
{
	if (!bAlive)
	{
		return;
	}

	if (bIsHiding)
	{
		ExitHiding();
		return;
	}

	if (AActor* Actor = FindLookAtActor())
	{
		ITillDieInteractable* Interactable = Cast<ITillDieInteractable>(Actor);
		if (Interactable && Interactable->CanInteract(this))
		{
			Interactable->Interact(this);
		}
	}
}

void ATDCharacter::ServerCancelInteract_Implementation()
{
	// Held interactions are all instantaneous or timer-driven server-side; this
	// hook exists for future hold-to-interact equipment (e.g. sabotage).
}

// ---------------------------------------------------------------------------
// Hiding
// ---------------------------------------------------------------------------

void ATDCharacter::EnterHiding(ATDHidingSpot* Spot)
{
	if (!HasAuthority() || !Spot || !bAlive || bIsHiding)
	{
		return;
	}
	if (!Spot->TryOccupy(this))
	{
		return;
	}

	HidingSpot = Spot;
	bIsHiding = true;
	SetActorLocation(Spot->GetHideLocation());
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OnRep_Hiding();
}

void ATDCharacter::ExitHiding()
{
	if (!HasAuthority() || !bIsHiding)
	{
		return;
	}

	if (HidingSpot.IsValid())
	{
		HidingSpot->Release(this);
		const FVector Exit = HidingSpot->GetActorLocation() + HidingSpot->GetActorForwardVector() * 90.f;
		SetActorLocation(Exit);
	}
	HidingSpot = nullptr;
	bIsHiding = false;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	OnRep_Hiding();
}

void ATDCharacter::OnRep_Hiding()
{
	if (bIsHiding)
	{
		GetCharacterMovement()->DisableMovement();
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else
	{
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}

// ---------------------------------------------------------------------------
// Death
// ---------------------------------------------------------------------------

void ATDCharacter::Kill(ATDCharacter* Killer, const FText& Reason)
{
	if (!HasAuthority() || !bAlive)
	{
		return;
	}

	bAlive = false;
	bIsHiding = false;
	if (HidingSpot.IsValid())
	{
		HidingSpot->Release(this);
		HidingSpot = nullptr;
	}
	OnRep_Alive();

	if (ATDPlayerState* PS = GetPlayerState<ATDPlayerState>())
	{
		PS->SetStatus(ETDPlayerStatus::Dead);
	}

	if (ATDPlayerController* PC = Cast<ATDPlayerController>(GetController()))
	{
		PC->BeginSpectating();
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATDCharacter::ResetForMission()
{
	if (!HasAuthority())
	{
		return;
	}

	bAlive = true;
	bIsHiding = false;
	HidingSpot = nullptr;
	bSprinting = false;
	bFlashlightOn = true;

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (FlashlightBeam)
	{
		FlashlightBeam->SetVisibility(true);
		FlashlightBeam->SetIntensity(FlashlightPower);
	}
	if (SanityComponent)
	{
		SanityComponent->RecoverFull();
	}

	OnRep_Alive();
	OnRep_Hiding();
	OnRep_Flashlight();
}

void ATDCharacter::OnRep_Alive()
{
	if (!bAlive)
	{
		GetCharacterMovement()->DisableMovement();
		if (FlashlightBeam)
		{
			FlashlightBeam->SetVisibility(false);
		}
	}
}
