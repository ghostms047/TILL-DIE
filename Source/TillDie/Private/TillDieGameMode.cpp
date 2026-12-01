#include "TillDieGameMode.h"
#include "TillDie.h"
#include "TillDieGameState.h"
#include "TillDiePlayerState.h"
#include "TillDiePlayerController.h"
#include "TillDieCharacter.h"
#include "TillDieEntity.h"
#include "TillDieLocationBuilder.h"
#include "TillDieLocations.h"
#include "TillDieRegistry.h"
#include "TillDieStrings.h"
#include "TillDieWorldObjects.h"
#include "TillDieEquipment.h"
#include "TillDieGameInstance.h"
#include "TillDieAudio.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
	UStaticMesh* LobbyCube()
	{
		static UStaticMesh* Mesh = nullptr;
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); }
		return Mesh;
	}

	constexpr int32 PreparationSeconds = 18;
	constexpr int32 ExtractionSeconds = 20;
	constexpr int32 ResultsSeconds = 14;

	FName ObjectiveKey(ETDObjectiveType Type)
	{
		switch (Type)
		{
		case ETDObjectiveType::DetectActivity: return TEXT("OBJ_DETECT");
		case ETDObjectiveType::PhotographEvent: return TEXT("OBJ_PHOTO");
		case ETDObjectiveType::FindObject: return TEXT("OBJ_FINDOBJECT");
		case ETDObjectiveType::RecordTemperature: return TEXT("OBJ_TEMP");
		case ETDObjectiveType::TriggerInteraction: return TEXT("OBJ_TRIGGER");
		case ETDObjectiveType::SurviveHunt: return TEXT("OBJ_SURVIVE");
		case ETDObjectiveType::FindFavouriteRoom: return TEXT("OBJ_ROOM");
		case ETDObjectiveType::RestorePower: return TEXT("OBJ_POWER");
		case ETDObjectiveType::CleanseRoom: return TEXT("OBJ_CLEANSE");
		default: return NAME_None;
		}
	}
}

ATDGameMode::ATDGameMode()
{
	GameStateClass = ATDGameState::StaticClass();
	PlayerStateClass = ATDPlayerState::StaticClass();
	PlayerControllerClass = ATDPlayerController::StaticClass();
	DefaultPawnClass = ATDCharacter::StaticClass();

	bStartPlayersAsSpectators = false;
	bUseSeamlessTravel = false;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;

	DifficultyProfile = FTDLibrary::DifficultyProfile(ETDDifficulty::Standard);
	LobbyConfig.MapIndex = 0;
	LobbyConfig.Difficulty = ETDDifficulty::Standard;
	LobbyConfig.PlayerCount = 1;
}

void ATDGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		HostName = GameInstance->GetPlayerName();

		FTDMissionConfig Pending;
		if (GameInstance->ConsumePendingHost(Pending))
		{
			LobbyConfig.MapIndex = Pending.MapIndex;
			LobbyConfig.Difficulty = Pending.Difficulty;
			LobbyConfig.PlayerCount = FMath::Clamp(Pending.PlayerCount, 1, TD_MAX_PLAYERS);
			LobbyConfig.Seed = Pending.Seed;
		}
		else
		{
			LobbyConfig.Seed = FMath::Rand();
		}
	}
	PrepareLobby();
}

// ---------------------------------------------------------------------------
// Lobby
// ---------------------------------------------------------------------------

