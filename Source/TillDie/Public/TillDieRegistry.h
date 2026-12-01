#pragma once

#include "CoreMinimal.h"
#include "TillDieTypes.h"

/** Static description of a piece of field equipment, including its upgrade ladder. */
USTRUCT(BlueprintType)
struct FTDEquipmentInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) ETDEquipment Id = ETDEquipment::None;
	UPROPERTY(BlueprintReadOnly) FString NameKey;
	UPROPERTY(BlueprintReadOnly) FString DescriptionKey;
	/** Evidence category this device can produce (None for support gear). */
	UPROPERTY(BlueprintReadOnly) ETDEvidence Evidence = ETDEvidence::None;
	UPROPERTY(BlueprintReadOnly) int32 BasePrice = 0;
	UPROPERTY(BlueprintReadOnly) int32 MaxTier = 3;
	/** Support gear is placed in the world or held, but yields no evidence itself. */
	UPROPERTY(BlueprintReadOnly) bool bSupportOnly = false;
	/** Can be placed and left behind (cameras, sensors, book). */
	UPROPERTY(BlueprintReadOnly) bool bPlaceable = false;
};

/**
 * Native data registry. Content is authored in code so the project runs without
 * binary data assets; swap to UDataTable once the editor content pipeline exists.
 */
class TILLDIE_API FTDLibrary
{
public:
	static const TArray<FTDEntityDefinition>& Entities();
	static const FTDEntityDefinition* FindEntity(FName Id);
	/** Entities whose three evidence types are still compatible with the given marks. */
	static TArray<FName> FilterEntities(const TMap<uint8, ETDEvidenceMark>& Marks, int32 MinimumConfirmed = 0);

	static const TArray<FTDEquipmentInfo>& Equipment();
	static const FTDEquipmentInfo* FindEquipment(ETDEquipment Id);
	static FString EquipmentName(ETDEquipment Id);
	static FString EquipmentDescription(ETDEquipment Id);
	static int32 UpgradePrice(ETDEquipment Id, int32 TargetTier);

	static FString EvidenceName(ETDEvidence Evidence);
	static FString EvidenceDescription(ETDEvidence Evidence);
	static FLinearColor EvidenceColour(ETDEvidence Evidence);

	static FString DifficultyName(ETDDifficulty Difficulty);
	static FTDDifficultyProfile DifficultyProfile(ETDDifficulty Difficulty);

	/** Loadout slot budget: how many carried items a player may bring. */
	static constexpr int32 LoadoutSlots = 4;
};
