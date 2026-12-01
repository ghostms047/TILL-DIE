#include "TillDieAudio.h"
#include "TillDie.h"
#include "TillDieGameInstance.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Engine/World.h"

namespace
{
	constexpr int32 TD_SAMPLE_RATE = 22050;

	struct FSynthBuffer
	{
		TArray<int16> Samples;
		int32 SampleRate = TD_SAMPLE_RATE;
		float Duration = 0.f;

		explicit FSynthBuffer(float Seconds)
			: Duration(Seconds)
		{
			Samples.SetNumZeroed(FMath::Max(1, FMath::RoundToInt(Seconds * SampleRate)));
		}

		void Add(int32 Index, float Value)
		{
			if (Samples.IsValidIndex(Index))
			{
				const float Clamped = FMath::Clamp(Value, -1.f, 1.f);
				Samples[Index] = static_cast<int16>(Clamped * 32000.f);
			}
		}
	};

	float Noise(FRandomStream& Random)
	{
		return Random.FRandRange(-1.f, 1.f);
	}

	/** Simple one-pole low pass, used to shape noise into wind/rumble. */
	float LowPass(float Input, float& State, float Alpha)
	{
		State += Alpha * (Input - State);
		return State;
	}

	USoundWaveProcedural* MakeWave(UObject* Outer, const FSynthBuffer& Buffer)
	{
		USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(Outer);
		if (!Wave)
		{
			return nullptr;
		}

		Wave->SetSampleRate(Buffer.SampleRate);
		Wave->NumChannels = 1;
		Wave->Duration = static_cast<float>(Buffer.Samples.Num()) / Buffer.SampleRate;
		Wave->SoundGroup = SOUNDGROUP_Default;
		Wave->bLooping = false;

		// Pre-fill the whole cue; once exhausted the component stops.
		Wave->QueueAudio(reinterpret_cast<const uint8*>(Buffer.Samples.GetData()), Buffer.Samples.Num() * sizeof(int16));
		return Wave;
	}

