#include "TillDiePlayerController.h"
#include "TillDie.h"
#include "TillDieUI.h"
#include "TillDieVoice.h"
#include "TillDieCharacter.h"
#include "TillDiePlayerState.h"
#include "TillDieGameInstance.h"
#include "TillDieGameMode.h"
#include "TillDieGameState.h"
#include "TillDieRegistry.h"
#include "TillDieStrings.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

ATDPlayerController::ATDPlayerController()
{
	bReplicates = true;
	bShowMouseCursor = false;
	bEnableTouchEvents = true;
	bEnableClickEvents = true;
	PrimaryActorTick.bCanEverTick = true;

	VoiceComponent = CreateDefaultSubobject<UTDVoiceComponent>(TEXT("Voice"));
}

void ATDPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	BuildUI();

	if (UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		ServerSetDisplayName(GameInstance->GetPlayerName());
		ToastHandle = GameInstance->OnToast.AddUObject(this, &ATDPlayerController::ShowToast);
		if (VoiceComponent)
		{
			VoiceComponent->InitializeVoice(this);
		}
	}
}

void ATDPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		GameInstance->OnToast.Remove(ToastHandle);
	}
	RemoveUI();
	Super::EndPlay(EndPlayReason);
}

void ATDPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsLocalController() && !bSpectating)
	{
		if (const ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
		{
			if (!Character->IsAlive())
			{
				BeginSpectating();
			}
		}
	}

	PromptRefreshTimer -= DeltaSeconds;
	if (PromptRefreshTimer <= 0.f)
	{
		PromptRefreshTimer = 0.2f;
		CachedPrompt = GetInteractionPrompt();
	}
}

void ATDPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (!InputComponent)
	{
		return;
	}

	InputComponent->BindAxis(TEXT("TD_Turn"), this, &ATDPlayerController::Turn);
	InputComponent->BindAxis(TEXT("TD_LookUp"), this, &ATDPlayerController::LookUp);
	InputComponent->BindAction(TEXT("TD_Journal"), IE_Pressed, this, &ATDPlayerController::ToggleJournal);
	InputComponent->BindAction(TEXT("TD_Pause"), IE_Pressed, this, &ATDPlayerController::TogglePauseMenu);
	InputComponent->BindAction(TEXT("TD_PushToTalk"), IE_Pressed, this, &ATDPlayerController::TouchPushToTalk, true);
	InputComponent->BindAction(TEXT("TD_PushToTalk"), IE_Released, this, &ATDPlayerController::TouchPushToTalk, false);
}

void ATDPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (InPawn && IsLocalController())
	{
		bSpectating = false;
		SetViewTarget(InPawn);
	}
}

