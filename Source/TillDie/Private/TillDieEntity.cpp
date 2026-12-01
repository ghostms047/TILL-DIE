#include "TillDieEntity.h"
#include "TillDie.h"
#include "TillDieCharacter.h"
#include "TillDiePlayerState.h"
#include "TillDieGameMode.h"
#include "TillDieGameState.h"
#include "TillDieLocationBuilder.h"
#include "TillDieWorldObjects.h"
#include "TillDieRegistry.h"
#include "TillDieStrings.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

namespace
{
	UStaticMesh* EntityCube()
	{
		static UStaticMesh* Mesh = nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); }
		return Mesh;
	}

	UStaticMesh* EntitySphere()
	{
		static UStaticMesh* Mesh = nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")); }
		return Mesh;
	}

	UStaticMesh* EntityCylinder()
	{
		static UStaticMesh* Mesh = nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); }
		return Mesh;
	}
}

// TODO(art): the apparition is a scaled cube with an emissive material and an
// aura light. It reads clearly in the dark and is fully functional, but a real
// creature mesh/animations would need binary assets.
ATDEntity::ATDEntity()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	PrimaryActorTick.bStartWithTickEnabled = true;
	bReplicates = true;
	SetReplicateMovement(true);
	AutoPossessAI = EAutoPossessAI::Disabled;
	SetNetUpdateFrequency(10.f);

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	RootComponent = Capsule;
	Capsule->InitCapsuleSize(38.f, 90.f);
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	BodyMesh->SetupAttachment(Capsule);
	BodyMesh->SetStaticMesh(EntityCylinder());
	BodyMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.5f));
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetCastShadow(false);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	HeadMesh->SetupAttachment(Capsule);
	HeadMesh->SetStaticMesh(EntitySphere());
	HeadMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.5f));
	HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 62.f));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeadMesh->SetCastShadow(false);

	AuraLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Aura"));
	AuraLight->SetupAttachment(Capsule);
	AuraLight->SetIntensity(0.f);
	AuraLight->SetAttenuationRadius(420.f);
	AuraLight->SetCastShadows(false);
	AuraLight->SetRelativeLocation(FVector(0.f, 0.f, 40.f));

	BodyMesh->SetVisibility(false);
	HeadMesh->SetVisibility(false);
	AuraLight->SetVisibility(false);
}

void ATDEntity::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDEntity, EntityState);
	DOREPLIFETIME(ATDEntity, bManifested);
	DOREPLIFETIME(ATDEntity, EntityId);
	DOREPLIFETIME(ATDEntity, Activity);
	DOREPLIFETIME(ATDEntity, HuntTimeLeft);
}

void ATDEntity::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Stream.Initialize(static_cast<int32>(GetTypeHash(GetFName())) ^ 0x5f3759df);
	}
}

void ATDEntity::InitializeEntity(FName InEntityId, ATDLocationBuilder* InBuilder, int32 InSeed, ETDDifficulty InDifficulty)
{
	if (!HasAuthority())
	{
		return;
	}

	EntityId = InEntityId;
	Definition = FTDLibrary::FindEntity(InEntityId);
	Builder = InBuilder;
	Difficulty = InDifficulty;
	Stream.Initialize(InSeed);

	if (Definition)
	{
		HuntDuration = Definition->HuntDuration;
		HuntSpeed = FMath::Clamp(Definition->BaseSpeed * 2.35f, 250.f, 350.f);
	}

	if (Builder)
	{
		const FVector SpawnLocation = Builder->GetEntitySpawnLocation(Stream);
		SetActorLocation(SpawnLocation + FVector(0.f, 0.f, 95.f));
	}

	StateTimer = Stream.FRandRange(8.f, 18.f);
	Activity = 0.15f;
	SetState(ETDEntityState::Dormant);
	OnRep_State();
}

