#include "TillDieVoice.h"
#include "TillDie.h"
#include "TillDiePlayerController.h"
#include "TillDiePlayerState.h"
#include "TillDieGameInstance.h"
#include "TillDieGameMode.h"
#include "TillDieAudio.h"
#include "AudioCaptureCore.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

#if PLATFORM_ANDROID
#include "AndroidPermissionFunctionLibrary.h"
#endif

namespace
{
	constexpr int32 TD_VOICE_SAMPLE_RATE = 16000;
	constexpr int32 TD_VOICE_CHUNK_BYTES = 3200; // 100 ms of 16-bit mono
}

UTDVoiceComponent::UTDVoiceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
	bAutoActivate = true;
}

void UTDVoiceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopTransmitting();
	CloseCapture();
	Super::EndPlay(EndPlayReason);
}

void UTDVoiceComponent::InitializeVoice(ATDPlayerController* InOwner)
{
	OwnerController = InOwner;

	if (const UTDGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance<UTDGameInstance>() : nullptr)
	{
		bVoiceAvailable = !GameInstance->Settings.bMicMuted;
	}

#if PLATFORM_ANDROID
	if (!bPermissionRequested)
	{
		bPermissionRequested = true;
		TArray<FString> Permissions;
		Permissions.Add(TEXT("android.permission.RECORD_AUDIO"));
		UAndroidPermissionFunctionLibrary::AcquirePermissions(Permissions);
	}
#endif

	UE_LOG(LogTillDie, Log, TEXT("Voice component ready (available=%s, compiled=%s)"),
		bVoiceAvailable ? TEXT("yes") : TEXT("no"),
		TD_ENABLE_VOICE ? TEXT("yes") : TEXT("no"));
}

void UTDVoiceComponent::EnsureCaptureOpen()
{
#if TD_ENABLE_VOICE
	if (bCaptureOpen)
	{
		return;
	}

	if (!Capture.IsValid())
	{
		Capture = MakeShared<Audio::FAudioCapture>();
	}

	Audio::FAudioCaptureDeviceParams Params;
	Params.NumInputChannels = 1;
	Params.SampleRate = CaptureSampleRate;
	Params.bUseHardwareAEC = true;

	Audio::FOnAudioCaptureFunction OnCapture = [this](const void* InAudio, int32 NumFrames, int32 NumChannels, int32 SampleRate, double StreamTime, bool bOverflow)
	{
		if (!bOverflow)
		{
			HandleCapturedAudio(InAudio, NumFrames, NumChannels);
		}
	};

	if (!Capture->OpenAudioCaptureStream(Params, OnCapture, 1024))
	{
		// Retry with device defaults (some Android devices reject 16 kHz mono).
		Audio::FAudioCaptureDeviceParams Fallback;
		Fallback.NumInputChannels = 1;
		if (!Capture->OpenAudioCaptureStream(Fallback, OnCapture, 1024))
		{
			UE_LOG(LogTillDie, Warning, TEXT("Microphone capture unavailable; using radio callout fallback."));
			bVoiceAvailable = false;
			return;
		}
	}

	CaptureSampleRate = Capture->GetSampleRate();
	bCaptureOpen = true;
	if (!Capture->StartStream())
	{
		UE_LOG(LogTillDie, Warning, TEXT("Failed to start microphone stream."));
		bVoiceAvailable = false;
	}
#endif
}

void UTDVoiceComponent::CloseCapture()
{
#if TD_ENABLE_VOICE
	if (Capture.IsValid() && bCaptureOpen)
	{
		Capture->StopStream();
		Capture->CloseStream();
	}
#endif
	bCaptureOpen = false;
}

void UTDVoiceComponent::HandleCapturedAudio(const void* InAudio, int32 NumFrames, int32 NumChannels)
{
	// Audio thread: copy raw 16-bit PCM into a lock-protected buffer.
	if (!bTransmitting || !InAudio || NumFrames <= 0)
	{
		return;
	}

	const int16* Samples = static_cast<const int16*>(InAudio);
	const int32 SampleCount = NumFrames * FMath::Max(1, NumChannels);

	FScopeLock Lock(&CaptureLock);
	PendingPCM.Append(reinterpret_cast<const uint8*>(Samples), SampleCount * sizeof(int16));
}

void UTDVoiceComponent::StartTransmitting()
{
	if (!bVoiceAvailable || bTransmitting)
	{
		return;
	}

	EnsureCaptureOpen();
	bTransmitting = true;
}

void UTDVoiceComponent::StopTransmitting()
{
	bTransmitting = false;
}

void UTDVoiceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bTransmitting)
	{
		PendingPCM.Reset();
		return;
	}

	TArray<uint8> Chunk;
	{
		FScopeLock Lock(&CaptureLock);
		if (PendingPCM.Num() >= TD_VOICE_CHUNK_BYTES)
		{
			Chunk.Append(PendingPCM.GetData(), TD_VOICE_CHUNK_BYTES);
			PendingPCM.RemoveAt(0, TD_VOICE_CHUNK_BYTES, EAllowShrinking::No);
		}
	}

	if (Chunk.Num() > 0)
	{
		ServerVoiceChunk(Chunk);
	}
}

