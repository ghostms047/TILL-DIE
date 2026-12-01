# Localization

TILL DIE localizes all player-facing text at runtime instead of shipping Unreal string tables or `.locres` assets, because the project is code-only and contains no binary assets.

## Where the strings live

`Source/TillDie/Private/TillDieStrings.cpp` holds one table per language:

```
EN  → key → English text
FA  → key → Persian text
```

Every UI label, prompt, subtitle, journal entry, objective, and result line is resolved through:

```cpp
FTDStrings::Get(TEXT("MENU_HOST"))      // FText, current language
FTDStrings::GetRaw(TEXT("MENU_HOST"))   // FString, current language
```

The language is stored in the local profile (`Settings.LanguageCode`, `"en"` or `"fa"`) and can be changed at runtime from **Settings → Language**; the visible page rebuilds immediately. On first launch the language is derived from the device culture, and `FTDStrings::IsRightToLeft` reports whether the current language needs right-to-left layout.

Because the table returns plain text at read time, nothing language-specific is ever replicated: the server sends keys and numbers, each client renders them in its own language. Two players on the same LAN can use different languages in the same session.

## Adding or changing text

1. Add the key to **both** language maps in `TillDieStrings.cpp` (the lookup falls back to the English entry if a Persian key is missing).
2. Use the key with `FTDStrings::Get` in UI code, or with a `DescriptionKey`/`NameKey` field for registry data (entities, equipment, objectives).
3. Keep keys stable — they are referenced from `TillDieRegistry.cpp`, `TillDieGameMode.cpp`, and `TillDieUI.cpp`.

## Why there are no CSV files here

Unreal's CSV/string-table import pipeline produces binary `.locres` assets at cook time and expects a `Content/Localization` layout. Since this repository intentionally has no content assets, a CSV would be a second, divergent source of truth that nothing reads. The runtime table is the single source of truth.

If you later want to move to Unreal's native localization pipeline, the keys are already in place: export the `EN` map of `TillDieStrings.cpp` to a CSV named after each key, import it under `Content/Localization/Game`, and replace the body of `FTDStrings::Get` with `NSLOCTEXT`/`LOCTEXT` lookups. The rest of the code does not change.

## Persian (فارسی) status

Persian strings are complete, but rendering them correctly requires two things that cannot be authored as text:

1. **A font with Arabic glyph coverage.** Slate's default font (Roboto) has no Arabic glyphs, so Persian will render as missing-glyph boxes until an Arabic-capable font asset is added and set as the default font in `Config/DefaultEngine.ini`.
2. **Right-to-left layout.** Slate supports RTL, but labels need their flow direction set (and mixed Persian/numbers need bidi handling) once a proper font is present.

Both are marked `TODO(localization)` in `Source/TillDie/Public/TillDieStrings.h`. English is fully functional today; Persian is complete at the text level.
