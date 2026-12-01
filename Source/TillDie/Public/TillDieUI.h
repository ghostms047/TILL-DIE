#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "TillDieTypes.h"

class ATDPlayerController;
class ATDGameInstance;
class ATDGameState;
class SOverlay;
class SScrollBox;
class SEditableTextBox;

enum class ETDPage : uint8
{
	None,
	Main,
	Host,
	Join,
	Equipment,
	Journal,
	Settings,
	Stats,
	Credits,
	Lobby,
	Results,
	Pause
};

/**
 * Single Slate root for menus, lobby, journal and the in-game HUD. Widgets are
 * built in C++ so the project has no binary UI assets; every control calls the
 * real gameplay/network API behind it.
 */
// TODO(touch-layout): on-screen buttons are positioned by code. Players can change
// button scale, HUD opacity and look sensitivity, but cannot drag buttons to new
// positions yet. A layout editor would store per-slot offsets in FTDProfileSettings
// and consume them in BuildHUD().
class TILLDIE_API STillDieRoot : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(STillDieRoot) {}
		SLATE_ARGUMENT(ATDPlayerController*, OwningController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~STillDieRoot() override;

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	// Called by the player controller / game mode.
	void ShowToast(const FText& Message);
	void ShowResult(const FTDMissionResult& Result);
	void ToggleJournal();
	void TogglePause();
	void SetPage(uint8 Page);
	bool IsModalOpen() const;

private:
	// ------------------------------------------------------------------ data
	ATDPlayerController* GetPC() const;
	ATDGameInstance* GetGI() const;
	ATDGameState* GetGS() const;
	bool IsInMission() const;
	bool IsLobby() const;
	class ATDCharacter* GetCharacter() const;

	// ----------------------------------------------------------------- pages
	TSharedRef<SWidget> BuildMainMenuPage();
	TSharedRef<SWidget> BuildHostPage();
	TSharedRef<SWidget> BuildJoinPage();
	TSharedRef<SWidget> BuildEquipmentPage();
	TSharedRef<SWidget> BuildJournalPage();
	TSharedRef<SWidget> BuildSettingsPage();
	TSharedRef<SWidget> BuildStatsPage();
	TSharedRef<SWidget> BuildCreditsPage();
	TSharedRef<SWidget> BuildLobbyPage();
	TSharedRef<SWidget> BuildResultsPage();
	TSharedRef<SWidget> BuildPausePage();
	TSharedRef<SWidget> BuildHUD();

	// --------------------------------------------------------------- helpers
	TSharedRef<SWidget> BuildMenuFrame(const FText& Title, TSharedRef<SWidget> Body, bool bShowBack = true);
	TSharedRef<SWidget> MakeMenuButton(const TCHAR* LabelKey, TFunction<void()> OnClicked, bool bPrimary = false);
	TSharedRef<SWidget> MakeSmallButton(const FText& Label, TFunction<void()> OnClicked);
	TSharedRef<SWidget> MakeSliderRow(const TCHAR* LabelKey, TFunction<float()> Getter, TFunction<void(float)> Setter, float Min = 0.f, float Max = 1.f);
	TSharedRef<SWidget> MakeToggleRow(const TCHAR* LabelKey, TFunction<bool()> Getter, TFunction<void(bool)> Setter);
	TSharedRef<SWidget> MakeValueRow(const TCHAR* LabelKey, TFunction<FText()> ValueGetter, TFunction<void(int32)> OnStep);
	TSharedRef<SWidget> MakeTouchButton(const TCHAR* LabelKey, TFunction<void()> OnPressed, TFunction<void()> OnReleased, FLinearColor Tint);
	TSharedRef<SWidget> MakeTextBlock(const FText& Text, int32 Size = 18, FLinearColor Colour = FLinearColor(0.86f, 0.87f, 0.9f), bool bBold = false);
	TSharedRef<SWidget> MakeSectionHeader(const TCHAR* LabelKey);

	void RefreshMenu();
	void RebuildCurrentPage();
	void RefreshJoinList();
	void RefreshLoadoutFromPlayer();
	void ApplyLanguageChange();

	FText GetPhaseText() const;
	FText GetObjectivesText() const;
	FText GetEvidenceText() const;
	FText GetSubtitleText() const;
	EVisibility GetSubtitleVisibility() const;
	FText GetToastText() const;
	EVisibility GetMenuVisibility() const;
	EVisibility GetHUDVisibility() const;
	FText GetSanityText() const;
	float GetSanityPercent() const;
	FText GetBatteryText() const;
	float GetBatteryPercent() const;
	FText GetEquipmentReadout() const;
	FText GetEquipmentReadoutSub() const;
	FText GetPlayerListText() const;
	FText GetLobbySignature() const;

	// ----------------------------------------------------------------- state
	TWeakObjectPtr<ATDPlayerController> Controller;
	ETDPage CurrentPage = ETDPage::Main;
	bool bJournalOpen = false;
	bool bPauseOpen = false;

	TSharedPtr<SOverlay> MenuLayer;
	TSharedPtr<SScrollBox> JoinList;
	TSharedPtr<SEditableTextBox> AddressField;

	FText ToastMessage;
	float ToastTimer = 0.f;

	FTDMissionResult ResultData;
	bool bHasResult = false;

	// Client-side journal marks (intentionally never replicated).
	TMap<uint8, ETDEvidenceMark> JournalMarks;
	TArray<ETDEquipment> Loadout;
	int32 LoadoutInitialised = 0;

	FString ManualAddress = TEXT("192.168.1.10");
	int32 HostMapIndex = 0;
	ETDDifficulty HostDifficulty = ETDDifficulty::Standard;
	int32 HostMaxPlayers = TD_MAX_PLAYERS;
	ETDMatchPhase LastPhase = ETDMatchPhase::Lobby;
	float LobbyRefreshTimer = 0.f;
	FString LastLobbySignature;
	FName LastSubtitleKey = NAME_None;
	float SubtitleTimer = 0.f;
};
