#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "TillDieInteractable.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UTillDieInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Universal interaction contract (spec section 9). Any actor implementing this
 * can be picked up, opened, switched, examined or used. The character traces
 * for it on the server; clients only see the prompt.
 */
class TILLDIE_API ITillDieInteractable
{
	GENERATED_BODY()

public:
	virtual FText GetInteractionPrompt(const class ATDCharacter* Interactor) const { return FText::GetEmpty(); }
	virtual bool CanInteract(const class ATDCharacter* Interactor) const { return true; }
	virtual void Interact(class ATDCharacter* Interactor) {}
	/** Higher priority wins when several interactables overlap. */
	virtual float GetInteractPriority() const { return 1.f; }
	/** Held interactions (breaker, extraction) require the button to be held. */
	virtual float GetHoldDuration() const { return 0.f; }
};