void ATDGameMode::PrepareLobby()
{
	if (ATDGameState* GameState = GetGameState<ATDGameState>())
	{
		GameState->ServerResetMission();
		GameState->SetMissionConfig(LobbyConfig);
		GameState->SetPhase(ETDMatchPhase::Lobby);
		GameState->SetPhaseTimeLeft(0.f);
	}

	bMissionActive = false;
	bExtractionStarted = false;

	// A minimal 3D lobby set so players are not standing in an empty map.
	if (!GetWorld()->GetAuthGameMode())
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	bool bHasLobbyFloor = false;
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		if (It->Tags.Contains(TEXT("TDLobby")))
		{
			bHasLobbyFloor = true;
			break;
		}
	}

	if (!bHasLobbyFloor)
	{
		if (UStaticMesh* Cube = LobbyCube())
		{
			auto SpawnPiece = [this, &Params, Cube](FVector Location, FVector Scale)
			{
				AStaticMeshActor* Piece = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(),
					FTransform(FRotator::ZeroRotator, Location), Params);
				if (Piece)
				{
					Piece->SetMobility(EComponentMobility::Movable);
					Piece->GetStaticMeshComponent()->SetStaticMesh(Cube);
					Piece->GetStaticMeshComponent()->SetWorldScale3D(Scale);
					Piece->Tags.Add(TEXT("TDLobby"));
				}
			};

			SpawnPiece(FVector(0.f, 0.f, -20.f), FVector(14.f, 12.f, 0.4f)); // floor
			SpawnPiece(FVector(0.f, 600.f, 250.f), FVector(14.f, 0.4f, 5.f)); // back wall
			SpawnPiece(FVector(-700.f, 0.f, 250.f), FVector(0.4f, 12.f, 5.f));
			SpawnPiece(FVector(700.f, 0.f, 250.f), FVector(0.4f, 12.f, 5.f));
		}

		// Lobby lighting.
		ATDRoomLight* LobbyLight = GetWorld()->SpawnActor<ATDRoomLight>(ATDRoomLight::StaticClass(),
			FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 280.f)), Params);
		if (LobbyLight)
		{
			LobbyLight->Tags.Add(TEXT("TDLobby"));
			LobbyLight->InitLight(TEXT("Lobby"), nullptr, FLinearColor(0.75f, 0.82f, 1.f), 4.f);
		}
	}

	for (APlayerState* PS : GetGameState<ATDGameState>()->PlayerArray)
	{
		if (ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS))
		{
			TDPState->SetStatus(ETDPlayerStatus::Alive);
			if (ATDCharacter* Character = GetCharacterFor(TDPState))
			{
				Character->ResetForMission();
			}
			if (ATDPlayerController* PC = Cast<ATDPlayerController>(TDPState->GetPlayerController()))
			{
				PC->StopSpectating();
			}
		}
	}

	TeleportPlayersToSpawn(false);

	// Reset the ready flags so the host can review the team before restarting.
	for (APlayerState* PS : GetGameState<ATDGameState>()->PlayerArray)
	{
		if (ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS))
		{
			if (!TDPState->IsHostPlayer())
			{
				TDPState->ServerSetReady(false);
			}
		}
	}
}

void ATDGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!GameState)
	{
		return;
	}

	const int32 MaxPlayers = FMath::Clamp(LobbyConfig.PlayerCount > 0 ? LobbyConfig.PlayerCount : TD_MAX_PLAYERS, 1, TD_MAX_PLAYERS);
	if (GameState->PlayerArray.Num() > MaxPlayers)
	{
		NewPlayer->ClientTravel(TEXT("/Engine/Maps/Entry"), TRAVEL_Absolute);
		return;
	}

	if (ATDPlayerState* PS = NewPlayer->GetPlayerState<ATDPlayerState>())
	{
		PS->bIsHost = NewPlayer->IsLocalController() && GameState->PlayerArray.Num() == 1;
		if (PS->bIsHost)
		{
			HostState = PS;
			if (!PS->PlayerName.IsEmpty())
			{
				HostName = PS->PlayerName;
			}
			PS->ServerSetReady(true);
		}
	}

	UpdateAnnouncements();
}

void ATDGameMode::Logout(AController* Exiting)
{
	if (ATDPlayerState* PS = Exiting ? Exiting->GetPlayerState<ATDPlayerState>() : nullptr)
	{
		MulticastToastKey(TEXT("NOTIFY_LEFT"));
		if (PS == HostState)
		{
			// Host exit ends the LAN session; the engine disconnects clients.
			PrepareLobby();
		}
	}
	Super::Logout(Exiting);
}

