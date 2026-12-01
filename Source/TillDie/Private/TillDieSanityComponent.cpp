#include "TillDieSanityComponent.h"
#include "TillDieCharacter.h"
#include "TillDieGameMode.h"
#include "TillDieGameState.h"
#include "TillDieEntity.h"
#include "EngineUtils.h"

UTDSanityComponent::UTDSanityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;
}

void UTDSanityComponent::BeginPlay()
{
	Super::BeginPlay();
	Current = Max;
}

ATDCharacter* UTDSanityComponent::GetCharacter() const
{
	return Cast<ATDCharacter>(GetOwner());
}

bool UTDSanityComponent::IsInDarkness() const
{
	const ATDCharacter* Character = GetCharacter();
	if (!Character)
	{
		return true;
	}

	// Standing in a lit room or holding an active light both count as safety.
	if (Character->IsFlashlightOn())
	{
		return false;
	}

	if (const ATDGameState* GameState = Character->GetWorld() ? Character->GetWorld()->GetGameState<ATDGameState>() : nullptr)
	{
		return !GameState->IsLocationLitAt(Character->GetActorLocation());
	}
	return true;
}

float UTDSanityComponent::GetNearestEntityDistance() const
{
	float Best = MAX_flt;
	const UWorld* World = GetWorld();
	if (!World)
	{
		return Best;
	}

	for (TActorIterator<ATDEntity> It(const_cast<UWorld*>(World)); It; ++It)
	{
		if (It->IsManifested() || It->GetEntityState() == ETDEntityState::Hunting)
		{
			Best = FMath::Min(Best, FVector::Dist(It->GetActorLocation(), GetOwner()->GetActorLocation()));
		}
	}
	return Best;
}

float UTDSanityComponent::GetDifficultyScale() const
{
	if (const ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		return GameMode->GetDifficulty().SanityDrainScale;
	}
	return 1.f;
}

void UTDSanityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ATDCharacter* Character = GetCharacter();
	if (!Character || !Character->HasAuthority() || !Character->IsAlive() || Character->IsHiding())
	{
		return;
	}

	const float Scale = GetDifficultyScale();
	float Delta = 0.f;

	if (IsInDarkness())
	{
		Delta -= DarknessDrain * Scale;
	}
	else
	{
		Delta += LightRecovery;
	}

	const float EntityDistance = GetNearestEntityDistance();
	if (EntityDistance < 900.f)
	{
		const float Closeness = 1.f - FMath::Clamp(EntityDistance / 900.f, 0.f, 1.f);
		Delta -= EntityProximityDrain * Closeness * Scale;
	}

	if (ShockRemaining > 0.f)
	{
		Delta -= ShockRemaining;
		ShockRemaining = 0.f;
	}

	TimeSinceEvent += DeltaTime;
	if (TimeSinceEvent > 25.f)
	{
		// Small passive recovery when nothing has happened for a while.
		Delta += 0.05f;
	}

	if (FMath::Abs(Delta) > KINDA_SMALL_NUMBER)
	{
		SetSanity(Current + Delta * DeltaTime);
	}
}

void UTDSanityComponent::SetSanity(float NewValue)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	const float Clamped = FMath::Clamp(NewValue, 0.f, Max);
	if (FMath::IsNearlyEqual(Clamped, Current, 0.05f))
	{
		return;
	}

	Current = Clamped;
	if (ATDCharacter* Character = GetCharacter())
	{
		Character->SetSanityForReplication(Current, Max);
	}
	OnSanityChanged.Broadcast(Current, Max);
}

void UTDSanityComponent::AddStress(float Amount)
{
	if (Amount > 0.f)
	{
		TimeSinceEvent = 0.f;
		SetSanity(Current - Amount);
	}
}

void UTDSanityComponent::AddShock(float Amount)
{
	ShockRemaining += Amount;
	TimeSinceEvent = 0.f;
}

void UTDSanityComponent::RecoverFull()
{
	SetSanity(Max);
}

float UTDSanityComponent::GetDistortion() const
{
	return FMath::Clamp(1.f - GetSanityNormalized(), 0.f, 1.f);
}