const FTDEntityDefinition& ATDEntity::GetDefinition() const
{
	static const FTDEntityDefinition Fallback;
	if (Definition)
	{
		return *Definition;
	}
	if (const FTDEntityDefinition* Found = FTDLibrary::FindEntity(EntityId))
	{
		return *Found;
	}
	return Fallback;
}

bool ATDEntity::IsHunting() const
{
	return EntityState == ETDEntityState::Hunting;
}

FName ATDEntity::GetFavouriteRoomFunction() const
{
	return GetDefinition().FavouriteRoomFunction;
}

FVector ATDEntity::GetFavouriteRoomCentre() const
{
	return Builder ? Builder->GetRoomCentre(GetFavouriteRoomFunction()) : GetActorLocation();
}

ATDGameMode* ATDEntity::GetTDGameMode() const
{
	return GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr;
}

ATDGameState* ATDEntity::GetTDGameState() const
{
	return GetWorld() ? GetWorld()->GetGameState<ATDGameState>() : nullptr;
}

// ---------------------------------------------------------------------------
// Replication visuals
// ---------------------------------------------------------------------------

void ATDEntity::OnRep_State()
{
	if (!Definition)
	{
		Definition = FTDLibrary::FindEntity(EntityId);
	}

	if (Definition && AuraLight)
	{
		AuraLight->SetLightColor(Definition->AuraColour);
	}

	if (BodyMesh && Definition)
	{
		// Silhouette variants so entities read differently in the dark.
		const float HeightScale = 1.1f + (Definition->Aggression * 0.5f);
		BodyMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, HeightScale * 1.4f));
		BodyMesh->SetVectorParameterValueOnMaterials(TEXT("Color"),
			FVector(Definition->AuraColour.R, Definition->AuraColour.G, Definition->AuraColour.B) * 0.25f);
	}
}

void ATDEntity::OnRep_Manifested()
{
	const bool bVisible = bManifested;
	if (BodyMesh) { BodyMesh->SetVisibility(bVisible); }
	if (HeadMesh) { HeadMesh->SetVisibility(bVisible); }
	if (AuraLight)
	{
		AuraLight->SetVisibility(bVisible);
		AuraLight->SetIntensity(bVisible ? 2.2f : 0.f);
	}
}

// ---------------------------------------------------------------------------
// Sensors
// ---------------------------------------------------------------------------

float ATDEntity::GetEMFStrength() const
{
	switch (EntityState)
	{
	case ETDEntityState::Dormant: return 0.8f;
	case ETDEntityState::Roaming: return 2.2f;
	case ETDEntityState::Investigating: return 2.8f;
	case ETDEntityState::Interacting: return 3.9f;
	case ETDEntityState::Manifesting: return 4.7f;
	case ETDEntityState::Aggressive: return 4.2f;
	case ETDEntityState::HuntPrep: return 5.f;
	case ETDEntityState::Hunting: return 5.f;
	case ETDEntityState::Cooldown: return 1.f;
	default: return 0.f;
	}
}

float ATDEntity::GetTemperatureAt(const FVector& Location) const
{
	const float Distance = FVector::Dist2D(Location, GetActorLocation());
	float Temperature = 20.5f;

	// The favourite room is always cold, even when the entity is elsewhere.
	if (Builder && Builder->GetRoomFunctionAt(Location) == GetFavouriteRoomFunction())
	{
		Temperature -= 5.f;
	}

	const float Influence = FMath::Clamp(1.f - Distance / 780.f, 0.f, 1.f);
	Temperature -= Influence * 18.5f * FMath::Clamp(Activity + 0.25f, 0.f, 1.f);

	return FMath::Max(0.5f, Temperature);
}

void ATDEntity::AdjustActivity(float Delta)
{
	Activity = FMath::Clamp(Activity + Delta, 0.f, 1.f);
}