void ATDGameMode::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer || !NewPlayer->GetPlayerState<ATDPlayerState>())
	{
		return;
	}

	const FTransform SpawnTransform = GetSpawnForController(NewPlayer);
	APawn* NewPawn = SpawnDefaultPawnAtTransform(NewPlayer, SpawnTransform);
	if (NewPawn)
	{
		NewPlayer->UnPossess();
		NewPlayer->Possess(NewPawn);
		FinishRestartPlayer(NewPlayer, SpawnTransform.Rotator());
	}
}

void ATDGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	// Spawn the investigator immediately; skip the engine player start search
	// because the location is built procedurally after the mission starts.
	const FTransform SpawnTransform = GetSpawnForController(NewPlayer);
	APawn* NewPawn = SpawnDefaultPawnAtTransform(NewPlayer, SpawnTransform);
	if (!NewPawn)
	{
		return;
	}
	NewPlayer->Possess(NewPawn);
	FinishRestartPlayer(NewPlayer, SpawnTransform.Rotator());

	if (ATDCharacter* Character = Cast<ATDCharacter>(NewPawn))
	{
		ATDPlayerState* PS = NewPlayer->GetPlayerState<ATDPlayerState>();
		TArray<ETDEquipment> Loadout = PS ? PS->GetLoadout() : TArray<ETDEquipment>();
		if (Loadout.Num() == 0)
		{
			Loadout = { ETDEquipment::Flashlight, ETDEquipment::EMFReader, ETDEquipment::Thermometer, ETDEquipment::WritingBook };
			if (PS)
			{
				PS->ServerSetLoadout(Loadout);
			}
		}
		Character->GrantLoadout(Loadout);
	}
}

FTransform ATDGameMode::GetSpawnForController(const AController* Controller) const
{
	int32 Index = 0;
	if (const APlayerState* PS = Controller ? Controller->GetPlayerState<APlayerState>() : nullptr)
	{
		if (const ATDGameState* GameState = GetGameState<ATDGameState>())
		{
			Index = GameState->PlayerArray.IndexOfByKey(PS);
			Index = FMath::Max(0, Index);
		}
	}

	if (bMissionActive && Builder)
	{
		return Builder->GetPlayerSpawnTransform(Index);
	}

	// Lobby layout: a small line facing the briefing board.
	const FVector Location(0.f, (Index - 1.5f) * 160.f, 110.f);
	return FTransform(FRotator(0.f, 0.f, 0.f), Location);
}

