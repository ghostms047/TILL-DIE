#include "TillDieGameInstance.h"
#include "TillDie.h"
#include "TillDieSaveGame.h"
#include "TillDieStrings.h"
#include "TillDieRegistry.h"
#include "TillDieLocations.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CoreDelegates.h"
#include "Misc/App.h"
#include "Scalability.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "IPAddress.h"
#include "Common/UdpSocketBuilder.h"
#include "Common/UdpSocketReceiver.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"

DEFINE_LOG_CATEGORY_STATIC(LogTillDieNet, Log, All);

// ---------------------------------------------------------------------------
// LAN beacon: UDP broadcast advertising, session listening and ping reply.
// Everything runs on the local network only; no internet services are used.
// ---------------------------------------------------------------------------

namespace
{
	constexpr int32 TD_BEACON_BUFFER = 512;

	FString SanitizeField(const FString& In)
	{
		FString Out = In;
		Out.ReplaceInline(TEXT("|"), TEXT("_"));
		Out.ReplaceInline(TEXT("\n"), TEXT(" "));
		Out.ReplaceInline(TEXT("\r"), TEXT(" "));
		return Out.Left(96);
	}

	FString BuildPayloadString(const FString& HostName, const FString& MapName, int32 Players, int32 MaxPlayers, uint8 Difficulty)
	{
		return FString::Printf(TEXT("TILLDIE|%d|%s|%s|%d|%d|%d|%d|%s"),
			TD_BEACON_PROTOCOL,
			*SanitizeField(HostName),
			*SanitizeField(MapName),
			Players,
			MaxPlayers,
			static_cast<int32>(Difficulty),
			TD_GAME_PORT,
			*SanitizeField(FApp::GetBuildVersion()));
	}
}

/** Host-side: advertises the lobby over UDP broadcast and listens for ping requests. */
class FTDLanPingResponder
{
public:
	void Start()
	{
		if (Socket)
		{
			return;
		}

		Socket = FUdpSocketBuilder(TEXT("TillDiePingReply"))
			.AsNonBlocking()
			.AsReusable()
			.BoundToPort(TD_BEACON_PORT + 1)
			.Build();

		if (!Socket)
		{
			UE_LOG(LogTillDieNet, Warning, TEXT("Could not bind ping responder on port %d"), TD_BEACON_PORT + 1);
			return;
		}

		Receiver = MakeUnique<FUdpSocketReceiver>(Socket, FTimespan::FromMilliseconds(100), TEXT("TillDiePingReply"));
		Receiver->OnDataReceived().BindRaw(this, &FTDLanPingResponder::OnData);
		Receiver->Start();
	}

	void Stop()
	{
		if (Receiver)
		{
			Receiver->Stop();
			Receiver.Reset();
		}
		if (Socket)
		{
			Socket->Close();
			ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Socket);
			Socket = nullptr;
		}
	}

	~FTDLanPingResponder() { Stop(); }

private:
	void OnData(const FArrayReaderPtr& Data, const FIPv4Endpoint& From)
	{
		if (!Data.IsValid() || !Socket)
		{
			return;
		}

		FString Message;
		*Data << Message;

		if (!Message.StartsWith(TEXT("TD_PING|")))
		{
			return;
		}

		const FString Nonce = Message.Mid(8, 16);
		const FString Reply = FString::Printf(TEXT("TD_PONG|%s"), *Nonce);
		const FTCHARToUTF8 Utf8(*Reply);
		int32 Sent = 0;
		TSharedRef<FInternetAddr> Target = From.ToInternetAddr();
		Target->SetPort(From.Port);
		Socket->SendTo(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length(), Sent, *Target);
	}

	FSocket* Socket = nullptr;
	TUniquePtr<FUdpSocketReceiver> Receiver;
};