void UTDVoiceComponent::ServerVoiceChunk_Implementation(const TArray<uint8>& Data)
{
	// Host-side validation: only forward reasonably sized chunks from live players.
	if (Data.Num() == 0 || Data.Num() > 6000)
	{
		return;
	}

	const ATDPlayerController* PC = Cast<ATDPlayerController>(GetOwner());
	APlayerState* Speaker = PC ? PC->GetPlayerState<APlayerState>() : nullptr;
	if (!Speaker)
	{
		return;
	}

	MulticastVoiceChunk(Speaker, Data);
}

void UTDVoiceComponent::MulticastVoiceChunk_Implementation(APlayerState* Speaker, const TArray<uint8>& Data)
{
	if (!Speaker || Data.Num() == 0)
	{
		return;
	}

	// Do not echo the speaker's own voice back to them.
	if (OwnerController.IsValid() && OwnerController->GetPlayerState<APlayerState>() == Speaker)
	{
		return;
	}

	PlayChunk(Speaker, Data);
}

APawn* UTDVoiceComponent::GetPawnForSpeaker(APlayerState* Speaker) const
{
	return Speaker ? Speaker->GetPawn() : nullptr;
}

UAudioComponent* UTDVoiceComponent::GetOrCreateSink(APlayerState* Speaker)
{
	if (TObjectPtr<UAudioComponent>* Existing = VoiceSinks.Find(Speaker))
	{
		if (IsValid(*Existing))
		{
			return *Existing;
		}
	}

	APawn* SpeakerPawn = GetPawnForSpeaker(Speaker);
	if (!SpeakerPawn)
	{
		return nullptr;
	}

	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
	Wave->SetSampleRate(CaptureSampleRate > 0 ? CaptureSampleRate : TD_VOICE_SAMPLE_RATE);
	Wave->NumChannels = 1;
	Wave->Duration = 600.f;
	Wave->SoundGroup = SOUNDGROUP_Voice;
	Wave->bLooping = false;
	VoiceWaves.Add(Speaker, Wave);

	UAudioComponent* Component = NewObject<UAudioComponent>(this);
	Component->bAutoDestroy = false;
	Component->bAllowSpatialization = true;
	Component->bOverrideAttenuation = true;
	Component->AttenuationOverrides.bAttenuate = true;
	Component->AttenuationOverrides.bSpatialize = true;
	Component->AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
	Component->AttenuationOverrides.AttenuationShapeExtents = FVector(1400.f, 0.f, 0.f);
	Component->AttenuationOverrides.FalloffDistance = 1400.f;
	Component->AttenuationOverrides.dBAttenuationAtMax = -40.f;
	Component->SetSound(Wave);
	Component->RegisterComponent();
	Component->AttachToComponent(SpeakerPawn->GetRootComponent(), FAttachmentTransformRules::SnapToTargetIncludingScale);
	Component->Play();

	VoiceSinks.Add(Speaker, Component);
	return Component;
}

void UTDVoiceComponent::PlayChunk(APlayerState* Speaker, const TArray<uint8>& Data)
{
	UAudioComponent* Component = GetOrCreateSink(Speaker);
	if (!Component)
	{
		return;
	}

	USoundWaveProcedural* Wave = VoiceWaves.FindRef(Speaker);
	if (!Wave)
	{
		return;
	}

	float Volume = 1.f;
	if (const UTDGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance<UTDGameInstance>() : nullptr)
	{
		Volume = GameInstance->Settings.MasterVolume * GameInstance->Settings.VoiceVolume;
	}
	Component->SetVolumeMultiplier(FMath::Clamp(Volume, 0.f, 2.f));

	Wave->QueueAudio(Data.GetData(), Data.Num());
	if (!Component->IsPlaying())
	{
		Component->Play();
	}
}

void UTDVoiceComponent::SendCallout()
{
	ServerCallout();
}

void UTDVoiceComponent::ServerCallout_Implementation()
{
	const ATDPlayerController* PC = Cast<ATDPlayerController>(GetOwner());
	if (!PC)
	{
		return;
	}

	APlayerState* Speaker = PC->GetPlayerState<APlayerState>();
	const FString SpeakerName = Speaker ? Speaker->GetPlayerName() : TEXT("Investigator");
	MulticastCallout(SpeakerName);
}

void UTDVoiceComponent::MulticastCallout_Implementation(const FString& SpeakerName)
{
	APlayerController* LocalPC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (ATDPlayerController* PC = Cast<ATDPlayerController>(LocalPC))
	{
		PC->ShowToast(FText::FromString(FString::Printf(TEXT("%s  •  RADIO"), *SpeakerName)));
	}

	if (IsValid(GetOwner()))
	{
		TDAudio::PlayCueAt(GetWorld(), FName(TEXT("Evidence")), GetOwner()->GetActorLocation());
	}
}