void ATDGameMode::TeleportPlayersToSpawn(bool bMissionSpawn)
{
	if (ATDGameState* GameState = GetGameState<ATDGameState>())
	{
		for (APlayerState* PS : GameState->PlayerArray)
		{
			ATDCharacter* Character = GetCharacterFor(PS);
			if (!Character)
			{
				continue;
			}
			const FTransform Spawn = GetSpawnForController(Character->GetController());
			Character->SetActorLocationAndRotation(Spawn.GetLocation(), Spawn.Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
			Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}
}

ATDCharacter* ATDGameMode::GetCharacterFor(APlayerState* PS) const
{
	return PS ? Cast<ATDCharacter>(PS->GetPawn()) : nullptr;
}

// ---------------------------------------------------------------------------
// Lobby controls
// ---------------------------------------------------------------------------

bool ATDGameMode::IsHostController(const APlayerController* PC) const
{
	if (!PC)
	{
		return false;
	}
	const ATDPlayerState* PS = PC->GetPlayerState<ATDPlayerState>();
	return PS && PS->IsHostPlayer();
}

void ATDGameMode::SetLobbyConfig(uint8 MapIndex, ETDDifficulty Difficulty, ATDPlayerController* Requester)
{
	if (!IsHostController(Requester))
	{
		return;
	}
	if (bMissionActive)
	{
		return;
	}

	LobbyConfig.MapIndex = static_cast<uint8>(FMath::Clamp<int32>(MapIndex, 0, FTDLocations::Count() - 1));
	LobbyConfig.Difficulty = Difficulty;
	LobbyConfig.Seed = FMath::Rand();
	LobbyConfig.HostName = HostName;

	if (ATDGameState* GameState = GetGameState<ATDGameState>())
	{
		GameState->SetMissionConfig(LobbyConfig);
	}
	UpdateAnnouncements();
}

void ATDGameMode::StartMissionFromLobby(ATDPlayerController* Requester)
{
	if (!IsHostController(Requester) || bMissionActive)
	{
		return;
	}

	// Everyone except the host must be ready.
	for (APlayerState* PS : GetGameState<ATDGameState>()->PlayerArray)
	{
		ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS);
		if (TDPState && !TDPState->IsHostPlayer() && !TDPState->IsReady())
		{
			Requester->ShowToast(FTDStrings::Get(TEXT("LOBBY_WAITING_HOST")));
			return;
		}
	}

	StartMission();
}

void ATDGameMode::KickPlayerState(ATDPlayerState* Target, ATDPlayerController* Requester)
{
	if (!IsHostController(Requester) || !Target || Target->IsHostPlayer())
	{
		return;
	}

	if (APlayerController* TargetPC = Target->GetPlayerController())
	{
		TargetPC->ClientTravel(TEXT("/Engine/Maps/Entry"), TRAVEL_Absolute);
	}
}

// ---------------------------------------------------------------------------
// Mission
// ---------------------------------------------------------------------------

void ATDGameMode::StartMission()
{
	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!GameState || bMissionActive)
	{
		return;
	}

	CleanupLocation();
	GameState->ServerResetMission();

	LobbyConfig = GameState->GetMissionConfig();
	LobbyConfig.PlayerCount = GameState->PlayerArray.Num();
	LobbyConfig.HostName = HostName;
	MissionSeed = LobbyConfig.Seed != 0 ? LobbyConfig.Seed : FMath::Rand();
	DifficultyProfile = FTDLibrary::DifficultyProfile(LobbyConfig.Difficulty);

	SpawnMissionActors();
	AssignObjectives();

	bMissionActive = true;
	bExtractionStarted = false;
	MissionStartTime = FPlatformTime::Seconds();

	// Rebuild every pawn at the entrance so nobody keeps stale position or state.
	for (APlayerState* PS : GameState->PlayerArray)
	{
		if (ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS))
		{
			TDPState->SetStatus(ETDPlayerStatus::Alive);
			TDPState->SetMissionMoney(0);

			if (ATDPlayerController* PC = Cast<ATDPlayerController>(TDPState->GetPlayerController()))
			{
				if (APawn* OldPawn = PC->GetPawn())
				{
					PC->UnPossess();
					OldPawn->Destroy();
				}
				RestartPlayer(PC);
				PC->StopSpectating();

				if (ATDCharacter* Character = Cast<ATDCharacter>(PC->GetPawn()))
				{
					Character->GrantLoadout(TDPState->GetLoadout());
					Character->ResetForMission();
				}
			}
		}
	}

	GameState->SetPhase(ETDMatchPhase::Preparation);
	GameState->SetPhaseTimeLeft(PreparationSeconds);
	GameState->SetHideEntityIdentity(LobbyConfig.Difficulty == ETDDifficulty::Nightmare);

	if (Builder)
	{
		if (ATDPowerSystem* Power = Builder->GetPowerSystem())
		{
			GameState->SetPowerOnReplicated(Power->IsPowerOn());
		}
	}

	MulticastToastKey(TEXT("PHASE_PREP"));
	UpdateAnnouncements();

	UE_LOG(LogTillDie, Log, TEXT("Mission started on %s with %d players (seed %d)"),
		*FTDLocations::NameOf(LobbyConfig.MapIndex), GameState->PlayerArray.Num(), MissionSeed);
}