/** Runs on every device: broadcasts our lobby (host) and collects other lobbies (client). */
class FTDLanBeacon
{
public:
	void Start(TFunction<FString()> InPayloadBuilder)
	{
		PayloadBuilder = MoveTemp(InPayloadBuilder);

		if (!Sender)
		{
			Sender = FUdpSocketBuilder(TEXT("TillDieBeaconSend"))
				.AsNonBlocking()
				.AsReusable()
				.WithBroadcast()
				.Build();
		}

		if (!ReceiverSocket)
		{
			ReceiverSocket = FUdpSocketBuilder(TEXT("TillDieBeaconRecv"))
				.AsNonBlocking()
				.AsReusable()
				.BoundToPort(TD_BEACON_PORT)
				.Build();
		}

		if (ReceiverSocket && !Receiver)
		{
			Receiver = MakeUnique<FUdpSocketReceiver>(ReceiverSocket, FTimespan::FromMilliseconds(100), TEXT("TillDieBeaconRecv"));
			Receiver->OnDataReceived().BindRaw(this, &FTDLanBeacon::OnData);
			Receiver->Start();
		}

		if (!TickerHandle.IsValid())
		{
			TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FTDLanBeacon::Tick), 1.0f);
		}
	}

	void Stop()
	{
		if (TickerHandle.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
			TickerHandle.Reset();
		}
		if (Receiver)
		{
			Receiver->Stop();
			Receiver.Reset();
		}
		if (Sender)
		{
			Sender->Close();
			ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Sender);
			Sender = nullptr;
		}
		if (ReceiverSocket)
		{
			ReceiverSocket->Close();
			ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(ReceiverSocket);
			ReceiverSocket = nullptr;
		}
		SessionHandler = nullptr;
		PongHandler = nullptr;
	}

	~FTDLanBeacon() { Stop(); }

	void SetBroadcasting(bool bInBroadcasting) { bBroadcasting = bInBroadcasting; }
	void SetPayloadBuilder(TFunction<FString()> InPayloadBuilder) { PayloadBuilder = MoveTemp(InPayloadBuilder); }

	void SendPing(const FString& HostAddress, uint32 Nonce)
	{
		if (!ReceiverSocket)
		{
			return;
		}

		FIPv4Address Address;
		FIPv4Address::Parse(HostAddress, Address);
		TSharedRef<FInternetAddr> Target = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
		Target->SetIp(Address.Value);
		Target->SetPort(TD_BEACON_PORT + 1);

		const FString Message = FString::Printf(TEXT("TD_PING|%u"), Nonce);
		const FTCHARToUTF8 Utf8(*Message);
		int32 Sent = 0;
		ReceiverSocket->SendTo(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length(), Sent, *Target);
	}

	TFunction<void(const FTDSessionInfo&)> SessionHandler;
	TFunction<void(uint32 Nonce)> PongHandler;

private:
	bool Tick(float DeltaSeconds)
	{
		if (bBroadcasting && Sender && PayloadBuilder)
		{
			const FString Payload = PayloadBuilder();
			const FTCHARToUTF8 Utf8(*Payload);

			TSharedRef<FInternetAddr> Broadcast = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
			bool bValid = false;
			Broadcast->SetIp(TEXT("255.255.255.255"), bValid);
			Broadcast->SetPort(TD_BEACON_PORT);

			int32 Sent = 0;
			Sender->SendTo(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length(), Sent, *Broadcast);
		}
		return true;
	}

	void OnData(const FArrayReaderPtr& Data, const FIPv4Endpoint& From)
	{
		if (!Data.IsValid())
		{
			return;
		}

		FString Message;
		*Data << Message;

		if (Message.StartsWith(TEXT("TD_PONG|")))
		{
			const uint32 Nonce = FCString::Strtoui64(*Message.Mid(8, 16), nullptr, 10);
			if (PongHandler)
			{
				PongHandler(Nonce);
			}
			return;
		}

		if (!Message.StartsWith(TEXT("TILLDIE|")))
		{
			return;
		}

		TArray<FString> Fields;
		Message.ParseIntoArray(Fields, TEXT("|"), true);
		if (Fields.Num() < 9 || FCString::Atoi(*Fields[1]) != TD_BEACON_PROTOCOL)
		{
			return;
		}

		FTDSessionInfo Info;
		Info.HostName = Fields[2];
		Info.MapName = Fields[3];
		Info.Players = FCString::Atoi(*Fields[4]);
		Info.MaxPlayers = FCString::Atoi(*Fields[5]);
		Info.Difficulty = static_cast<uint8>(FMath::Clamp(FCString::Atoi(*Fields[6]), 0, 3));
		Info.Port = Fields.Num() > 7 ? FCString::Atoi(*Fields[7]) : TD_GAME_PORT;
		Info.BuildId = Fields.Num() > 8 ? Fields[8] : FString();
		Info.Address = From.Address.ToString();
		Info.LastSeenSeconds = FPlatformTime::Seconds();

		if (SessionHandler)
		{
			SessionHandler(Info);
		}
	}

	FSocket* Sender = nullptr;
	FSocket* ReceiverSocket = nullptr;
	TUniquePtr<FUdpSocketReceiver> Receiver;
	FTSTicker::FDelegateHandle TickerHandle;
	TFunction<FString()> PayloadBuilder;
	bool bBroadcasting = false;
};

