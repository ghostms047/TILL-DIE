#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HAL/CriticalSection.h"
#include "TillDieVoice.generated.h"

class ATDPlayerController;
class USoundWaveProcedural;
class UAudioComponent;

namespace Audio { class FAudioCapture; }

/** Set to 0 to compile without microphone capture (radio callouts still work). */
#ifndef TD_ENABLE_VOICE
#define TD_ENABLE_VOICE 1
#endif

/**
 * LAN voice chat. Microphone audio is captured locally, streamed to the listen
 * server in small unreliable chunks and replayed positionally at the speaker's
 * pawn, so distant teammates sound distant. When no microphone is available the
 * component falls back to a positional radio callout that every player can use.
 */
UCLASS(ClassGroup = (TillDie), meta = (BlueprintSpawnableComponent))
class TILLDIE_API UTDVoiceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDVoiceComponent();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void InitializeVoice(ATDPlayerController* InOwner);
	void StartTransmitting();
	void StopTransmitting();
	bool IsTransmitting() const { return bTransmitting; }
	bool IsVoiceAvailable() const { return bVoiceAvailable; }

	/** Fallback team communication: a loud, positional radio ping. */
	void SendCallout();

	UFUNCTION(Server, Unreliable) void ServerVoiceChunk(const TArray<uint8>& Data);
	UFUNCTION(NetMulticast, Unreliable) void MulticastVoiceChunk(APlayerState* Speaker, const TArray<uint8>& Data);
	UFUNCTION(Server, Reliable) void ServerCallout();
	UFUNCTION(NetMulticast, Reliable) void MulticastCallout(const FString& SpeakerName);

protected:
	void EnsureCaptureOpen();
	void CloseCapture();
	void HandleCapturedAudio(const void* InAudio, int32 NumFrames, int32 NumChannels);
	void PlayChunk(APlayerState* Speaker, const TArray<uint8>& Data);
	APawn* GetPawnForSpeaker(APlayerState* Speaker) const;
	UAudioComponent* GetOrCreateSink(APlayerState* Speaker);

	UPROPERTY() TMap<TObjectPtr<APlayerState>, TObjectPtr<UAudioComponent>> VoiceSinks;
	UPROPERTY() TMap<TObjectPtr<APlayerState>, TObjectPtr<USoundWaveProcedural>> VoiceWaves;

	TWeakObjectPtr<ATDPlayerController> OwnerController;

#if TD_ENABLE_VOICE
	TSharedPtr<Audio::FAudioCapture> Capture;
#endif

	FCriticalSection CaptureLock;
	TArray<uint8> PendingPCM;

	int32 CaptureSampleRate = 16000;
	float SendAccumulator = 0.f;
	bool bTransmitting = false;
	bool bVoiceAvailable = false;
	bool bCaptureOpen = false;
	bool bPermissionRequested = false;
};
