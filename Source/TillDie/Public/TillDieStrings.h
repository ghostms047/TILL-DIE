#pragma once

#include "CoreMinimal.h"

/**
 * Lightweight, code-driven string table for menu / HUD copy.
 * English and Persian are shipped; everything gameplay-facing resolves through
 * keys so that a full localization pipeline can replace this table later
 * (see Localization/README.md). Persian text is stored pre-shaped as plain UTF-8.
 */
// TODO(localization): English and Persian entries exist for every key. Rendering
// Persian correctly still needs an Arabic-capable font asset (the engine default
// font has no Arabic glyphs) and RTL layout for labels. Fonts are binary assets,
// so this cannot be completed in a code-only project.
class TILLDIE_API FTDStrings
{
public:
	static FText Get(const TCHAR* Key);
	static FString GetRaw(const FString& Key);
	static void SetLanguage(const FString& LanguageCode);
	static const FString& GetLanguage();
	/** Applies the language from the current UE culture (fa* -> Persian). */
	static void SyncFromCulture();
	static bool IsRightToLeft(const FString& LanguageCode);
};
