#pragma once

#include "CoreMinimal.h"
#include "TillDieTypes.h"

/**
 * Authored investigation locations. Room rectangles are tiled by hand; doorways
 * between touching rooms are derived deterministically so that walls always line
 * up with openings. All coordinates are centimetres in building-local space.
 */
class TILLDIE_API FTDLocations
{
public:
	static const TArray<FTDLocationDef>& All();
	static const FTDLocationDef* Get(uint8 Index);
	static int32 Count();
	static FString NameOf(uint8 Index);

	/** World-space spawn transform for players entering through an exterior door. */
	static FTransform GetSpawnTransform(const FTDLocationDef& Def, int32 PlayerIndex);

	/** Finds shared walls between rooms and adds interior doorways. */
	static void GenerateDoorways(FTDLocationDef& Def);
};