void ATDGameMode::SpawnMissionActors()
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	Builder = GetWorld()->SpawnActor<ATDLocationBuilder>(ATDLocationBuilder::StaticClass(), FTransform::Identity, Params);
	if (!Builder)
	{
		UE_LOG(LogTillDie, Error, TEXT("Failed to spawn location builder."));
		return;
	}
	Builder->BuildServer(LobbyConfig.MapIndex, MissionSeed);

	// Pick the entity for this investigation.
	FRandomStream Stream(MissionSeed + 17);
	const TArray<FTDEntityDefinition>& Roster = FTDLibrary::Entities();
	if (Roster.Num() == 0)
	{
		return;
	}
	const FTDEntityDefinition& Chosen = Roster[Stream.RandRange(0, Roster.Num() - 1)];

	Entity = GetWorld()->SpawnActor<ATDEntity>(ATDEntity::StaticClass(), FTransform::Identity, Params);
	if (Entity)
	{
		Entity->InitializeEntity(Chosen.Id, Builder, MissionSeed + 7, LobbyConfig.Difficulty);

		if (ATDGameState* GameState = GetGameState<ATDGameState>())
		{
			GameState->ServerSetEntity(Entity);
			GameState->SetFavouriteRoomFunction(Chosen.FavouriteRoomFunction);
		}

		// Residue the UV light can reveal in the entity's lair.
		Builder->SpawnResidueForRoom(Chosen.FavouriteRoomFunction, 3);
	}
}

void ATDGameMode::AssignObjectives()
{
	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!GameState)
	{
		return;
	}

	TArray<FTDObjective> Objectives;

	auto AddObjective = [&Objectives](ETDObjectiveType Type, int32 Reward, FName Param = NAME_None)
	{
		FTDObjective Objective;
		Objective.Type = Type;
		Objective.DescriptionKey = ObjectiveKey(Type);
		Objective.Reward = Reward;
		Objective.Param = Param;
		Objectives.Add(Objective);
	};

	AddObjective(ETDObjectiveType::FindFavouriteRoom, 40);
	AddObjective(ETDObjectiveType::PhotographEvent, 35);
	AddObjective(ETDObjectiveType::SurviveHunt, 45);

	TArray<ETDObjectiveType> OptionalPool =
	{
		ETDObjectiveType::DetectActivity,
		ETDObjectiveType::RecordTemperature,
		ETDObjectiveType::TriggerInteraction,
		ETDObjectiveType::RestorePower,
		ETDObjectiveType::CleanseRoom,
		ETDObjectiveType::FindObject
	};

	FRandomStream Stream(MissionSeed + 91);
	for (int32 Index = OptionalPool.Num() - 1; Index > 0; --Index)
	{
		OptionalPool.Swap(Index, Stream.RandRange(0, Index));
	}
	AddObjective(OptionalPool[0], 30);
	AddObjective(OptionalPool[1], 30);

	GameState->ServerSetObjectives(Objectives);
}

void ATDGameMode::RequestExtraction(ATDCharacter* Requester)
{
	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!bMissionActive || !GameState || !Requester || !Requester->IsAlive())
	{
		return;
	}

	if (GameState->GetPhase() == ETDMatchPhase::Preparation)
	{
		MulticastToastKey(TEXT("PHASE_INVESTIGATION"));
		return;
	}

	if (!bExtractionStarted)
	{
		bExtractionStarted = true;
		GameState->SetPhase(ETDMatchPhase::Extraction);
		GameState->SetPhaseTimeLeft(ExtractionSeconds);
		MulticastToastKey(TEXT("PHASE_EXTRACTION"));
		MulticastSubtitle(FName(TEXT("HUD_EXIT_HINT")));
	}

	// Mark this player as safely out.
	if (ATDPlayerState* PS = Requester->GetPlayerState<ATDPlayerState>())
	{
		PS->SetStatus(ETDPlayerStatus::Escaped);
	}

	// Move them beside the van and stop them from re-entering the building.
	if (Builder && Builder->GetExitVan())
	{
		const FVector VanLocation = Builder->GetExitVan()->GetActorLocation();
		Requester->SetActorLocation(VanLocation + FVector(280.f, 0.f, 40.f), false, nullptr, ETeleportType::TeleportPhysics);
	}

	// Everyone out or dead? Finish immediately.
	int32 Remaining = 0;
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (ATDPlayerState* TDPState = Cast<ATDPlayerState>(PlayerState))
		{
			if (TDPState->GetStatus() == ETDPlayerStatus::Alive)
			{
				++Remaining;
			}
		}
	}

	if (Remaining == 0)
	{
		EndMission(true);
	}
}

