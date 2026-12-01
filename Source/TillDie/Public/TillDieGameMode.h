#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TillDieTypes.h"
#include "TillDieGameMode.generated.h"

class ATDEntity;
class ATDLocationBuilder;
class ATDCharacter;
class ATDPlayerState;
class ATDPlayerController;

/**
 * Server-authoritative match flow: lobby, mission build, evidence validation,
 * objectives, extraction, rewards and returning everyone to the lobby.
 */
UCLASS()
class TILLDIE_API ATDGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATDGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

	// ------------------------------------------------------------------ lobby
	void SetLobbyConfig(uint8 MapIndex, ETDDifficulty Difficulty, ATDPlayerController* Requester);
	void StartMissionFromLobby(ATDPlayerController* Requester);
	void KickPlayerState(ATDPlayerState* Target, ATDPlayerController* Requester);
	bool IsHostController(const APlayerController* PC) const;

	// ---------------------------------------------------------------- mission
	void StartMission();
	void EndMission(bool bExtracted);
	void RequestExtraction(ATDCharacter* Requester);
	void NotifyPowerRestored();
	void NotifyObjective(ETDObjectiveType Type, FName Param, ATDCharacter* Source);
	void ServerRecordEvidence(ETDEvidence Evidence, ATDCharacter* Source);
	void ActivateWard(FVector Location, float Radius, float Duration);
	bool IsWarded(FVector Location) const;

	FTDDifficultyProfile GetDifficulty() const { return DifficultyProfile; }
	ATDEntity* GetEntity() const { return Entity; }
	ATDLocationBuilder* GetLocationBuilder() const { return Builder; }
	FString GetHostName() const { return HostName; }
	bool IsMissionActive() const { return bMissionActive; }
	FTDMissionConfig GetLobbyConfig() const { return LobbyConfig; }

	// ---------------------------------------------------------------- effects
	UFUNCTION(NetMulticast, Unreliable) void MulticastCue(FName Cue, FVector Location);
	UFUNCTION(NetMulticast, Reliable) void MulticastSubtitle(FName Key);
	UFUNCTION(NetMulticast, Reliable) void MulticastToastKey(FName Key);

protected:
	void PrepareLobby();
	void SpawnMissionActors();
	void AssignObjectives();
	void ApplyRewardsAndResults(bool bExtracted);
	void CleanupLocation();
	void TeleportPlayersToSpawn(bool bMissionSpawn);
	void UpdateAnnouncements();
	void CompleteObjectiveByType(ETDObjectiveType Type, FName Param);
	FTDMissionResult BuildResultFor(ATDPlayerState* PS, bool bExtracted) const;
	FTransform GetSpawnForController(const AController* Controller) const;
	ATDCharacter* GetCharacterFor(APlayerState* PS) const;

	UPROPERTY() TObjectPtr<ATDLocationBuilder> Builder;
	UPROPERTY() TObjectPtr<ATDEntity> Entity;
	UPROPERTY() TObjectPtr<ATDPlayerState> HostState;

	FTDDifficultyProfile DifficultyProfile;
	FTDMissionConfig LobbyConfig;
	FString HostName;
	int32 MissionSeed = 0;
	double MissionStartTime = 0.0;
	bool bMissionActive = false;
	bool bExtractionStarted = false;

	struct FTDWard
	{
		FVector Location = FVector::ZeroVector;
		float Radius = 0.f;
		double ExpiresAt = 0.0;
	};
	TArray<FTDWard> Wards;

	FTimerHandle PhaseTimer;
	float AnnouncementTimer = 0.f;
};
