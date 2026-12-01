#pragma once

#include "CoreMinimal.h"
#include "TillDieTypes.generated.h"

/** High level match flow, replicated through ATDGameState. */
UENUM(BlueprintType)
enum class ETDMatchPhase : uint8
{
	Lobby			UMETA(DisplayName = "Lobby"),
	Preparation		UMETA(DisplayName = "Preparation"),
	Investigation	UMETA(DisplayName = "Investigation"),
	Extraction		UMETA(DisplayName = "Extraction"),
	Results			UMETA(DisplayName = "Results")
};

/** Evidence categories. Each entity has a unique set of three. */
UENUM(BlueprintType)
enum class ETDEvidence : uint8
{
	None				UMETA(DisplayName = "None"),
	Electromagnetic		UMETA(DisplayName = "Electromagnetic Anomaly"),
	Freezing			UMETA(DisplayName = "Freezing Cold"),
	SpectralWriting		UMETA(DisplayName = "Spectral Writing"),
	UVResidue			UMETA(DisplayName = "UV Residue"),
	Apparition			UMETA(DisplayName = "Apparition"),
	VoiceResponse		UMETA(DisplayName = "Voice Response"),
	MotionAnomaly		UMETA(DisplayName = "Motion Anomaly"),
	Distortion			UMETA(DisplayName = "Electronic Distortion"),
	Disturbance			UMETA(DisplayName = "Kinetic Disturbance"),
	Count				UMETA(Hidden)
};
constexpr int32 TD_EVIDENCE_COUNT = static_cast<int32>(ETDEvidence::Count) - 1;

/** Journal marking for an evidence type. */
UENUM(BlueprintType)
enum class ETDEvidenceMark : uint8
{
	Unknown		UMETA(DisplayName = "Unknown"),
	Possible	UMETA(DisplayName = "Possible"),
	Confirmed	UMETA(DisplayName = "Confirmed"),
	RuledOut	UMETA(DisplayName = "Ruled Out")
};

/** Entity AI states (spec section 14). */
UENUM(BlueprintType)
enum class ETDEntityState : uint8
{
	Dormant			UMETA(DisplayName = "Dormant"),
	Roaming			UMETA(DisplayName = "Roaming"),
	Investigating	UMETA(DisplayName = "Investigating"),
	Interacting		UMETA(DisplayName = "Interacting"),
	Manifesting		UMETA(DisplayName = "Manifesting"),
	Aggressive		UMETA(DisplayName = "Aggressive"),
	HuntPrep		UMETA(DisplayName = "Hunt Preparation"),
	Hunting			UMETA(DisplayName = "Hunting"),
	Cooldown		UMETA(DisplayName = "Cooldown")
};

/** Behavioural archetype. Drives event weighting, movement and hunts. */
UENUM(BlueprintType)
enum class ETDEntityTrait : uint8
{
	Lurker			UMETA(DisplayName = "Lurker"),
	Darkness		UMETA(DisplayName = "Darkness Bound"),
	Technophile		UMETA(DisplayName = "Electromagnetic"),
	Wanderer		UMETA(DisplayName = "Wanderer"),
	Territorial		UMETA(DisplayName = "Territorial"),
	Isolator		UMETA(DisplayName = "Isolation Hunter"),
	Deceiver		UMETA(DisplayName = "Deceiver"),
	Aggressor		UMETA(DisplayName = "Aggressor"),
	Mirror			UMETA(DisplayName = "Mirror"),
	Witness			UMETA(DisplayName = "Witness")
};

UENUM(BlueprintType)
enum class ETDDifficulty : uint8
{
	Beginner	UMETA(DisplayName = "Beginner"),
	Standard	UMETA(DisplayName = "Standard"),
	Advanced	UMETA(DisplayName = "Advanced"),
	Nightmare	UMETA(DisplayName = "Nightmare")
};

UENUM(BlueprintType)
enum class ETDEquipment : uint8
{
	None				UMETA(DisplayName = "None"),
	EMFReader			UMETA(DisplayName = "EMF Reader"),
	Thermometer			UMETA(DisplayName = "Thermometer"),
	UVLight				UMETA(DisplayName = "UV Light"),
	SpiritBox			UMETA(DisplayName = "Echo Box"),
	WritingBook			UMETA(DisplayName = "Spectral Notebook"),
	PhotoCamera			UMETA(DisplayName = "Photo Camera"),
	VideoCamera			UMETA(DisplayName = "Video Camera"),
	MotionSensor		UMETA(DisplayName = "Motion Sensor"),
	SoundSensor			UMETA(DisplayName = "Sound Sensor"),
	Flashlight			UMETA(DisplayName = "Flashlight"),
	StrongFlashlight	UMETA(DisplayName = "High-Power Flashlight"),
	Tripod				UMETA(DisplayName = "Tripod"),
	WardCharm			UMETA(DisplayName = "Ward Charm"),
	Count				UMETA(Hidden)
};
constexpr int32 TD_EQUIPMENT_COUNT = static_cast<int32>(ETDEquipment::Count) - 1;