void ATDPlayerController::BuildUI()
{
	if (RootWidget.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	RootWidget = SNew(STillDieRoot).OwningController(this);
	GEngine->GameViewport->AddViewportWidgetContent(RootWidget.ToSharedRef(), 10);
}

void ATDPlayerController::RemoveUI()
{
	if (RootWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(RootWidget.ToSharedRef());
	}
	RootWidget.Reset();
}

void ATDPlayerController::ShowToast(const FText& Message)
{
	if (RootWidget.IsValid())
	{
		RootWidget->ShowToast(Message);
	}
}

bool ATDPlayerController::IsMenuOpen() const
{
	return RootWidget.IsValid() && RootWidget->IsModalOpen();
}

void ATDPlayerController::SetMenuPage(uint8 Page)
{
	if (RootWidget.IsValid())
	{
		RootWidget->SetPage(Page);
	}
}

void ATDPlayerController::ToggleJournal()
{
	if (RootWidget.IsValid())
	{
		RootWidget->ToggleJournal();
	}
}

void ATDPlayerController::TogglePauseMenu()
{
	if (RootWidget.IsValid())
	{
		RootWidget->TogglePause();
	}
}

// ---------------------------------------------------------------------------
// Look / touch
// ---------------------------------------------------------------------------

void ATDPlayerController::Turn(float Value)
{
	if (FMath::IsNearlyZero(Value))
	{
		return;
	}

	float Sensitivity = 1.f;
	if (const UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		Sensitivity = GameInstance->Settings.LookSensitivity;
	}
	AddControllerYawInput(Value * Sensitivity);
}

void ATDPlayerController::LookUp(float Value)
{
	if (FMath::IsNearlyZero(Value))
	{
		return;
	}

	float Sensitivity = 1.f;
	bool bInvert = false;
	if (const UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		Sensitivity = GameInstance->Settings.LookSensitivity;
		bInvert = GameInstance->Settings.bInvertY;
	}

	AddControllerPitchInput(Value * Sensitivity * (bInvert ? -1.f : 1.f));
}

void ATDPlayerController::ApplyLookDelta(FVector2D DeltaPixels)
{
	float Sensitivity = 1.f;
	bool bInvert = false;
	if (const UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		Sensitivity = GameInstance->Settings.LookSensitivity;
		bInvert = GameInstance->Settings.bInvertY;
	}

	constexpr float PixelsToDegrees = 0.16f;
	AddControllerYawInput(DeltaPixels.X * PixelsToDegrees * Sensitivity);
	AddControllerPitchInput(-DeltaPixels.Y * PixelsToDegrees * Sensitivity * (bInvert ? -1.f : 1.f));
}

void ATDPlayerController::TouchMove(FVector2D Axis)
{
	ATDCharacter* Character = Cast<ATDCharacter>(GetPawn());
	if (!Character)
	{
		return;
	}

	Character->MoveForward(Axis.Y);
	Character->MoveRight(Axis.X);
}

void ATDPlayerController::TouchSprint(bool bPressed)
{
	if (ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
	{
		bPressed ? Character->StartSprint() : Character->StopSprint();
	}
}

void ATDPlayerController::TouchCrouch()
{
	if (ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
	{
		Character->ToggleCrouch();
	}
}

void ATDPlayerController::TouchInteract()
{
	if (ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
	{
		Character->ServerInteract();
	}
}

void ATDPlayerController::TouchUseEquipment(bool bPressed)
{
	if (ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
	{
		bPressed ? Character->ServerUseEquipment() : Character->ServerStopUseEquipment();
	}
}

void ATDPlayerController::TouchDrop()
{
	if (ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
	{
		Character->ServerDropEquipment();
	}
}

void ATDPlayerController::TouchFlashlight()
{
	if (ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
	{
		Character->ServerToggleFlashlight();
	}
}

void ATDPlayerController::TouchCycleEquipment(int32 Direction)
{
	if (ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
	{
		Character->ServerCycleEquipment(Direction);
	}
}

void ATDPlayerController::TouchPushToTalk(bool bPressed)
{
	if (!VoiceComponent)
	{
		return;
	}

	if (bPressed)
	{
		VoiceComponent->StartTransmitting();
	}
	else
	{
		VoiceComponent->StopTransmitting();
	}
}

// ---------------------------------------------------------------------------
// Commands from the UI
// ---------------------------------------------------------------------------

void ATDPlayerController::RequestHost(uint8 MapIndex, ETDDifficulty Difficulty, int32 MaxPlayers)
{
	if (UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		GameInstance->StartHosting(MapIndex, Difficulty, MaxPlayers);
	}
}

void ATDPlayerController::RequestJoin(const FString& Address)
{
	if (UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		GameInstance->JoinByIP(Address);
	}
}

void ATDPlayerController::RequestReady(bool bReady)
{
	ServerReady(bReady);
}

void ATDPlayerController::RequestLoadout(const TArray<ETDEquipment>& Loadout)
{
	ServerLoadout(Loadout);
}

void ATDPlayerController::RequestStartMission()
{
	ServerStartMission();
}

void ATDPlayerController::RequestSetLobbyConfig(uint8 MapIndex, ETDDifficulty Difficulty)
{
	ServerSetLobbyConfig(MapIndex, Difficulty);
}

void ATDPlayerController::RequestKick(ATDPlayerState* Target)
{
	if (Target)
	{
		ServerKick(Target);
	}
}

void ATDPlayerController::LeaveToMenu()
{
	UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>();
	if (!GameInstance)
	{
		return;
	}

	if (GetNetMode() == NM_Client)
	{
		ClientTravel(TEXT("/Engine/Maps/Entry"), TRAVEL_Absolute);
		return;
	}

	GameInstance->ReturnToMenu();
}

void ATDPlayerController::RequestEquipmentPurchase(ETDEquipment Item)
{
	if (UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		const bool bSuccess = GameInstance->PurchaseOrUpgrade(Item);
		ShowToast(FTDStrings::Get(bSuccess ? TEXT("EQ_OWNED") : TEXT("EQ_NOT_ENOUGH")));
	}
}

void ATDPlayerController::SaveSettings()
{
	if (UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		GameInstance->ApplySettingsToEngine();
	}
}

void ATDPlayerController::ServerReady_Implementation(bool bReady)
{
	if (ATDPlayerState* PS = GetPlayerState<ATDPlayerState>())
	{
		PS->ServerSetReady(bReady);
	}
}

void ATDPlayerController::ServerLoadout_Implementation(const TArray<ETDEquipment>& Loadout)
{
	if (ATDPlayerState* PS = GetPlayerState<ATDPlayerState>())
	{
		PS->ServerSetLoadout(Loadout);
	}
}

void ATDPlayerController::ServerStartMission_Implementation()
{
	if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		GameMode->StartMissionFromLobby(this);
	}
}

void ATDPlayerController::ServerSetLobbyConfig_Implementation(uint8 MapIndex, ETDDifficulty Difficulty)
{
	if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		GameMode->SetLobbyConfig(MapIndex, Difficulty, this);
	}
}

void ATDPlayerController::ServerKick_Implementation(ATDPlayerState* Target)
{
	if (ATDGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATDGameMode>() : nullptr)
	{
		GameMode->KickPlayerState(Target, this);
	}
}

void ATDPlayerController::ServerRequestEquipmentChange_Implementation(ETDEquipment Item)
{
	if (ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
	{
		Character->ServerEquipItem(Item);
	}
}

FText ATDPlayerController::GetInteractionPrompt() const
{
	if (const ATDCharacter* Character = Cast<ATDCharacter>(GetPawn()))
	{
		return Character->GetInteractionPrompt();
	}
	return FText::GetEmpty();
}

// ---------------------------------------------------------------------------
// Spectating
// ---------------------------------------------------------------------------

void ATDPlayerController::BeginSpectating()
{
	if (!IsLocalController())
	{
		return;
	}

	bSpectating = true;
	SpectateIndex = 0;
	SetupSpectatorView();
}

void ATDPlayerController::SetupSpectatorView()
{
	ATDGameState* GameState = GetWorld() ? GetWorld()->GetGameState<ATDGameState>() : nullptr;
	if (!GameState)
	{
		return;
	}

	TArray<ATDCharacter*> Candidates;
	for (APlayerState* PS : GameState->PlayerArray)
	{
		if (ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS))
		{
			if (TDPState->GetStatus() == ETDPlayerStatus::Alive)
			{
				if (ATDCharacter* Character = Cast<ATDCharacter>(TDPState->GetPawn()))
				{
					if (Character != GetPawn())
					{
						Candidates.Add(Character);
					}
				}
			}
		}
	}

	if (Candidates.Num() == 0)
	{
		return;
	}

	SpectateIndex = ((SpectateIndex % Candidates.Num()) + Candidates.Num()) % Candidates.Num();
	SetViewTargetWithBlend(Candidates[SpectateIndex], 0.4f, VTBlend_Cubic);
}

void ATDPlayerController::StopSpectating()
{
	if (!bSpectating)
	{
		return;
	}

	bSpectating = false;
	SpectateIndex = 0;
	if (APawn* ControlledPawn = GetPawn())
	{
		SetViewTarget(ControlledPawn);
	}
}

void ATDPlayerController::CycleSpectator(int32 Direction)
{
	if (!bSpectating)
	{
		return;
	}
	SpectateIndex += Direction;
	SetupSpectatorView();
}

void ATDPlayerController::ClientReceiveResult_Implementation(const FTDMissionResult& Result)
{
	LastResult = Result;
	bHasResult = true;

	if (UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		GameInstance->AddMoney(Result.Money);
		GameInstance->AddXP(Result.XP);
		GameInstance->Profile.Investigations++;
		GameInstance->Profile.EvidenceFound += Result.EvidenceCount;
		if (!Result.bSurvived)
		{
			GameInstance->Profile.Deaths++;
		}
		else if (Result.ObjectivesCompleted > 0)
		{
			GameInstance->Profile.HuntsSurvived++;
		}
		GameInstance->SaveProfile();
	}

	if (RootWidget.IsValid())
	{
		RootWidget->ShowResult(Result);
	}
}

void ATDPlayerController::ServerSetDisplayName_Implementation(const FString& NewName)
{
	if (ATDPlayerState* PS = GetPlayerState<ATDPlayerState>())
	{
		PS->ServerSetName(NewName);
	}
}