void ATDEntity::OnPhotographed(ATDCharacter* Photographer)
{
	AdjustActivity(0.25f);
	PlayCue(TEXT("Shriek"), GetActorLocation());

	if (EntityState == ETDEntityState::Manifesting)
	{
		ManifestTimeLeft = FMath::Min(ManifestTimeLeft, 1.2f);
	}
	else if ((EntityState == ETDEntityState::Roaming || EntityState == ETDEntityState::Investigating) && Stream.FRand() < 0.45f)
	{
		BeginHunt(true);
	}
}

void ATDEntity::OnProvoked(ATDCharacter* Provoker)
{
	AdjustActivity(0.18f);
	if (Activity > 0.8f && EntityState == ETDEntityState::Aggressive && Stream.FRand() < 0.35f)
	{
		BeginHunt(true);
	}
}

void ATDEntity::ForceHunt(float DurationBonus)
{
	if (HasAuthority())
	{
		BeginHunt(true, DurationBonus);
	}
}

// ---------------------------------------------------------------------------
// State machine
// ---------------------------------------------------------------------------

void ATDEntity::SetState(ETDEntityState NewState)
{
	EntityState = NewState;
	StateTimer = 0.f;
	RepathTimer = 0.f;

	switch (NewState)
	{
	case ETDEntityState::Dormant:
		PlayCue(TEXT("Ambient"), GetActorLocation());
		break;
	case ETDEntityState::Roaming:
		CurrentTarget = PickRoamTarget();
		RepathTo(CurrentTarget);
		break;
	case ETDEntityState::Investigating:
		break;
	case ETDEntityState::Interacting:
		InteractionTimer = 0.f;
		break;
	case ETDEntityState::Manifesting:
		StartManifestation(Stream.FRandRange(4.f, 7.f));
		break;
	case ETDEntityState::Aggressive:
		break;
	case ETDEntityState::HuntPrep:
		break;
	case ETDEntityState::Hunting:
		break;
	case ETDEntityState::Cooldown:
		break;
	default:
		break;
	}

	OnRep_State();
}

void ATDEntity::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || !Definition)
	{
		return;
	}

	// Keep the replicated hunt timer readable in the HUD.
	if (HuntTimeLeft > 0.f)
	{
		HuntTimeLeft = FMath::Max(0.f, HuntTimeLeft - DeltaSeconds);
	}

	TickStateMachine(DeltaSeconds);
	TickMovement(DeltaSeconds);
	TickHuntTrigger(DeltaSeconds);

	if (ManifestTimeLeft > 0.f)
	{
		ManifestTimeLeft -= DeltaSeconds;
		if (ManifestTimeLeft <= 0.f)
		{
			EndManifestation();
			if (EntityState == ETDEntityState::Manifesting)
			{
				SetState(ETDEntityState::Roaming);
			}
		}
	}
}

