#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TillDieTypes.h"
#include "TillDiePlayerController.generated.h"

class STillDieRoot;
class UTDVoiceComponent;
class ATDPlayerState;

/**
 * Local player brain: input, touch look, menus, spectator cycling and the
 * bridge between the Slate UI and the server-authoritative game mode.
 */
UCLASS()
class TILLDIE_API ATDPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATDPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	// -------------------------------------------------------------- input/core
	void Turn(float Value);
	void LookUp(float Value);
	/** Called by the touch look area; values are screen pixels. */
	void ApplyLookDelta(FVector2D DeltaPixels);
	void TouchMove(FVector2D Axis);
	void TouchSprint(bool bPressed);
	void TouchCrouch();
	void TouchInteract();
	void TouchUseEquipment(bool bPressed);
	void TouchDrop();
	void TouchFlashlight();
	void TouchCycleEquipment(int32 Direction);
	void TouchPushToTalk(bool bPressed);
	void ToggleJournal();
	void TogglePauseMenu();

	// -------------------------------------------------------------------- UI
	void BuildUI();
	void RemoveUI();
	void ShowToast(const FText& Message);
	STillDieRoot* GetRootWidget() const { return RootWidget.Get(); }

	bool IsMenuOpen() const;
	void SetMenuPage(uint8 Page);

	// --------------------------------------------------------------- commands
	void RequestHost(uint8 MapIndex, ETDDifficulty Difficulty, int32 MaxPlayers);
	void RequestJoin(const FString& Address);
	void RequestReady(bool bReady);
	void RequestLoadout(const TArray<ETDEquipment>& Loadout);
	void RequestStartMission();
	void RequestSetLobbyConfig(uint8 MapIndex, ETDDifficulty Difficulty);
	void RequestKick(ATDPlayerState* Target);
	void LeaveToMenu();
	void RequestEquipmentPurchase(ETDEquipment Item);
	void SaveSettings();

	// -------------------------------------------------------------- spectator
	void BeginSpectating();
	void StopSpectating();
	void CycleSpectator(int32 Direction);
	bool IsSpectating() const { return bSpectating; }

	UFUNCTION(Server, Reliable) void ServerReady(bool bReady);
	UFUNCTION(Server, Reliable) void ServerLoadout(const TArray<ETDEquipment>& Loadout);
	UFUNCTION(Server, Reliable) void ServerStartMission();
	UFUNCTION(Server, Reliable) void ServerSetLobbyConfig(uint8 MapIndex, ETDDifficulty Difficulty);
	UFUNCTION(Server, Reliable) void ServerKick(ATDPlayerState* Target);
	UFUNCTION(Server, Reliable) void ServerRequestEquipmentChange(ETDEquipment Item);

	/** Called by the HUD to render current interaction prompt. */
	FText GetInteractionPrompt() const;
	const FText& GetCachedPrompt() const { return CachedPrompt; }

	UFUNCTION(Client, Reliable) void ClientReceiveResult(const FTDMissionResult& Result);
	UFUNCTION(Server, Reliable) void ServerSetDisplayName(const FString& NewName);

	FTDMissionResult GetLastResult() const { return LastResult; }
	bool HasResult() const { return bHasResult; }

protected:
	void SetupSpectatorView();

	TSharedPtr<STillDieRoot> RootWidget;
	UPROPERTY() TObjectPtr<UTDVoiceComponent> VoiceComponent;

	FDelegateHandle ToastHandle;
	bool bSpectating = false;
	int32 SpectateIndex = 0;
	FTDMissionResult LastResult;
	bool bHasResult = false;
	FText CachedPrompt;
	float PromptRefreshTimer = 0.f;
};