	FSynthBuffer BuildBuffer(const FName Cue)
	{
		const FString Name = Cue.ToString();
		FRandomStream Random(GetTypeHash(Cue));

		if (Name == TEXT("Ambient"))
		{
			FSynthBuffer Buffer(7.0f);
			float LF = 0.f;
			float HF = 0.f;
			for (int32 Index = 0; Index < Buffer.Samples.Num(); ++Index)
			{
				const float T = static_cast<float>(Index) / Buffer.SampleRate;
				const float Base = FMath::Sin(2.f * PI * 46.f * T) * 0.12f + FMath::Sin(2.f * PI * 68.5f * T) * 0.05f;
				const float Air = LowPass(Noise(Random), LF, 0.002f) * 0.10f;
				const float Hiss = LowPass(Noise(Random), HF, 0.05f) * 0.02f;
				Buffer.Add(Index, (Base + Air + Hiss) * FMath::Min(1.f, T * 1.5f));
			}
			return Buffer;
		}

		if (Name == TEXT("Knock") || Name == TEXT("Footsteps"))
		{
			const int32 Count = Name == TEXT("Knock") ? 3 : 4;
			FSynthBuffer Buffer(0.18f * Count + 0.2f);
			for (int32 Knock = 0; Knock < Count; ++Knock)
			{
				const int32 Start = FMath::RoundToInt(Knock * 0.18f * Buffer.SampleRate);
				float LP = 0.f;
				for (int32 Offset = 0; Offset < Buffer.SampleRate * 0.17f; ++Offset)
				{
					const float T = static_cast<float>(Offset) / Buffer.SampleRate;
					const float Env = FMath::Exp(-T * 22.f);
					const float Thump = FMath::Sin(2.f * PI * 74.f * T) * Env;
					const float Click = LowPass(Noise(Random), LP, 0.35f) * Env * 0.35f;
					Buffer.Add(Start + Offset, (Thump * 0.7f + Click) * 0.55f);
				}
			}
			return Buffer;
		}

		if (Name == TEXT("DoorSlam") || Name == TEXT("Impact"))
		{
			FSynthBuffer Buffer(0.85f);
			float LP = 0.f;
			for (int32 Index = 0; Index < Buffer.Samples.Num(); ++Index)
			{
				const float T = static_cast<float>(Index) / Buffer.SampleRate;
				const float Env = FMath::Exp(-T * (Name == TEXT("DoorSlam") ? 4.5f : 9.f));
				const float Thump = FMath::Sin(2.f * PI * 55.f * T) * Env;
				const float Crack = LowPass(Noise(Random), LP, 0.5f) * Env * 0.5f;
				Buffer.Add(Index, Thump * 0.8f + Crack);
			}
			return Buffer;
		}

		if (Name == TEXT("Whisper"))
		{
			FSynthBuffer Buffer(1.8f);
			float LP = 0.f;
			float BP = 0.f;
			for (int32 Index = 0; Index < Buffer.Samples.Num(); ++Index)
			{
				const float T = static_cast<float>(Index) / Buffer.SampleRate;
				const float Breath = LowPass(Noise(Random), LP, 0.08f) - LowPass(LP * 0.6f, BP, 0.02f);
				const float Syllable = 0.5f + 0.5f * FMath::Sin(2.f * PI * 3.1f * T);
				const float Env = FMath::Sin(PI * FMath::Clamp(T / 1.8f, 0.f, 1.f));
				Buffer.Add(Index, Breath * Syllable * Env * 0.5f);
			}
			return Buffer;
		}

		if (Name == TEXT("Static") || Name == TEXT("Flicker") || Name == TEXT("Breaker"))
		{
			const bool bStatic = Name == TEXT("Static");
			FSynthBuffer Buffer(bStatic ? 1.0f : 0.35f);
			float LP = 0.f;
			for (int32 Index = 0; Index < Buffer.Samples.Num(); ++Index)
			{
				const float T = static_cast<float>(Index) / Buffer.SampleRate;
				const float Env = bStatic ? 1.f : FMath::Exp(-T * 18.f);
				const float Tone = (Name == TEXT("Breaker")) ? FMath::Sin(2.f * PI * 52.f * T) * Env * 0.6f : 0.f;
				Buffer.Add(Index, LowPass(Noise(Random), LP, bStatic ? 0.6f : 0.3f) * Env * 0.4f + Tone);
			}
			return Buffer;
		}

		if (Name == TEXT("Shutter"))
		{
			FSynthBuffer Buffer(0.32f);
			float LP = 0.f;
			for (int32 Index = 0; Index < Buffer.Samples.Num(); ++Index)
			{
				const float T = static_cast<float>(Index) / Buffer.SampleRate;
				const float Click = (T < 0.02f || (T > 0.14f && T < 0.17f)) ? LowPass(Noise(Random), LP, 0.8f) : 0.f;
				Buffer.Add(Index, Click * 0.6f);
			}
			return Buffer;
		}

		if (Name == TEXT("Manifest") || Name == TEXT("Evidence") || Name == TEXT("Ward"))
		{
			const bool bEvidence = Name == TEXT("Evidence");
			const bool bWard = Name == TEXT("Ward");
			FSynthBuffer Buffer(bEvidence ? 0.5f : (bWard ? 2.4f : 2.0f));
			for (int32 Index = 0; Index < Buffer.Samples.Num(); ++Index)
			{
				const float T = static_cast<float>(Index) / Buffer.SampleRate;
				const float Env = FMath::Sin(PI * FMath::Clamp(T / Buffer.Duration, 0.f, 1.f));
				float Value = 0.f;
				if (bEvidence)
				{
					Value = FMath::Sin(2.f * PI * 880.f * T) * 0.35f + FMath::Sin(2.f * PI * 1320.f * T) * 0.2f;
				}
				else if (bWard)
				{
					Value = FMath::Sin(2.f * PI * 528.f * T) * 0.3f + FMath::Sin(2.f * PI * 792.f * T) * 0.18f;
				}
				else
				{
					const float Rise = FMath::Lerp(90.f, 420.f, T / 2.f);
					Value = FMath::Sin(2.f * PI * Rise * T) * 0.3f + Noise(Random) * 0.12f;
				}
				Buffer.Add(Index, Value * Env);
			}
			return Buffer;
		}

		if (Name == TEXT("HuntWarning") || Name == TEXT("HuntStart") || Name == TEXT("Kill"))
		{
			const bool bWarning = Name == TEXT("HuntWarning");
			const bool bKill = Name == TEXT("Kill");
			FSynthBuffer Buffer(bWarning ? 1.6f : (bKill ? 1.4f : 2.2f));
			float LP = 0.f;
			for (int32 Index = 0; Index < Buffer.Samples.Num(); ++Index)
			{
				const float T = static_cast<float>(Index) / Buffer.SampleRate;
				const float Env = FMath::Sin(PI * FMath::Clamp(T / Buffer.Duration, 0.f, 1.f));
				float Value = FMath::Sin(2.f * PI * (bWarning ? 58.f : 42.f) * T) * 0.45f;
				Value += FMath::Sin(2.f * PI * (bWarning ? 61.5f : 39.2f) * T) * 0.3f;
				Value += LowPass(Noise(Random), LP, 0.12f) * (bKill ? 0.9f : 0.35f);
				Buffer.Add(Index, Value * Env);
			}
			return Buffer;
		}

		// Default: a short dark thump so unknown cues are still audible.
		FSynthBuffer Buffer(0.4f);
		float LP = 0.f;
		for (int32 Index = 0; Index < Buffer.Samples.Num(); ++Index)
		{
			const float T = static_cast<float>(Index) / Buffer.SampleRate;
			const float Env = FMath::Exp(-T * 10.f);
			Buffer.Add(Index, (FMath::Sin(2.f * PI * 90.f * T) * 0.4f + LowPass(Noise(Random), LP, 0.25f) * 0.2f) * Env);
		}
		return Buffer;
	}
}