void ATDGameMode::EndMission(bool bExtracted)
{
	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!bMissionActive || !GameState)
	{
		return;
	}

	bMissionActive = false;
	bExtractionStarted = false;

	ApplyRewardsAndResults(bExtracted);

	CleanupLocation();

	PrepareLobby();
	GameState->SetPhase(ETDMatchPhase::Results);
	GameState->SetPhaseTimeLeft(ResultsSeconds);
}

void ATDGameMode::ApplyRewardsAndResults(bool bExtracted)
{
	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!GameState)
	{
		return;
	}

	for (APlayerState* PS : GameState->PlayerArray)
	{
		ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS);
		if (!TDPState)
		{
			continue;
		}

		FTDMissionResult Result = BuildResultFor(TDPState, bExtracted);
		TDPState->SetLastResult(Result);

		if (ATDPlayerController* PC = Cast<ATDPlayerController>(TDPState->GetPlayerController()))
		{
			PC->ClientReceiveResult(Result);
		}
	}
}

FTDMissionResult ATDGameMode::BuildResultFor(ATDPlayerState* PS, bool bExtracted) const
{
	FTDMissionResult Result;
	const ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!PS || !GameState)
	{
		return Result;
	}

	const bool bSurvived = PS->GetStatus() != ETDPlayerStatus::Dead;
	Result.bSurvived = bSurvived;
	Result.EvidenceCount = GameState->GetEvidenceCount();
	Result.EvidenceTotal = 3;

	int32 Completed = 0;
	for (const FTDObjective& Objective : GameState->GetObjectives())
	{
		if (Objective.bCompleted)
		{
			++Completed;
		}
	}
	Result.ObjectivesCompleted = Completed;
	Result.ObjectivesTotal = GameState->GetObjectives().Num();

	const float Scale = DifficultyProfile.RewardScale;
	const float Base = bSurvived ? (bExtracted ? 45.f : 25.f) : 8.f;
	const float Money = (Base + Result.EvidenceCount * 42.f + Completed * 28.f) * Scale;
	Result.Money = FMath::RoundToInt(Money);
	Result.XP = FMath::RoundToInt((25.f + Result.EvidenceCount * 55.f + Completed * 40.f + (bExtracted ? 60.f : 0.f)) * Scale);

	const int32 Score = Result.EvidenceCount * 2 + Completed + (bExtracted ? 3 : 0);
	Result.Rating = Score >= 12 ? TEXT("S") : Score >= 9 ? TEXT("A") : Score >= 6 ? TEXT("B") : Score >= 3 ? TEXT("C") : TEXT("D");

	if (const ATDEntity* CurrentEntity = Entity)
	{
		Result.EntityName = (LobbyConfig.Difficulty == ETDDifficulty::Nightmare)
			? FTDStrings::GetRaw(TEXT("JOURNAL_LOCKED"))
			: CurrentEntity->GetDefinition().DisplayName.ToString();
	}
	else
	{
		Result.EntityName = FTDStrings::GetRaw(TEXT("JOURNAL_LOCKED"));
	}

	return Result;
}

// ---------------------------------------------------------------------------
// Evidence, objectives, power, wards
// ---------------------------------------------------------------------------

void ATDGameMode::ServerRecordEvidence(ETDEvidence Evidence, ATDCharacter* Source)
{
	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!bMissionActive || !GameState || Evidence == ETDEvidence::None)
	{
		return;
	}

	if (GameState->HasEvidence(Evidence))
	{
		return;
	}

	GameState->ServerAddEvidence(Evidence);

	FString EvidenceMessage = FString::Printf(TEXT("%s: %s"),
		*FTDStrings::GetRaw(TEXT("HUD_EVIDENCE")), *FTDLibrary::EvidenceName(Evidence));

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ATDPlayerController* PC = Cast<ATDPlayerController>(*It))
		{
			PC->ShowToast(FText::FromString(EvidenceMessage));
		}
	}

	if (ATDPlayerState* PS = Source ? Source->GetPlayerState<ATDPlayerState>() : nullptr)
	{
		PS->AddMissionMoney(20);
	}

	if (GameState->GetEvidenceCount() >= 3)
	{
		MulticastSubtitle(FName(TEXT("HUD_EXIT_HINT")));
	}

	MulticastCue(FName(TEXT("Evidence")), Source ? Source->GetActorLocation() : FVector::ZeroVector);
}