void ATDEntity::TickStateMachine(float DeltaSeconds)
{
	StateTimer += DeltaSeconds;
	RepathTimer -= DeltaSeconds;

	ATDCharacter* NearestPlayer = FindNearestCharacter(false);
	const float NearestDistance = NearestPlayer ? FVector::Dist(NearestPlayer->GetActorLocation(), GetActorLocation()) : MAX_flt;

	switch (EntityState)
	{
	case ETDEntityState::Dormant:
		AdjustActivity(-0.02f * DeltaSeconds);
		if (StateTimer > 9.f && NearestDistance < 1600.f)
		{
			SetState(ETDEntityState::Roaming);
		}
		else if (StateTimer > 24.f)
		{
			SetState(ETDEntityState::Roaming);
		}
		break;

	case ETDEntityState::Roaming:
	{
		AdjustActivity(0.01f * DeltaSeconds);
		const bool bArrived = PathPoints.Num() == 0 || FVector::Dist2D(GetActorLocation(), CurrentTarget) < 120.f;
		if (bArrived || StateTimer > 26.f)
		{
			CurrentTarget = PickRoamTarget();
			RepathTo(CurrentTarget);
			StateTimer = 0.f;

			const float Roll = Stream.FRand();
			if (Roll < 0.42f)
			{
				PerformRoomInteraction();
			}
			else if (Roll < 0.62f && NearestPlayer && NearestDistance < 2000.f)
			{
				SetState(ETDEntityState::Manifesting);
			}
			else if (Roll < 0.78f && NearestPlayer && NearestDistance < 1100.f)
			{
				CurrentTarget = NearestPlayer->GetActorLocation();
				RepathTo(CurrentTarget);
				SetState(ETDEntityState::Investigating);
			}
		}
		break;
	}

	case ETDEntityState::Investigating:
		AdjustActivity(0.02f * DeltaSeconds);
		if (StateTimer > 7.f || FVector::Dist2D(GetActorLocation(), CurrentTarget) < 110.f)
		{
			if (Stream.FRand() < 0.5f)
			{
				SetState(ETDEntityState::Interacting);
			}
			else
			{
				SetState(ETDEntityState::Roaming);
			}
		}
		break;

	case ETDEntityState::Interacting:
		AdjustActivity(0.01f * DeltaSeconds);
		InteractionTimer -= DeltaSeconds;
		if (StateTimer > 2.2f)
		{
			SetState(Stream.FRand() < 0.3f ? ETDEntityState::Aggressive : ETDEntityState::Roaming);
		}
		break;

	case ETDEntityState::Manifesting:
		// Handled by the manifestation timer in Tick.
		break;

	case ETDEntityState::Aggressive:
		AdjustActivity(0.03f * DeltaSeconds);
		if (NearestPlayer)
		{
			CurrentTarget = NearestPlayer->GetActorLocation();
			if (RepathTimer <= 0.f)
			{
				RepathTo(CurrentTarget);
			}
			TryKillTarget(NearestPlayer);
		}
		if (StateTimer > 14.f)
		{
			SetState(ETDEntityState::Roaming);
		}
		break;

	case ETDEntityState::HuntPrep:
		AdjustActivity(0.05f * DeltaSeconds);
		if (StateTimer > 3.6f)
		{
			bHuntWarningActive = false;
			BeginHunt(false);
		}
		break;

	case ETDEntityState::Hunting:
	{
		AdjustActivity(0.04f * DeltaSeconds);
		ATDCharacter* Target = FindNearestCharacter(false);
		if (Target)
		{
			CurrentTarget = Target->GetActorLocation();
			if (RepathTimer <= 0.f)
			{
				RepathTo(CurrentTarget);
			}
			TryKillTarget(Target);
		}
		else
		{
			// Everyone is hidden or dead: sweep the building until the hunt ends.
			if (RepathTimer <= 0.f)
			{
				CurrentTarget = PickRoamTarget();
				RepathTo(CurrentTarget);
			}
		}

		if (HuntTimeLeft <= 0.f || StateTimer > HuntDuration + 8.f)
		{
			EndHunt();
		}
		break;
	}

	case ETDEntityState::Cooldown:
		AdjustActivity(-0.04f * DeltaSeconds);
		if (StateTimer > 16.f)
		{
			SetState(ETDEntityState::Roaming);
		}
		break;

	default:
		break;
	}
}

void ATDEntity::TickHuntTrigger(float DeltaSeconds)
{
	if (EntityState == ETDEntityState::Hunting || EntityState == ETDEntityState::HuntPrep || EntityState == ETDEntityState::Cooldown)
	{
		return;
	}

	HuntTriggerTimer += DeltaSeconds;
	if (HuntTriggerTimer < 8.f)
	{
		return;
	}
	HuntTriggerTimer = 0.f;

	const ATDGameMode* GameMode = GetTDGameMode();
	const float DifficultyScale = GameMode ? GameMode->GetDifficulty().HuntChanceScale : 1.f;
	const float AverageSanity = GetAverageAliveSanity();
	const float Threshold = GetDefinition().HuntSanityThreshold;

	if (AverageSanity > Threshold)
	{
		return;
	}

	float Chance = 0.12f * (1.f + GetDefinition().Aggression) * DifficultyScale;
	Chance += FMath::Clamp((Threshold - AverageSanity) / FMath::Max(1.f, Threshold), 0.f, 1.f) * 0.25f;
	if (EntityState == ETDEntityState::Aggressive)
	{
		Chance *= 1.6f;
	}

	if (Stream.FRand() < Chance)
	{
		BeginHunt(true);
	}
}

