#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "TillDieTypes.h"
#include "TillDieGameState.generated.h"

class ATDEntity;

DECLARE_MULTICAST_DELEGATE_OneParam(FTDOnEvidenceChanged, uint16 /*Mask*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FTDOnPhaseChanged, ETDMatchPhase /*Phase*/);

/**
 * Replicated match state. All writes happen on the server through the game mode;
 * clients only read. Evidence, phase, objectives and hunt state are required for
 * every player's journal and HUD, so they replicate reliably.
 */
UCLASS()
class TILLDIE_API ATDGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ATDGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ------------------------------------------------------------------ phase
	ETDMatchPhase GetPhase() const { return Phase; }
	void SetPhase(ETDMatchPhase NewPhase);
	float GetPhaseTimeLeft() const { return PhaseTimeLeft; }
	void SetPhaseTimeLeft(float Seconds) { PhaseTimeLeft = Seconds; }

	// --------------------------------------------------------------- mission
	FTDMissionConfig GetMissionConfig() const { return MissionConfig; }
	void SetMissionConfig(const FTDMissionConfig& InConfig) { MissionConfig = InConfig; }

	void ServerSetEntity(ATDEntity* InEntity);
	ATDEntity* GetEntity() const { return EntityActor; }

	// -------------------------------------------------------------- evidence
	uint16 GetEvidenceMask() const { return EvidenceMask; }
	bool HasEvidence(ETDEvidence Evidence) const;
	int32 GetEvidenceCount() const;
	void ServerAddEvidence(ETDEvidence Evidence);

	// ------------------------------------------------------------ objectives
	const TArray<FTDObjective>& GetObjectives() const { return Objectives; }
	void ServerSetObjectives(const TArray<FTDObjective>& InObjectives) { Objectives = InObjectives; }
	void ServerCompleteObjective(int32 Index);

	// ---------------------------------------------------------------- hunting
	bool IsHuntActive() const { return bHuntActive; }
	bool IsHuntWarning() const { return bHuntWarning; }
	float GetHuntTimeLeft() const { return HuntTimeLeft; }
	void SetHuntState(bool bActive, bool bWarning, float TimeLeft);

	// ------------------------------------------------------------------ world
	bool IsLocationLitAt(FVector Location) const;
	bool IsPowerOn() const { return bPowerOn; }
	void SetPowerOnReplicated(bool bOn) { bPowerOn = bOn; }
	FName GetFavouriteRoomFunction() const { return FavouriteRoomFunction; }
	void SetFavouriteRoomFunction(FName Function) { FavouriteRoomFunction = Function; }

	float GetElapsedSeconds() const { return ElapsedSeconds; }
	void SetElapsedSeconds(float Seconds) { ElapsedSeconds = Seconds; }

	// -------------------------------------------------------------- subtitles
	FName GetSubtitleKey() const { return SubtitleKey; }
	float GetSubtitleAge() const { return SubtitleAge; }
	void ServerShowSubtitle(FName Key);
	void ServerResetMission();

	/** Nightmare hides the identity until the debrief. */
	bool ShouldHideEntityIdentity() const { return bHideEntityIdentity; }
	void SetHideEntityIdentity(bool bHide) { bHideEntityIdentity = bHide; }

	UFUNCTION() void OnRep_Phase();
	UFUNCTION() void OnRep_Evidence();

	FTDOnEvidenceChanged OnEvidenceChanged;
	FTDOnPhaseChanged OnPhaseChanged;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_Phase) ETDMatchPhase Phase = ETDMatchPhase::Lobby;
	UPROPERTY(Replicated) float PhaseTimeLeft = 0.f;
	UPROPERTY(Replicated) FTDMissionConfig MissionConfig;
	UPROPERTY(Replicated) TObjectPtr<ATDEntity> EntityActor;
	UPROPERTY(ReplicatedUsing = OnRep_Evidence) uint16 EvidenceMask = 0;
	UPROPERTY(Replicated) TArray<FTDObjective> Objectives;
	UPROPERTY(Replicated) bool bHuntActive = false;
	UPROPERTY(Replicated) bool bHuntWarning = false;
	UPROPERTY(Replicated) float HuntTimeLeft = 0.f;
	UPROPERTY(Replicated) bool bPowerOn = true;
	UPROPERTY(Replicated) FName FavouriteRoomFunction = NAME_None;
	UPROPERTY(Replicated) float ElapsedSeconds = 0.f;
	UPROPERTY(Replicated) bool bHideEntityIdentity = false;
	UPROPERTY(Replicated) FName SubtitleKey = NAME_None;
	UPROPERTY(Replicated) float SubtitleAge = 100.f;
};
