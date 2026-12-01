#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "TillDieTypes.h"
#include "TillDieSaveGame.generated.h"

/** Local-only save. One slot, no accounts, no cloud (spec section 35). */
UCLASS()
class TILLDIE_API UTDSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 SaveVersion = 1;
	UPROPERTY() FTDPlayerSaveData Player;
	UPROPERTY() FTDProfileSettings Settings;
	UPROPERTY() FString SavedAtUtc;
	UPROPERTY() TArray<FString> History;

	static const TCHAR* SlotName() { return TEXT("TillDieProfile"); }
	static constexpr int32 CurrentVersion = 1;
};