// ---------------------------------------------------------------------------
// UTDGameInstance
// ---------------------------------------------------------------------------

UTDGameInstance::UTDGameInstance()
{
}

void UTDGameInstance::Init()
{
	Super::Init();
	LoadProfile();
	FTDStrings::SetLanguage(Settings.Language);
	BindApplicationDelegates();
	StartLanDiscovery();

	UE_LOG(LogTillDieNet, Log, TEXT("TILL DIE initialised. Local IP: %s"), *GetLocalIPv4());
}

void UTDGameInstance::OnStart()
{
	Super::OnStart();
	ApplySettingsToEngine();
}

void UTDGameInstance::Shutdown()
{
	StopAdvertising();
	StopLanDiscovery();
	StopPingResponder();
	UnbindApplicationDelegates();

	if (IsHosting())
	{
		SaveProfile();
	}

	Super::Shutdown();
}

// ------------------------------------------------------------------ profile

void UTDGameInstance::LoadProfile()
{
	UTDSaveGame* Loaded = Cast<UTDSaveGame>(UGameplayStatics::LoadGameFromSlot(UTDSaveGame::SlotName(), 0));
	if (!Loaded || Loaded->SaveVersion > UTDSaveGame::CurrentVersion)
	{
		Profile = FTDPlayerSaveData();
		Settings = FTDProfileSettings();
		Settings.Language = FTDStrings::GetLanguage();
		SaveProfile();
		return;
	}

	Profile = Loaded->Player;
	Settings = Loaded->Settings;
	if (Settings.Language.IsEmpty())
	{
		Settings.Language = TEXT("en");
	}
}

void UTDGameInstance::SaveProfile()
{
	UTDSaveGame* Save = Cast<UTDSaveGame>(UGameplayStatics::CreateSaveGameObject(UTDSaveGame::StaticClass()));
	if (!Save)
	{
		UE_LOG(LogTillDieNet, Error, TEXT("Could not create save game object."));
		return;
	}

	Save->SaveVersion = UTDSaveGame::CurrentVersion;
	Save->Player = Profile;
	Save->Settings = Settings;
	Save->SavedAtUtc = FDateTime::UtcNow().ToIso8601();
	UGameplayStatics::SaveGameToSlot(Save, UTDSaveGame::SlotName(), 0);
}

void UTDGameInstance::ResetProfile()
{
	Profile = FTDPlayerSaveData();
	SaveProfile();
}

void UTDGameInstance::ApplySettingsToEngine()
{
	FTDStrings::SetLanguage(Settings.Language);

	// Scalability is applied through the engine's quality level API so that the
	// renderer picks consistent settings on mobile and desktop.
	Scalability::FQualityLevels Levels = Scalability::GetQualityLevels();
	Levels.SetFromSingleQualityLevel(FMath::Clamp(Settings.Quality, 0, 3));
	Levels.ShadowQuality = FMath::Clamp(Settings.ShadowQuality, 0, 3);
	Levels.EffectsQuality = FMath::Clamp(Settings.EffectsQuality, 0, 3);
	Levels.ViewDistanceQuality = FMath::Clamp(Settings.ViewDistanceQuality, 0, 3);
	Levels.PostProcessQuality = FMath::Clamp(Settings.Quality, 0, 3);
	Levels.TextureQuality = FMath::Clamp(Settings.Quality, 0, 3);
	Scalability::SetQualityLevels(Levels);

	if (GEngine)
	{
		GEngine->Exec(nullptr, *FString::Printf(TEXT("t.MaxFPS %d"), FMath::Clamp(Settings.FrameRateLimit, 20, 120)));
		GEngine->Exec(nullptr, *FString::Printf(TEXT("r.ScreenPercentage %d"), FMath::Clamp(FMath::RoundToInt(Settings.ResolutionScale), 50, 100)));
		GEngine->Exec(nullptr, *FString::Printf(TEXT("r.MobileContentScaleFactor %.2f"),
			FMath::Clamp(Settings.ResolutionScale / 100.f, 0.5f, 1.f)));

		if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
		{
			UserSettings->SetFrameRateLimit(static_cast<float>(Settings.FrameRateLimit));
			UserSettings->ApplySettings(false);
		}
	}

	SaveProfile();
}