void ATDEntity::BeginHunt(bool bWithWarning, float DurationBonus)
{
	if (!HasAuthority() || EntityState == ETDEntityState::Hunting)
	{
		return;
	}

	if (bWithWarning)
	{
		bHuntWarningActive = true;
		SetState(ETDEntityState::HuntPrep);
		ApplyLightsFlicker(3.5f);
		PlayCue(TEXT("HuntWarning"), GetActorLocation());
		Subtitle(TEXT("SUB_HUNT"));

		if (ATDGameState* GameState = GetTDGameState())
		{
			GameState->SetHuntState(false, true, 3.6f);
		}
		return;
	}

	bHuntWarningActive = false;
	HuntDuration = GetDefinition().HuntDuration + DurationBonus;
	HuntTimeLeft = HuntDuration;
	SetState(ETDEntityState::Hunting);
	PlayCue(TEXT("HuntStart"), GetActorLocation());

	if (ATDGameState* GameState = GetTDGameState())
	{
		GameState->SetHuntState(true, false, HuntDuration);
	}
}

void ATDEntity::EndHunt()
{
	HuntTimeLeft = 0.f;
	if (ATDGameState* GameState = GetTDGameState())
	{
		GameState->SetHuntState(false, false, 0.f);
	}
	Subtitle(TEXT("SUB_SAFE"));
	SetState(ETDEntityState::Cooldown);
}

float ATDEntity::GetAverageAliveSanity() const
{
	float Total = 0.f;
	int32 Count = 0;

	if (const ATDGameState* GameState = GetTDGameState())
	{
		for (APlayerState* PS : GameState->PlayerArray)
		{
			if (const ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS))
			{
				if (TDPState->GetStatus() == ETDPlayerStatus::Alive)
				{
					if (const ATDCharacter* Character = Cast<ATDCharacter>(TDPState->GetPawn()))
					{
						Total += Character->GetSanityNormalized() * 100.f;
						++Count;
					}
				}
			}
		}
	}
	return Count > 0 ? Total / Count : 100.f;
}

// ---------------------------------------------------------------------------
// Movement
// ---------------------------------------------------------------------------

FVector ATDEntity::PickRoamTarget()
{
	if (Builder)
	{
		return Builder->GetRandomPointInRoomFunction(NAME_None, Stream);
	}
	return GetActorLocation();
}

void ATDEntity::RepathTo(const FVector& Destination)
{
	RepathTimer = (EntityState == ETDEntityState::Hunting) ? 1.1f : 2.5f;

	if (!Builder)
	{
		PathPoints.Reset();
		return;
	}

	PathPoints.Reset();
	PathIndex = 0;
	if (!Builder->FindPath(GetActorLocation(), Destination, PathPoints))
	{
		PathPoints.Reset();
		return;
	}
	// Skip the first point (current cell) so the entity does not step backwards.
	if (PathPoints.Num() > 1)
	{
		PathIndex = 1;
	}
}