UENUM(BlueprintType)
enum class ETDLocation : uint8
{
	SuburbanHouse	UMETA(DisplayName = "Maple Street House"),
	AbandonedHouse	UMETA(DisplayName = "Hollis Manor"),
	Farmhouse		UMETA(DisplayName = "Redfern Farmhouse"),
	Motel			UMETA(DisplayName = "Sunset Rest Motel"),
	Clinic			UMETA(DisplayName = "Ward 9 Clinic"),
	School			UMETA(DisplayName = "Ravenhall School"),
	Warehouse		UMETA(DisplayName = "Pier 4 Warehouse"),
	Apartments		UMETA(DisplayName = "Cedar Block Apartments"),
	Count			UMETA(Hidden)
};
constexpr int32 TD_LOCATION_COUNT = static_cast<int32>(ETDLocation::Count) - 1;

UENUM(BlueprintType)
enum class ETDObjectiveType : uint8
{
	DetectActivity		UMETA(DisplayName = "Detect paranormal activity"),
	PhotographEvent		UMETA(DisplayName = "Photograph a paranormal event"),
	FindObject			UMETA(DisplayName = "Locate a personal object"),
	RecordTemperature	UMETA(DisplayName = "Record a freezing reading"),
	TriggerInteraction	UMETA(DisplayName = "Provoke an interaction"),
	SurviveHunt			UMETA(DisplayName = "Survive a hunt"),
	FindFavouriteRoom	UMETA(DisplayName = "Find the entity's favourite room"),
	RestorePower		UMETA(DisplayName = "Restore building power"),
	CleanseRoom			UMETA(DisplayName = "Cleanse a haunted room")
};

UENUM(BlueprintType)
enum class ETDPlayerStatus : uint8
{
	Alive		UMETA(DisplayName = "Alive"),
	Dead		UMETA(DisplayName = "Dead"),
	Escaped		UMETA(DisplayName = "Escaped"),
	Spectating	UMETA(DisplayName = "Spectating")
};

/** Complete, static definition of a paranormal entity. */
USTRUCT(BlueprintType)
struct FTDEntityDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Lore;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<ETDEvidence> Evidence;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) ETDEntityTrait Trait = ETDEntityTrait::Lurker;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float BaseSpeed = 130.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float Aggression = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float HuntSanityThreshold = 45.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float HuntDuration = 22.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor AuraColour = FLinearColor(0.4f, 0.55f, 0.8f, 1.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName FavouriteRoomFunction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText SignatureBehaviour;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Weakness;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName AudioProfile;

	bool IsValid() const { return !Id.IsNone(); }
};

/** Difficulty tuning knobs, applied by the server only. */
USTRUCT(BlueprintType)
struct FTDDifficultyProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) ETDDifficulty Difficulty = ETDDifficulty::Standard;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float AggressionScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float SanityDrainScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float HuntChanceScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float RewardScale = 1.f;
	/** Higher values mean evidence is easier to obtain (sensor noise, response odds). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float EvidenceClarity = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 StartingBatteryCells = 2;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bShowEntityInJournal = true;

	static FTDDifficultyProfile Make(ETDDifficulty InDifficulty);
};

/** Optional mission objective. */
USTRUCT(BlueprintType)
struct FTDObjective
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) ETDObjectiveType Type = ETDObjectiveType::DetectActivity;
	/** Localization key resolved through FTDStrings on the UI side (FText does not replicate). */
	UPROPERTY(BlueprintReadOnly) FName DescriptionKey;
	UPROPERTY(BlueprintReadOnly) int32 Reward = 25;
	UPROPERTY(BlueprintReadOnly) bool bCompleted = false;
	UPROPERTY(BlueprintReadOnly) FName Param;
};

/** A session advertised over UDP on the local network. */
USTRUCT(BlueprintType)
struct FTDSessionInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString HostName;
	UPROPERTY(BlueprintReadOnly) FString Address;
	UPROPERTY(BlueprintReadOnly) int32 Port = TD_GAME_PORT;
	UPROPERTY(BlueprintReadOnly) uint8 Difficulty = 1;
	UPROPERTY(BlueprintReadOnly) FString MapName;
	UPROPERTY(BlueprintReadOnly) int32 Players = 1;
	UPROPERTY(BlueprintReadOnly) int32 MaxPlayers = TD_MAX_PLAYERS;
	UPROPERTY(BlueprintReadOnly) int32 PingMs = 0;
	UPROPERTY(BlueprintReadOnly) FString BuildId;
	/** Local bookkeeping only (never transmitted). */
	double LastSeenSeconds = 0.0;
};

/** LAN mission configuration chosen in the lobby by the host. */
USTRUCT(BlueprintType)
struct FTDMissionConfig
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) uint8 MapIndex = 0;
	UPROPERTY(BlueprintReadOnly) ETDDifficulty Difficulty = ETDDifficulty::Standard;
	UPROPERTY(BlueprintReadOnly) int32 Seed = 0;
	UPROPERTY(BlueprintReadOnly) int32 PlayerCount = 1;
	UPROPERTY(BlueprintReadOnly) FString HostName;
};

/** Persisted local profile. No accounts, no cloud. */
USTRUCT()
struct FTDProfileSettings
{
	GENERATED_BODY()

