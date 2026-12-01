#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Containers/Ticker.h"
#include "TillDieTypes.h"
#include "TillDieGameInstance.generated.h"

class UTDSaveGame;

DECLARE_MULTICAST_DELEGATE(FTDOnSessionsUpdated);
DECLARE_MULTICAST_DELEGATE_OneParam(FTDOnToast, const FText& /*Message*/);

/**
 * Survives level travel. Owns the local profile, user settings and the
 * internet-free LAN discovery/hosting layer.
 *
 * Networking model: the host runs a listen server; clients connect by IP (or by
 * picking a session discovered over UDP broadcast). No master server, no accounts.
 */
UCLASS()
class TILLDIE_API UTDGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UTDGameInstance();

	virtual void Init() override;
	virtual void Shutdown() override;
	virtual void OnStart() override;

	// ---------------------------------------------------------------- profile
	UPROPERTY(BlueprintReadOnly, Category = "Profile") FTDPlayerSaveData Profile;
	UPROPERTY(BlueprintReadOnly, Category = "Profile") FTDProfileSettings Settings;

	void LoadProfile();
	void SaveProfile();
	void ResetProfile();
	/** Applies graphics/audio settings to the running engine. */
	void ApplySettingsToEngine();

	int32 GetMoney() const { return Profile.Money; }
	bool SpendMoney(int32 Amount);
	void AddMoney(int32 Amount);
	void AddXP(int32 Amount);
	/** XP curve: level N needs 250 * N * (N+1) / 2 total XP. */
	int32 GetXPForLevel(int32 Level) const;
	int32 GetTier(ETDEquipment Equipment) const;
	bool PurchaseOrUpgrade(ETDEquipment Equipment);
	int32 GetPriceForNextTier(ETDEquipment Equipment) const;

	FString GetPlayerName() const { return Settings.PlayerName; }
	void SetPlayerName(const FString& NewName);
	void SetLanguage(const FString& LanguageCode);

	// ------------------------------------------------------------------- LAN
	/** Hosts a lobby (listen server) on the LAN and begins broadcasting it. */
	bool StartHosting(uint8 MapIndex, ETDDifficulty Difficulty, int32 MaxPlayers);
	/** Joins a host by IPv4 address (with optional :port). */
	bool JoinByIP(const FString& Address);
	/** Stops broadcasting, disconnects clients and returns to the main menu. */
	void ReturnToMenu();

	void StartLanDiscovery();
	void StopLanDiscovery();
	void SetAdvertisedSession(const FString& MapName, int32 Players, int32 MaxPlayers, ETDDifficulty Difficulty);
	void StopAdvertising();

	const TArray<FTDSessionInfo>& GetSessions() const { return Sessions; }
	bool IsHosting() const { return bHosting; }
	bool IsListeningServer() const;

	/** Saved before travel so the new world's GameMode can pick it up. */
	FTDMissionConfig PendingHostConfig;
	bool ConsumePendingHost(FTDMissionConfig& OutConfig);

	FTDOnSessionsUpdated OnSessionsUpdated;
	FTDOnToast OnToast;

	void Toast(const FText& Message);
	void ToastKey(const TCHAR* Key);

	FString GetLocalIPv4() const;

	// ------------------------------------------------------- app lifecycle
	/** Called from Android focus/background events through the engine delegate. */
	void HandleAppBackground();
	void HandleAppForeground();
	bool IsAppInBackground() const { return bAppBackgrounded; }

protected:
	void BindApplicationDelegates();
	void UnbindApplicationDelegates();

private:
	void StartBeacon();
	void StartPingResponder();
	void StopPingResponder();
	void SendPings();
	void PruneSessions();
	void RebuildSessionList();

	TArray<FTDSessionInfo> Sessions;
	/** Keyed by host address, refreshed by beacon broadcasts. */
	TMap<FString, FTDSessionInfo> SessionMap;
	/** Outstanding ping nonces, so pongs can be attributed to a host. */
	TMap<uint32, FString> PendingPings;
	TMap<uint32, double> PendingPingTimes;
	uint32 NextPingNonce = 1;
	double LastPingSeconds = 0.0;

	TSharedPtr<class FTDLanBeacon> Beacon;
	TSharedPtr<class FTDLanPingResponder> PingResponder;
	FTSTicker::FDelegateHandle PingTickerHandle;
	FTSTicker::FDelegateHandle PruneTickerHandle;

	bool bHosting = false;
	bool bHasPendingHost = false;
	bool bAppBackgrounded = false;
	FString AdvertisedMap = TEXT("Maple Street House");
	int32 AdvertisedPlayers = 1;
	int32 AdvertisedMaxPlayers = TD_MAX_PLAYERS;
	ETDDifficulty AdvertisedDifficulty = ETDDifficulty::Standard;

	FDelegateHandle BackgroundDelegateHandle;
	FDelegateHandle ForegroundDelegateHandle;
};