void ATDEntity::TickMovement(float DeltaSeconds)
{
	const float Speed = (EntityState == ETDEntityState::Hunting) ? HuntSpeed
		: (EntityState == ETDEntityState::Aggressive ? GetDefinition().BaseSpeed * 1.15f : GetDefinition().BaseSpeed);

	if (PathPoints.Num() == 0 || PathIndex >= PathPoints.Num())
	{
		return;
	}

	const FVector Current = GetActorLocation();
	FVector Target = PathPoints[PathIndex];
	Target.Z = Current.Z;

	FVector Direction = Target - Current;
	Direction.Z = 0.f;
	const float Distance = Direction.Size();

	if (Distance < 22.f)
	{
		++PathIndex;
		return;
	}

	Direction /= Distance;
	const FVector Step = Direction * FMath::Min(Speed * DeltaSeconds, Distance);

	FHitResult Hit;
	SetActorLocation(Current + Step, true, &Hit);
	if (Hit.bBlockingHit)
	{
		// Door in the way? The entity opens doors when it is active or hunting.
		if (ATDDoor* Door = Cast<ATDDoor>(Hit.GetActor()))
		{
			Door->SetOpen(true, true);
		}
		RepathTo(CurrentTarget);
	}

	const FRotator Desired(0.f, Direction.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Desired, DeltaSeconds, 6.f));
}

// ---------------------------------------------------------------------------
// Perception and interactions
// ---------------------------------------------------------------------------

ATDCharacter* ATDEntity::FindNearestCharacter(bool bAllowHidden, float MaxDistance) const
{
	ATDCharacter* Best = nullptr;
	float BestDistance = MaxDistance;

	if (const ATDGameState* GameState = GetTDGameState())
	{
		for (APlayerState* PS : GameState->PlayerArray)
		{
			if (const ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS))
			{
				ATDCharacter* Character = Cast<ATDCharacter>(TDPState->GetPawn());
				if (!Character || !Character->IsAlive())
				{
					continue;
				}
				if (!bAllowHidden && Character->IsHiding())
				{
					continue;
				}
				if (IsTargetProtected(Character))
				{
					continue;
				}

				const float Distance = FVector::Dist(Character->GetActorLocation(), GetActorLocation());
				if (Distance < BestDistance)
				{
					BestDistance = Distance;
					Best = Character;
				}
			}
		}
	}
	return Best;
}

bool ATDEntity::CanSee(const AActor* Target) const
{
	if (!Target)
	{
		return false;
	}

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(TDEntitySight), false, this);
	const FVector Start = GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const FVector End = Target->GetActorLocation() + FVector(0.f, 0.f, 40.f);
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
	return !bBlocked || Hit.GetActor() == Target;
}

bool ATDEntity::IsTargetProtected(const ATDCharacter* Target) const
{
	if (!Target)
	{
		return false;
	}
	const ATDGameMode* GameMode = GetTDGameMode();
	return GameMode && GameMode->IsWarded(Target->GetActorLocation());
}

void ATDEntity::TryKillTarget(ATDCharacter* Target)
{
	if (!Target || !Target->CanBeTargeted() || Target->IsHiding())
	{
		return;
	}

	if (FVector::Dist(Target->GetActorLocation(), GetActorLocation()) < 135.f && CanSee(Target))
	{
		PlayCue(TEXT("Kill"), Target->GetActorLocation());
		Target->Kill(this, FTDStrings::Get(TEXT("HUD_DEAD")));

		// A kill extends the hunt, which keeps pressure on the survivors.
		HuntTimeLeft = FMath::Min(HuntTimeLeft + 8.f, HuntDuration + 20.f);
		if (ATDGameState* GameState = GetTDGameState())
		{
			GameState->SetHuntState(true, false, HuntTimeLeft);
		}
	}
}

