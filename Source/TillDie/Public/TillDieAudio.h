#pragma once

#include "CoreMinimal.h"

class USoundWaveProcedural;

/**
 * Fully procedural audio. No sound assets are required: every cue is synthesized
 * as a 16-bit mono wave at runtime and played spatially. This keeps the APK small
 * and avoids licensing, while giving every interaction real 3D sound.
 */
namespace TDAudio
{
	/** Plays a named cue at a world location with distance attenuation. */
	TILLDIE_API void PlayCueAt(UWorld* World, FName Cue, FVector Location);

	/** Generates the PCM wave for a cue (exposed for testing and reuse). */
	TILLDIE_API USoundWaveProcedural* SynthesizeCue(UObject* Outer, FName Cue);

	/** Low, slow ambience used between events. */
	TILLDIE_API void PlayAmbientPulse(UWorld* World);
}
