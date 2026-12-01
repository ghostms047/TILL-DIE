#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TillDieSanityComponent.generated.h"

class ATDCharacter;

/**
 * Player composure (spec section 16). Server-authoritative, replicated through
 * the owning character. Low sanity degrades perception and equipment reliability
 * but never removes the information a player needs to make a decision.
 */
UCLASS(ClassGroup = (TillDie), meta = (BlueprintSpawnableComponent))
class TILLDIE_API UTDSanityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDSanityComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetSanity(float NewValue);
	void AddStress(float Amount);
	/** Short, sharp drop caused by a paranormal event. */
	void AddShock(float Amount);
	void RecoverFull();

	float GetSanity() const { return Current; }
	float GetSanityNormalized() const { return Max > 0.f ? Current / Max : 0.f; }
	/** 0 = calm, 1 = breaking down. Used to scale visual/audio distortion. */
	float GetDistortion() const;

	DECLARE_MULTICAST_DELEGATE_TwoParams(FTDSanityChanged, float /*Current*/, float /*Max*/);
	FTDSanityChanged OnSanityChanged;

	UPROPERTY(EditAnywhere, Category = "Sanity") float Max = 100.f;
	UPROPERTY(EditAnywhere, Category = "Sanity") float DarknessDrain = 0.55f;
	UPROPERTY(EditAnywhere, Category = "Sanity") float EntityProximityDrain = 1.4f;
	UPROPERTY(EditAnywhere, Category = "Sanity") float LightRecovery = 0.28f;

protected:
	ATDCharacter* GetCharacter() const;
	bool IsInDarkness() const;
	float GetNearestEntityDistance() const;
	float GetDifficultyScale() const;

	float Current = 100.f;
	float TimeSinceEvent = 10.f;
	float ShockRemaining = 0.f;
};