int32 UTDGameInstance::GetXPForLevel(int32 Level) const
{
	const int32 ClampedLevel = FMath::Max(1, Level);
	return 250 * ClampedLevel * (ClampedLevel + 1) / 2;
}

void UTDGameInstance::AddXP(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	Profile.XP += Amount;
	while (Profile.XP >= GetXPForLevel(Profile.Level + 1) && Profile.Level < 99)
	{
		++Profile.Level;
	}
	SaveProfile();
}

void UTDGameInstance::AddMoney(int32 Amount)
{
	if (Amount == 0)
	{
		return;
	}
	Profile.Money = FMath::Max(0, Profile.Money + Amount);
	if (Amount > 0)
	{
		Profile.MoneyEarned += Amount;
	}
	SaveProfile();
}

bool UTDGameInstance::SpendMoney(int32 Amount)
{
	if (Amount <= 0 || Profile.Money < Amount)
	{
		return false;
	}
	Profile.Money -= Amount;
	SaveProfile();
	return true;
}

int32 UTDGameInstance::GetTier(ETDEquipment Equipment) const
{
	if (const int32* Tier = Profile.EquipmentTiers.Find(static_cast<uint8>(Equipment)))
	{
		return *Tier;
	}
	return 0;
}

int32 UTDGameInstance::GetPriceForNextTier(ETDEquipment Equipment) const
{
	const int32 NextTier = GetTier(Equipment) + 1;
	const FTDEquipmentInfo* Info = FTDLibrary::FindEquipment(Equipment);
	if (!Info || NextTier > Info->MaxTier)
	{
		return 0;
	}
	if (NextTier == 1)
	{
		return Info->BasePrice;
	}
	return FTDLibrary::UpgradePrice(Equipment, NextTier);
}

bool UTDGameInstance::PurchaseOrUpgrade(ETDEquipment Equipment)
{
	const int32 Price = GetPriceForNextTier(Equipment);
	if (Price <= 0 || !SpendMoney(Price))
	{
		return false;
	}

	const int32 NewTier = GetTier(Equipment) + 1;
	Profile.EquipmentTiers.Add(static_cast<uint8>(Equipment), NewTier);
	SaveProfile();
	return true;
}

void UTDGameInstance::SetPlayerName(const FString& NewName)
{
	Settings.PlayerName = NewName.Left(24).IsEmpty() ? TEXT("Investigator") : NewName.Left(24);
	SaveProfile();
}

void UTDGameInstance::SetLanguage(const FString& LanguageCode)
{
	Settings.Language = LanguageCode.StartsWith(TEXT("fa")) ? TEXT("fa") : TEXT("en");
	FTDStrings::SetLanguage(Settings.Language);
	SaveProfile();
}

// ---------------------------------------------------------------------- LAN

bool UTDGameInstance::IsListeningServer() const
{
	if (UWorld* World = GetWorld())
	{
		return World->GetNetMode() == NM_ListenServer || World->GetNetMode() == NM_DedicatedServer;
	}
	return false;
}

bool UTDGameInstance::StartHosting(uint8 MapIndex, ETDDifficulty Difficulty, int32 MaxPlayers)
{
	if (!GetWorld())
	{
		return false;
	}

	PendingHostConfig.MapIndex = MapIndex;
	PendingHostConfig.Difficulty = Difficulty;
	PendingHostConfig.PlayerCount = FMath::Clamp(MaxPlayers, 1, TD_MAX_PLAYERS);
	PendingHostConfig.HostName = GetPlayerName();
	PendingHostConfig.Seed = FMath::Rand();
	bHasPendingHost = true;

	// Keep the advertised map name in sync with the chosen location.
	{
		FString MapName;
		if (const FTDLocationDef* Location = FTDLocations::Get(MapIndex))
		{
			AdvertisedMap = Location->DisplayName.ToString();
		}
	}

	AdvertisedDifficulty = Difficulty;
	AdvertisedPlayers = 1;
	AdvertisedMaxPlayers = FMath::Clamp(MaxPlayers, 1, TD_MAX_PLAYERS);

	// Listen-server travel. The generated location is built at runtime, so the
	// same lightweight entry map is reused for the menu and for every mission.
	StopAdvertising();
	bHosting = true;
	const FString TravelURL = FString::Printf(TEXT("/Engine/Maps/Entry?listen?MaxPlayers=%d"), AdvertisedMaxPlayers);
	GetWorld()->ServerTravel(TravelURL, false);

	StartBeacon();
	return true;
}