void ATDGameMode::NotifyObjective(ETDObjectiveType Type, FName Param, ATDCharacter* Source)
{
	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!bMissionActive || !GameState)
	{
		return;
	}
	CompleteObjectiveByType(Type, Param);
}

void ATDGameMode::CompleteObjectiveByType(ETDObjectiveType Type, FName Param)
{
	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!GameState)
	{
		return;
	}

	const TArray<FTDObjective>& Objectives = GameState->GetObjectives();
	for (int32 Index = 0; Index < Objectives.Num(); ++Index)
	{
		if (Objectives[Index].Type != Type || Objectives[Index].bCompleted)
		{
			continue;
		}
		if (!Param.IsNone() && !Objectives[Index].Param.IsNone() && Objectives[Index].Param != Param)
		{
			continue;
		}
		GameState->ServerCompleteObjective(Index);
		MulticastToastKey(TEXT("OBJ_COMPLETE"));
		return;
	}
}

void ATDGameMode::NotifyPowerRestored()
{
	CompleteObjectiveByType(ETDObjectiveType::RestorePower, NAME_None);
	if (ATDGameState* GameState = GetGameState<ATDGameState>())
	{
		GameState->SetPowerOnReplicated(true);
	}
}

void ATDGameMode::ActivateWard(FVector Location, float Radius, float Duration)
{
	FTDWard Ward;
	Ward.Location = Location;
	Ward.Radius = Radius;
	Ward.ExpiresAt = FPlatformTime::Seconds() + Duration;
	Wards.Add(Ward);

	MulticastCue(FName(TEXT("Ward")), Location);
	MulticastSubtitle(FName(TEXT("SUB_WARD")));
}

bool ATDGameMode::IsWarded(FVector Location) const
{
	const double Now = FPlatformTime::Seconds();
	for (const FTDWard& Ward : Wards)
	{
		if (Ward.ExpiresAt > Now && FVector::DistSquared(Ward.Location, Location) < FMath::Square(Ward.Radius))
		{
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Tick / phase flow
// ---------------------------------------------------------------------------

void ATDGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ATDGameState* GameState = GetGameState<ATDGameState>();
	if (!GameState)
	{
		return;
	}

	AnnouncementTimer += DeltaSeconds;
	if (AnnouncementTimer > 2.f)
	{
		AnnouncementTimer = 0.f;
		UpdateAnnouncements();
	}

	// Expire wards.
	const double Now = FPlatformTime::Seconds();
	Wards.RemoveAll([Now](const FTDWard& Ward) { return Ward.ExpiresAt <= Now; });

	const float TimeLeft = GameState->GetPhaseTimeLeft();
	if (TimeLeft > 0.f)
	{
		GameState->SetPhaseTimeLeft(FMath::Max(0.f, TimeLeft - DeltaSeconds));
	}

	switch (GameState->GetPhase())
	{
	case ETDMatchPhase::Preparation:
		if (GameState->GetPhaseTimeLeft() <= 0.f)
		{
			GameState->SetPhase(ETDMatchPhase::Investigation);
			GameState->SetPhaseTimeLeft(0.f);
			MulticastToastKey(TEXT("PHASE_INVESTIGATION"));
			MulticastSubtitle(FName(TEXT("SUB_SAFE")));
		}
		break;

	case ETDMatchPhase::Investigation:
	{
		GameState->SetElapsedSeconds(GameState->GetElapsedSeconds() + DeltaSeconds);

		if (!bMissionActive)
		{
			break;
		}

		int32 Alive = 0;
		int32 Escaped = 0;
		for (APlayerState* PS : GameState->PlayerArray)
		{
			if (const ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS))
			{
				if (TDPState->GetStatus() == ETDPlayerStatus::Alive) { ++Alive; }
				if (TDPState->GetStatus() == ETDPlayerStatus::Escaped) { ++Escaped; }
			}
		}

		if (Escaped > 0 && Alive == 0)
		{
			EndMission(true);
		}
		else if (GameState->PlayerArray.Num() > 0 && Alive == 0 && Escaped == 0)
		{
			EndMission(false);
		}
		break;
	}

	case ETDMatchPhase::Extraction:
	{
		GameState->SetElapsedSeconds(GameState->GetElapsedSeconds() + DeltaSeconds);
		if (GameState->GetPhaseTimeLeft() <= 0.f)
		{
			// Anyone still inside is lost when the van pulls away.
			for (APlayerState* PS : GameState->PlayerArray)
			{
				if (ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS))
				{
					if (TDPState->GetStatus() == ETDPlayerStatus::Alive)
					{
						if (ATDCharacter* Character = GetCharacterFor(TDPState))
						{
							Character->Kill(nullptr, FTDStrings::Get(TEXT("HUD_DEAD")));
						}
					}
				}
			}
			EndMission(true);
		}
		break;
	}

	case ETDMatchPhase::Results:
		if (GameState->GetPhaseTimeLeft() <= 0.f)
		{
			GameState->SetPhase(ETDMatchPhase::Lobby);
			GameState->SetPhaseTimeLeft(0.f);
		}
		break;

	default:
		break;
	}

}

