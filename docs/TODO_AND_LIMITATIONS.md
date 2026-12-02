# Known limitations and TODOs

This document is deliberately blunt. TILL DIE is a complete, playable *design* expressed entirely as source code, but it has **not been compiled, cooked, or run** in the environment where it was written (no Unreal Engine 5.4, no Android SDK/NDK, no device). Everything below is either unverified or intentionally unfinished.

## 1. Verification status

What was done here:

- Every file was written and read back for consistency (header/implementation signatures, includes, replicated types).
- A structural pass checked balanced braces, parentheses and brackets in all 41 source/config files, and all `#if`/`#endif` pairs in the voice code.
- Cross-references were checked against the registry (entity evidence combinations, equipment list, location names, difficulty values).

What was **not** done:

- No `UnrealBuildTool` compile, no editor load, no cook, no APK, no runtime test, no multiplayer test, no on-device test, no performance measurement.
- No test of Android permissions, touch input, audio capture, or LAN discovery on real hardware.

**Expect the first compile to surface errors.** Typical candidates, in order of likelihood:

1. **Slate declarative syntax details** in `TillDieUI.cpp` (attribute types on `SProgressBar`, `SBorder::BorderImage`, `SBox` sizing, `FSlateDrawElement` argument lists). All of these vary slightly between engine versions; fix them against the 5.4 headers.
2. **`Audio::FAudioCapture` API** in `TillDieVoice.cpp` (`OpenAudioCaptureStream` signature and the capture callback's parameter list). The call matches the 5.x documented API, but it is the most version-sensitive code in the project.
3. **`ISocketSubsystem::GetLocalAdapterAddresses`** in `TillDieGameInstance.cpp` — if the 5.4 signature differs, replace it with `GetLocalHostName` + `GetHostByName`, or simply display `127.0.0.1` and let players type the IP.
4. **Include completeness** — a few places call engine functions that may need an extra `#include` (e.g. `Kismet/GameplayStatics.h`, `Engine/World.h`) that the current translation unit gets transitively.
5. **`AndroidPermission`** is an Android-only module; the include and call in `TillDieVoice.cpp` are guarded by `PLATFORM_ANDROID`, and `TillDie.Build.cs` only adds the module for Android targets.

## 2. Art and animation (deliberate placeholders)

- All geometry is `/Engine/BasicShapes` primitives with colour-tinted dynamic materials. The world reads as a blockout: walls, floors, doors, furniture, the entity, and equipment are boxes/cylinders/spheres.
- The investigator is a capsule with a first-person camera. The skeletal-mesh slot is unused; there are no third- or first-person animations, no hands, no IK. See `TODO(art)` in `TillDieCharacter.cpp`.
- The apparition is a scaled cube with an emissive material and an aura light; it changes shape/material per entity but has no creature mesh or animation. See `TODO(art)` in `TillDieEntity.cpp`.
- No particle systems, no post-process materials beyond exposure/vignette settings, no decals (UV residue is a glowing box, not a decal).

None of this blocks gameplay, and all of it is replaceable without touching gameplay code, but it is not production art.

## 3. Localization

- English and Persian strings exist for every UI/gameplay key in `TillDieStrings.cpp`, and the language can be switched at runtime; the selection is saved.
- **Persian may not render**: the engine's default Slate font has no Arabic glyphs. Shipping Persian requires adding an Arabic-capable font asset (binary) and RTL layout for labels. Both are marked `TODO(localization)` in `TillDieStrings.h`. Until then, Persian text will show as missing glyphs on device.
- Some developer-facing strings (logs, some HUD debug text) are English only.

## 4. Touch controls

- Movement and look are custom (`STDVirtualJoystick` + look area), with fixed button positions.
- Players can change **button scale**, **HUD opacity**, **look sensitivity**, **invert Y**, and **vibration**, but cannot drag buttons to custom positions. That is marked `TODO(touch-layout)` in `TillDieUI.h`.
- No gamepad remapping UI (default mappings only, in `DefaultInput.ini`).

## 5. Voice chat

- Implementation: 16 kHz mono capture, converted to 8-bit PCM, sent as unreliable RPC chunks (~100 ms), replayed per speaker with a small jitter buffer. It is functional but low fidelity, and there is **no echo cancellation, noise suppression, or codec**.
- Uses unreliable RPCs, so chunks are dropped under packet loss (which is preferable to latency for voice, but will sound choppy on a bad network).
- Requires `RECORD_AUDIO`; if the player denies it, voice is unavailable (the radio callout still works).
- `TD_ENABLE_VOICE` in `TillDieVoice.h` compiles capture out entirely if needed.
- Voice is a convenience: objectives, evidence, hunt warnings, and entity responses are also delivered as text/subtitles and positional radio callouts, so the game is playable muted.

## 6. Networking

- LAN/listen-server only, 4 players max, UDP port 7777; discovery on 27101/27102. No internet play, no NAT punch-through, no relay.
- No host migration: if the host leaves or the app is killed, the session ends and clients return to the menu.
- No reconnect: a client that drops must rejoin and re-enter the lobby (their profile persists locally, their mission progress does not).
- No lag compensation or prediction for interactions beyond standard character movement; on a congested Wi-Fi network, interaction feedback will feel delayed for clients.
- Server-side validation exists for interactions, purchases, evidence, and lobby settings, but traffic is **not encrypted** and there is no anti-cheat. This is appropriate for a private LAN game, not for public matchmaking.
- Doors are not part of the nav grid: the entity paths through doorway cells and opens a closed door when it reaches it. It cannot be permanently blocked by a door (only slowed), which is intended but worth knowing.

## 7. World and content scope

- Locations are single-storey room graphs (rectangles + doorways). No stairs, multi-floor buildings, outdoor terrain, or height variation.
- "Procedural" means seeded variation: entity choice, favourite room, furniture placement, residue, prop jitter, objectives. The room layouts themselves are the 8 authored ones. There is no infinite generation.
- Furniture and props are simple boxes with physics; they can be pushed but have no other interaction.
- There is no tutorial or onboarding beyond the lobby text and HUD prompts.

## 8. Performance and device support

- Mobile renderer, no Lumen/Nanite/VSM; ES 3.1 + Vulkan; arm64.
- The **video camera monitor** (`USceneCaptureComponent2D`) is the heaviest feature; it only renders while the feed is on screen, but on low-end devices it will still cost frames.
- Frame rate cap, resolution scale, shadow/effect/view-distance quality, and overall quality are exposed in Settings and applied through UE scalability groups. Balance was never measured on hardware.
- Minimum spec is "Android 10, arm64, Vulkan or ES 3.1". Real minimum hardware is unknown until tested.

## 9. Economy, balance, and content tuning

- Prices, tier multipliers, sanity drain, aggression, hunt durations, and reward scales are implemented and consistent, but **untuned by playtesting**.
- Equipment tier effects are implemented per item, but some tiers only change range/accuracy/battery draw rather than adding new behaviour.
- Objective payouts and XP curves are placeholders chosen for reasonable pacing, not balanced.

## 10. Persistence

- Single local save slot (`TillDieProfile`), no cloud sync, no encryption, no profile export. Deleting app data wipes progress.
- Settings and purchases are saved on change; mission progress is intentionally not saved (a mission is a session, not a campaign).

## 11. Platform integration

- No ads, IAP, analytics, crash reporting, achievements, or leaderboards — by design (LAN-only, no accounts).
- Android back button and app backgrounding are handled in code (pause/close panel, local pause), but behaviour on every OEM skin is unverified.
- The game uses an empty engine map (`/Engine/Maps/Entry`) as its only map. If a cooked build cannot find it, follow the fallback in [BUILD_ANDROID.md](BUILD_ANDROID.md#4-the-entry-map).

## 12. First-build checklist

1. Run `SetupAndroid` for UE 5.4 and confirm SDK 34, NDK r25b (`25.1.8937393`), JDK 17.
2. Generate project files and compile `TillDieEditor` — fix compile errors (section 1).
3. Open the project, set **Play → Number of Players = 2**, Net Mode **Play As Listen Server**, and verify menu → host → lobby → join → mission.
4. Package a Development ASTC arm64 APK and install on two devices on the same hotspot.
5. Verify: discovery, manual IP join, ready-up, mission start, evidence from each device type, a hunt, a death/spectator, extraction, results, and that money/XP persist after relaunch.
6. Only then tune performance and balance.

If any of these steps is blocked, the honest status is "built as source, not verified on hardware" — do not present the project as tested.