bool UTDGameInstance::JoinByIP(const FString& Address)
{
	FString CleanAddress = Address.TrimStartAndEnd();
	if (CleanAddress.IsEmpty())
	{
		ToastKey(TEXT("JOIN_FAILED"));
		return false;
	}

	CleanAddress.ReplaceInline(TEXT(" "), TEXT(""));
	if (!CleanAddress.Contains(TEXT(":")))
	{
		CleanAddress += FString::Printf(TEXT(":%d"), TD_GAME_PORT);
	}

	APlayerController* PC = GetFirstLocalPlayerController();
	if (!PC)
	{
		return false;
	}

	StopAdvertising();
	UE_LOG(LogTillDieNet, Log, TEXT("Joining LAN host at %s"), *CleanAddress);
	PC->ClientTravel(CleanAddress, TRAVEL_Absolute);
	return true;
}

void UTDGameInstance::ReturnToMenu()
{
	StopAdvertising();

	if (UWorld* World = GetWorld())
	{
		if (World->GetNetMode() != NM_Standalone)
		{
			World->ServerTravel(TEXT("/Engine/Maps/Entry"), false);
		}
	}
}

void UTDGameInstance::StartLanDiscovery()
{
	StartBeacon();
}

void UTDGameInstance::StopLanDiscovery()
{
	StopAdvertising();
	if (Beacon)
	{
		Beacon->SessionHandler = nullptr;
		Beacon->PongHandler = nullptr;
		Beacon->Stop();
	}

	if (PingTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(PingTickerHandle);
		PingTickerHandle.Reset();
	}
	if (PruneTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(PruneTickerHandle);
		PruneTickerHandle.Reset();
	}
}

void UTDGameInstance::StartBeacon()
{
	if (!Beacon)
	{
		Beacon = MakeShared<FTDLanBeacon>();
	}

	Beacon->SessionHandler = [this](const FTDSessionInfo& Info)
	{
		// Ignore our own broadcast.
		if (Info.Address == GetLocalIPv4() && IsHosting())
		{
			return;
		}

		FTDSessionInfo& Existing = SessionMap.FindOrAdd(Info.Address);
		const int32 ExistingPing = Existing.PingMs;
		Existing = Info;
		Existing.PingMs = ExistingPing;
		Existing.LastSeenSeconds = FPlatformTime::Seconds();
		RebuildSessionList();
		OnSessionsUpdated.Broadcast();
	};

	Beacon->PongHandler = [this](uint32 Nonce)
	{
		if (const FString* Address = PendingPings.Find(Nonce))
		{
			if (FTDSessionInfo* Session = SessionMap.Find(*Address))
			{
				const double SentAt = PendingPingTimes.FindRef(Nonce);
				Session->PingMs = FMath::Clamp(FMath::RoundToInt((FPlatformTime::Seconds() - SentAt) * 1000.0), 1, 2000);
				OnSessionsUpdated.Broadcast();
			}
			PendingPings.Remove(Nonce);
			PendingPingTimes.Remove(Nonce);
		}
	};

	Beacon->Start([this]()
	{
		return BuildPayloadString(GetPlayerName(), AdvertisedMap, AdvertisedPlayers, AdvertisedMaxPlayers, static_cast<uint8>(AdvertisedDifficulty));
	});

	if (!PingTickerHandle.IsValid())
	{
		PingTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float)
		{
			SendPings();
			return true;
		}), 2.0f);
	}

	if (!PruneTickerHandle.IsValid())
	{
		PruneTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float)
		{
			PruneSessions();
			return true;
		}), 1.0f);
	}
}

void UTDGameInstance::StartPingResponder()
{
	if (!PingResponder)
	{
		PingResponder = MakeShared<FTDLanPingResponder>();
	}
	PingResponder->Start();
}

void UTDGameInstance::StopPingResponder()
{
	if (PingResponder)
	{
		PingResponder->Stop();
		PingResponder.Reset();
	}
}

void UTDGameInstance::SetAdvertisedSession(const FString& MapName, int32 Players, int32 MaxPlayers, ETDDifficulty Difficulty)
{
	AdvertisedMap = MapName;
	AdvertisedPlayers = FMath::Max(1, Players);
	AdvertisedMaxPlayers = FMath::Clamp(MaxPlayers, 1, TD_MAX_PLAYERS);
	AdvertisedDifficulty = Difficulty;

	if (Beacon)
	{
		Beacon->SetBroadcasting(IsHosting());
	}

	if (IsHosting())
	{
		StartPingResponder();
	}
}