	UPROPERTY() float MasterVolume = 1.f;
	UPROPERTY() float MusicVolume = 0.7f;
	UPROPERTY() float EffectsVolume = 1.f;
	UPROPERTY() float VoiceVolume = 1.f;
	UPROPERTY() float LookSensitivity = 1.f;
	UPROPERTY() bool bInvertY = false;
	UPROPERTY() float TouchButtonScale = 1.f;
	UPROPERTY() float HudOpacity = 0.85f;
	UPROPERTY() float Brightness = 1.f;
	UPROPERTY() bool bCameraShake = true;
	UPROPERTY() bool bVibration = true;
	UPROPERTY() bool bSubtitles = true;
	UPROPERTY() float SubtitleScale = 1.f;
	UPROPERTY() int32 Quality = 2;          // 0 low, 1 medium, 2 high, 3 ultra
	UPROPERTY() float ResolutionScale = 100.f;
	UPROPERTY() int32 FrameRateLimit = 60;
	UPROPERTY() int32 ShadowQuality = 2;
	UPROPERTY() int32 EffectsQuality = 2;
	UPROPERTY() int32 ViewDistanceQuality = 2;
	UPROPERTY() FString Language = TEXT("en");
	UPROPERTY() FString PlayerName = TEXT("Investigator");
	UPROPERTY() bool bPushToTalk = true;
	UPROPERTY() float MicVolume = 1.f;
	UPROPERTY() bool bMicMuted = false;
};

USTRUCT()
struct FTDPlayerSaveData
{
	GENERATED_BODY()

	UPROPERTY() int32 Money = 0;
	UPROPERTY() int32 XP = 0;
	UPROPERTY() int32 Level = 1;
	UPROPERTY() TMap<uint8, int32> EquipmentTiers;
	UPROPERTY() TArray<FName> UnlockedEntities;
	UPROPERTY() TArray<FName> CompletedMaps;
	UPROPERTY() int32 Investigations = 0;
	UPROPERTY() int32 EvidenceFound = 0;
	UPROPERTY() int32 Deaths = 0;
	UPROPERTY() int32 HuntsSurvived = 0;
	UPROPERTY() int32 MoneyEarned = 0;
	UPROPERTY() double TotalPlaySeconds = 0.0;
};

/** Result calculated by the server and sent to each player. */
USTRUCT(BlueprintType)
struct FTDMissionResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) bool bSurvived = false;
	UPROPERTY(BlueprintReadOnly) int32 EvidenceCount = 0;
	UPROPERTY(BlueprintReadOnly) int32 EvidenceTotal = 3;
	UPROPERTY(BlueprintReadOnly) int32 ObjectivesCompleted = 0;
	UPROPERTY(BlueprintReadOnly) int32 ObjectivesTotal = 0;
	UPROPERTY(BlueprintReadOnly) int32 Money = 0;
	UPROPERTY(BlueprintReadOnly) int32 XP = 0;
	UPROPERTY(BlueprintReadOnly) FString Rating;
	UPROPERTY(BlueprintReadOnly) FString EntityName;
};

/** One room rectangle used by the procedural location builder. */
USTRUCT()
struct FTDRoomDef
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	/** Semantic function, used by entity AI to pick a favourite room, e.g. "Kitchen". */
	UPROPERTY() FName Function;
	/** Centre in centimetres on the local XY plane. */
	UPROPERTY() FVector2D Centre = FVector2D::ZeroVector;
	UPROPERTY() FVector2D Size = FVector2D(600.f, 600.f);
	UPROPERTY() float Height = 280.f;
	UPROPERTY() bool bOutdoors = false;
	UPROPERTY() bool bPitchBlack = false;
};

/** Door opening carved into a wall, positioned in local building space. */
USTRUCT()
struct FTDLinkDef
{
	GENERATED_BODY()

	UPROPERTY() FVector2D Position = FVector2D::ZeroVector;
	UPROPERTY() float Width = 110.f;
	UPROPERTY() bool bHasDoor = true;
	UPROPERTY() bool bLocked = false;
	uint8 bExterior : 1 = false;
};

/** Complete authored layout for one investigation location. */
USTRUCT()
struct FTDLocationDef
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() FText DisplayName;
	UPROPERTY() FText Story;
	UPROPERTY() TArray<FTDRoomDef> Rooms;
	UPROPERTY() TArray<FTDLinkDef> Links;
	/** Doors on the outside wall, always facing -Y. Players spawn outside these. */
	UPROPERTY() TArray<FVector2D> ExteriorDoors;
	UPROPERTY() FVector2D BuildingSize = FVector2D(2400.f, 1800.f);
	UPROPERTY() FLinearColor WallColour = FLinearColor(0.32f, 0.30f, 0.27f);
	UPROPERTY() FLinearColor FloorColour = FLinearColor(0.16f, 0.14f, 0.12f);
	/** Exponential height fog density; 0 disables fog. */
	UPROPERTY() float FogDensity = 0.02f;
	UPROPERTY() bool bPowerStartsOn = true;
	UPROPERTY() int32 RandomSeed = 1337;
};