USoundWaveProcedural* TDAudio::SynthesizeCue(UObject* Outer, FName Cue)
{
	const FSynthBuffer Buffer = BuildBuffer(Cue);
	return MakeWave(Outer, Buffer);
}

void TDAudio::PlayCueAt(UWorld* World, FName Cue, FVector Location)
{
	if (!World)
	{
		return;
	}

	float Volume = 1.f;
	if (const UTDGameInstance* GameInstance = World->GetGameInstance<UTDGameInstance>())
	{
		Volume = GameInstance->Settings.MasterVolume * GameInstance->Settings.EffectsVolume;
	}
	if (Volume <= 0.001f)
	{
		return;
	}

	USoundWaveProcedural* Wave = SynthesizeCue(World, Cue);
	if (!Wave)
	{
		return;
	}

	UAudioComponent* Component = UGameplayStatics::SpawnSoundAtLocation(World, Wave, Location, FRotator::ZeroRotator, Volume);
	if (!Component)
	{
		return;
	}

	// Spatialise without requiring a SoundAttenuation asset.
	Component->bOverrideAttenuation = true;
	Component->AttenuationOverrides.bAttenuate = true;
	Component->AttenuationOverrides.bSpatialize = true;
	Component->AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
	Component->AttenuationOverrides.AttenuationShapeExtents = FVector(2200.f, 0.f, 0.f);
	Component->AttenuationOverrides.FalloffDistance = 2200.f;
	Component->AttenuationOverrides.dBAttenuationAtMax = -55.f;
	Component->AttenuationOverrides.bEnableOcclusion = true;
	Component->AttenuationOverrides.OcclusionLowPassFilterFrequency = 2400.f;
	Component->AttenuationOverrides.OcclusionVolumeAttenuation = 0.45f;
	Component->bAutoDestroy = true;
}

void TDAudio::PlayAmbientPulse(UWorld* World)
{
	PlayCueAt(World, FName(TEXT("Ambient")), FVector::ZeroVector);
}