void ATDGameMode::UpdateAnnouncements()
{
	if (UTDGameInstance* GameInstance = GetGameInstance<UTDGameInstance>())
	{
		const ATDGameState* GameState = GetGameState<ATDGameState>();
		const int32 Players = GameState ? GameState->PlayerArray.Num() : 1;
		GameInstance->SetAdvertisedSession(
			FTDLocations::NameOf(LobbyConfig.MapIndex),
			Players,
			FMath::Clamp(LobbyConfig.PlayerCount, 1, TD_MAX_PLAYERS),
			LobbyConfig.Difficulty);
	}
}

// ---------------------------------------------------------------------------
// Cleanup
// ---------------------------------------------------------------------------

void ATDGameMode::CleanupLocation()
{
	TArray<AActor*> ToDestroy;

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor || Actor == Builder)
		{
			continue;
		}
		if (Actor->Tags.Contains(TEXT("TDLobby")) || Actor->IsA(ATDDoor::StaticClass()) || Actor->IsA(ATDRoomLight::StaticClass())
			|| Actor->IsA(ATDLightSwitch::StaticClass()) || Actor->IsA(ATDProp::StaticClass())
			|| Actor->IsA(ATDHidingSpot::StaticClass()) || Actor->IsA(ATDBreakerPanel::StaticClass())
			|| Actor->IsA(ATDExitVan::StaticClass()) || Actor->IsA(ATDChargingStation::StaticClass())
			|| Actor->IsA(ATDPowerSystem::StaticClass()) || Actor->IsA(ATDUVTrace::StaticClass())
			|| Actor->IsA(ATDEquipmentActor::StaticClass()))
		{
			ToDestroy.Add(Actor);
		}
	}

	for (AActor* Actor : ToDestroy)
	{
		Actor->Destroy();
	}

	if (Entity)
	{
		Entity->Destroy();
		Entity = nullptr;
	}
	if (Builder)
	{
		Builder->Destroy();
		Builder = nullptr;
	}

	Wards.Reset();

	if (ATDGameState* GameState = GetGameState<ATDGameState>())
	{
		GameState->ServerSetEntity(nullptr);
	}
}

// ---------------------------------------------------------------------------
// Effects
// ---------------------------------------------------------------------------

void ATDGameMode::MulticastCue_Implementation(FName Cue, FVector Location)
{
	TDAudio::PlayCueAt(GetWorld(), Cue, Location);
}

void ATDGameMode::MulticastSubtitle_Implementation(FName Key)
{
	if (ATDGameState* GameState = GetGameState<ATDGameState>())
	{
		GameState->ServerShowSubtitle(Key);
	}
}

void ATDGameMode::MulticastToastKey_Implementation(FName Key)
{
	const FText Message = FTDStrings::Get(*Key.ToString());
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ATDPlayerController* PC = Cast<ATDPlayerController>(*It))
		{
			PC->ShowToast(Message);
		}
	}
}