void ATDEntity::StartManifestation(float Duration)
{
	if (!HasAuthority())
	{
		return;
	}

	// Manifest in front of a nearby player, out of their direct line of sight.
	ATDCharacter* Target = FindNearestCharacter(false, 1700.f);
	if (Target)
	{
		const FVector PlayerLocation = Target->GetActorLocation();
		const FVector Behind = -Target->GetActorForwardVector();
		const FVector Candidate = PlayerLocation + Behind * Stream.FRandRange(380.f, 700.f);

		if (Builder && Builder->IsWalkableLocation(Candidate))
		{
			SetActorLocation(FVector(Candidate.X, Candidate.Y, GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}

	bManifested = true;
	ManifestTimeLeft = Duration;
	AdjustActivity(0.2f);
	PlayCue(TEXT("Manifest"), GetActorLocation());
	OnRep_Manifested();
}

void ATDEntity::EndManifestation()
{
	bManifested = false;
	ManifestTimeLeft = 0.f;
	OnRep_Manifested();
}

void ATDEntity::PerformRoomInteraction()
{
	AdjustActivity(0.06f);

	const int32 Roll = Stream.RandRange(0, 99);
	const FName Function = Builder ? Builder->GetRoomFunctionAt(GetActorLocation()) : NAME_None;
	const bool bInFavouriteRoom = Function == GetFavouriteRoomFunction();

	// Trait weighting (spec section 40).
	const ETDEntityTrait Trait = GetDefinition().Trait;
	if (Trait == ETDEntityTrait::Technophile && Roll < 45)
	{
		ApplyLightsFlicker(2.4f);
		PlayCue(TEXT("Flicker"), GetActorLocation());
	}
	else if (Trait == ETDEntityTrait::Darkness && Roll < 40)
	{
		ApplyOutage(8.f);
		Subtitle(TEXT("SUB_BREAKER"));
		PlayCue(TEXT("Breaker"), GetFavouriteRoomCentre());
	}
	else if (Roll < 25)
	{
		// Door slam.
		TArray<ATDDoor*> Doors;
		for (TActorIterator<ATDDoor> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 1400.f)
			{
				Doors.Add(*It);
			}
		}
		if (Doors.Num() > 0)
		{
			Doors[Stream.RandRange(0, Doors.Num() - 1)]->Slam();
			PlayCue(TEXT("DoorSlam"), Doors[0]->GetActorLocation());
			Subtitle(TEXT("SUB_DOOR"));
		}
	}
	else if (Roll < 50)
	{
		// Throw a nearby prop.
		for (TActorIterator<ATDProp> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 700.f)
			{
				It->ThrowFrom(GetActorLocation(), 52000.f);
				PlayCue(TEXT("Impact"), It->GetActorLocation());
				break;
			}
		}
	}
	else if (Roll < 62 && bInFavouriteRoom)
	{
		ApplyOutage(6.f);
		PlayCue(TEXT("Breaker"), GetActorLocation());
	}
	else
	{
		static const TCHAR* Cues[] = { TEXT("Whisper"), TEXT("Knock"), TEXT("Footsteps"), TEXT("Static") };
		PlayCue(Cues[Stream.RandRange(0, 3)], GetActorLocation());
	}

	if (bInFavouriteRoom)
	{
		if (ATDGameMode* GameMode = GetTDGameMode())
		{
			GameMode->NotifyObjective(ETDObjectiveType::FindFavouriteRoom, Function, nullptr);
		}
	}
}

void ATDEntity::ApplyLightsFlicker(float Duration)
{
	for (TActorIterator<ATDRoomLight> It(GetWorld()); It; ++It)
	{
		It->EntityFlicker(Duration * Stream.FRandRange(0.8f, 1.2f));
	}
}

void ATDEntity::ApplyOutage(float Duration)
{
	ATDGameMode* GameMode = GetTDGameMode();
	ATDLocationBuilder* LocalBuilder = Builder;
	if (GameMode && LocalBuilder)
	{
		if (ATDPowerSystem* Power = LocalBuilder->GetPowerSystem())
		{
			Power->TriggerOutage(Duration);
		}
	}
}

void ATDEntity::PlayCue(FName Cue, FVector Location)
{
	if (ATDGameMode* GameMode = GetTDGameMode())
	{
		GameMode->MulticastCue(Cue, Location);
	}
}

void ATDEntity::Subtitle(const TCHAR* Key)
{
	if (ATDGameMode* GameMode = GetTDGameMode())
	{
		GameMode->MulticastSubtitle(FName(Key));
	}
}
