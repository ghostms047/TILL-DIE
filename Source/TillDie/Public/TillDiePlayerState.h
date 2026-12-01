#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "TillDieTypes.h"
#include "TillDiePlayerState.generated.h"

UCLASS()
class TILLDIE_API ATDPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ATDPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(Server, Reliable) void ServerSetReady(bool bNewReady);
	UFUNCTION(Server, Reliable) void ServerSetLoadout(const TArray<ETDEquipment>& NewLoadout);
	UFUNCTION(Server, Reliable) void ServerSetName(const FString& NewName);

	bool IsReady() const { return bReady; }
	const TArray<ETDEquipment>& GetLoadout() const { return Loadout; }
	bool HasLoadoutItem(ETDEquipment Item) const { return Loadout.Contains(Item); }
	ETDPlayerStatus GetStatus() const { return Status; }
	void SetStatus(ETDPlayerStatus NewStatus);

	int32 GetMissionMoney() const { return MissionMoney; }
	void AddMissionMoney(int32 Amount);
	void SetMissionMoney(int32 Amount);
	FTDMissionResult GetLastResult() const { return LastResult; }
	void SetLastResult(const FTDMissionResult& InResult) { LastResult = InResult; }

	bool IsHostPlayer() const;

	UPROPERTY(ReplicatedUsing = OnRep_Ready) bool bReady = false;
	UPROPERTY(Replicated) TArray<ETDEquipment> Loadout;
	UPROPERTY(ReplicatedUsing = OnRep_Status) ETDPlayerStatus Status = ETDPlayerStatus::Alive;
	UPROPERTY(Replicated) int32 MissionMoney = 0;
	UPROPERTY(Replicated) bool bIsHost = false;

	UFUNCTION() void OnRep_Ready();
	UFUNCTION() void OnRep_Status();

protected:
	virtual void CopyProperties(APlayerState* PlayerState) override;

	FTDMissionResult LastResult;
};