void UTDGameInstance::StopAdvertising()
{
	bHosting = false;
	if (Beacon)
	{
		Beacon->SetBroadcasting(false);
	}
	StopPingResponder();
}

void UTDGameInstance::SendPings()
{
	if (!Beacon || GetWorld() == nullptr)
	{
		return;
	}

	const double Now = FPlatformTime::Seconds();
	if (Now - LastPingSeconds < 1.5)
	{
		return;
	}
	LastPingSeconds = Now;

	for (TPair<FString, FTDSessionInfo>& Pair : SessionMap)
	{
		const uint32 Nonce = NextPingNonce++;
		PendingPings.Add(Nonce, Pair.Key);
		PendingPingTimes.Add(Nonce, Now);
		Beacon->SendPing(Pair.Key, Nonce);
	}

	// Drop stale nonces so the map cannot grow unbounded.
	if (PendingPings.Num() > 64)
	{
		PendingPings.Empty();
		PendingPingTimes.Empty();
	}
}

void UTDGameInstance::PruneSessions()
{
	const double Now = FPlatformTime::Seconds();
	bool bChanged = false;

	for (auto It = SessionMap.CreateIterator(); It; ++It)
	{
		if (Now - It.Value().LastSeenSeconds > 5.0 && !It.Value().Address.IsEmpty())
		{
			It.RemoveCurrent();
			bChanged = true;
		}
	}

	if (bChanged)
	{
		RebuildSessionList();
		OnSessionsUpdated.Broadcast();
	}
}

void UTDGameInstance::RebuildSessionList()
{
	Sessions.Reset();
	SessionMap.GenerateValueArray(Sessions);
	Sessions.Sort([](const FTDSessionInfo& A, const FTDSessionInfo& B)
	{
		return A.HostName < B.HostName;
	});
}

FString UTDGameInstance::GetLocalIPv4() const
{
	TArray<TSharedPtr<FInternetAddr>> Addresses;
	if (ISocketSubsystem* SocketSub = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
	{
		SocketSub->GetLocalAdapterAddresses(Addresses);
		for (const TSharedPtr<FInternetAddr>& Address : Addresses)
		{
			if (Address.IsValid() && Address->GetRawIp() != 0x0100007F) // skip loopback
			{
				return Address->ToString(false);
			}
		}
	}
	return TEXT("127.0.0.1");
}

bool UTDGameInstance::ConsumePendingHost(FTDMissionConfig& OutConfig)
{
	if (!bHasPendingHost)
	{
		return false;
	}

	OutConfig = PendingHostConfig;
	bHasPendingHost = false;
	return true;
}

void UTDGameInstance::Toast(const FText& Message)
{
	UE_LOG(LogTillDieNet, Log, TEXT("[Toast] %s"), *Message.ToString());
	OnToast.Broadcast(Message);
}

void UTDGameInstance::ToastKey(const TCHAR* Key)
{
	Toast(FTDStrings::Get(Key));
}

// ---------------------------------------------------------- app lifecycle

void UTDGameInstance::BindApplicationDelegates()
{
	if (!BackgroundDelegateHandle.IsValid())
	{
		BackgroundDelegateHandle = FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &UTDGameInstance::HandleAppBackground);
	}
	if (!ForegroundDelegateHandle.IsValid())
	{
		ForegroundDelegateHandle = FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddUObject(this, &UTDGameInstance::HandleAppForeground);
	}
}

void UTDGameInstance::UnbindApplicationDelegates()
{
	if (BackgroundDelegateHandle.IsValid())
	{
		FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(BackgroundDelegateHandle);
		BackgroundDelegateHandle.Reset();
	}
	if (ForegroundDelegateHandle.IsValid())
	{
		FCoreDelegates::ApplicationHasEnteredForegroundDelegate.Remove(ForegroundDelegateHandle);
		ForegroundDelegateHandle.Reset();
	}
}

void UTDGameInstance::HandleAppBackground()
{
	bAppBackgrounded = true;

	// Pausing the world on the host would freeze clients; instead lower the tick
	// rate and let the engine throttle rendering. Clients simply pause locally.
	SaveProfile();

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (World->GetNetMode() == NM_Standalone || World->GetNetMode() == NM_Client)
			{
				PC->SetPause(true);
			}
		}
	}
}

void UTDGameInstance::HandleAppForeground()
{
	bAppBackgrounded = false;

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			PC->SetPause(false);
		}
	}
}
