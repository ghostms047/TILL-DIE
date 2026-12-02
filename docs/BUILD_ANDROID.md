# Building TILL DIE for Android

TILL DIE is a **code-only** Unreal project: there are no `.umap` files to open, no imported meshes, and no audio assets. Everything is constructed at runtime. That means the project builds like any other C++ UE 5.4 game, and only a single empty entry map is required.

> The project has **never been compiled or packaged** in the environment it was authored in (no Unreal Engine, no Android SDK/NDK there). This document is the procedure to do it for the first time, plus the things most likely to need attention on that first build.

## 1. Prerequisites

- **Unreal Engine 5.4** (Epic Games Launcher, or a source build of 5.4)
- **Visual Studio 2022** with "Game development with C++" (Windows) or **Xcode 15** (macOS) for the editor
- **Android Studio** plus the Android SDK/NDK versions UE 5.4 expects:
  - Android SDK Platform **34** (and Platform 29 for older-device testing)
  - Android SDK Build-Tools **34.0.0**
  - Android NDK **r25b** (`25.1.8937393`)
  - **JDK 17**
  - CMake **3.22.1** and Ninja (installed by Android Studio)
- **.NET SDK** for the Unreal Build Tool

The reliable way to get the correct Android versions is the script shipped with the engine:

```
<UE_5.4>/Engine/Extras/Android/SetupAndroid.bat     (Windows)
<UE_5.4>/Engine/Extras/Android/SetupAndroid.sh      (macOS/Linux)
```

Run it and let it install/verify the SDK, NDK, build tools, and JDK it needs.

## 2. Configure the engine for Android

In **Editor → Project Settings → Platforms → Android** (or `Config/DefaultEngine.ini`, already configured here):

- **Minimum SDK version:** 29 (Android 10) — set in the project config
- **Target SDK version:** 34
- **Supported architectures:** arm64 only (`arm64-v8a`) for shipping; add `armeabi-v7a` only if you really need 32-bit devices
- **Graphics:** ES 3.1 and Vulkan (both are enabled in the project config)
- **Texture format:** **ASTC** (required for Vulkan/ES3.1 on modern devices)
- **Package name:** set something unique, e.g. `com.ghost.tilldie`
- **Orientation:** landscape
- **Permissions:** `RECORD_AUDIO` (voice chat), `INTERNET` and `ACCESS_NETWORK_STATE` (LAN sockets), `ACCESS_WIFI_STATE`, `CHANGE_WIFI_MULTICAST_STATE` (UDP discovery broadcasts)

Those permissions plus the SDK levels are already in `Config/DefaultEngine.ini`; the editor UI is just a way to confirm them.

## 3. Generate project files and compile

1. Right-click `TILLDIE.uproject` → **Generate Visual Studio project files**
   (on macOS, right-click → Services → Generate Xcode project; on Linux, run `GenerateProjectFiles.sh` from the engine).
2. Open `TILLDIE.uproject`. Accept the prompt to rebuild the `TillDie` module.
3. If the build fails on a missing engine module, check `Source/TillDie/TillDie.Build.cs` — it depends on `Core`, `CoreUObject`, `Engine`, `InputCore`, `Slate`, `SlateCore`, `UMG` (for the widget host path only), `NetCore`, `Sockets`, `AudioMixer`, `AudioCapture`, `AudioCaptureCore`, `RenderCore`, `ApplicationCore`, and — on Android only — `AndroidPermission`.

Command-line build (Windows example):

```
"C:\Program Files\Epic Games\UE_5.4\Engine\Build\BatchFiles\Build.bat" TillDieEditor Win64 Development -Project="<path>\TILLDIE.uproject" -WaitMutex
```

## 4. The entry map

The game reuses one tiny map for the main menu, the lobby, and every mission. `Config/DefaultEngine.ini` points at the engine's built-in empty map:

```
GameDefaultMap=/Engine/Maps/Entry
ServerDefaultMap=/Engine/Maps/Entry
```

`/Engine/Maps/Entry` is normally present in a cooked build because engine maps are staged, but if a packaged Android build reports **"Failed to load map /Engine/Maps/Entry"**, do this:

1. In the editor, create an **empty level** (no actors, no lighting, no GameMode override) at `Content/Maps/Boot.umap`.
2. Set `GameDefaultMap=/Game/Maps/Boot` and `ServerDefaultMap=/Game/Maps/Boot`.
3. Make sure the map is cooked: `Config/DefaultGame.ini` already contains
   `+DirectoriesToAlwaysCook=(Path="/Game/Maps")`.
4. Repackage.

Nothing else is needed: `ATDGameMode` builds the lobby, the location, the lighting, and the pawns at runtime, so an empty level is a valid home for the game.

## 5. Package the APK

**Editor:** Platforms → Android → **Package Project**, choose an output folder, select **ASTC**, **arm64**, and (for testing) **Development** or **Shipping**.

**Command line:**

```
"C:\Program Files\Epic Games\UE_5.4\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun ^
  -project="<path>\TILLDIE.uproject" -noP4 -platform=Android -cookflavor=ASTC ^
  -clientconfig=Development -cook -build -stage -pak -archive ^
  -archivedirectory="<output>" -package
```

Output: `<output>/Android_ASTC/TILLDIE-*.apk` (Development) or an `.aab` when distribution packaging is enabled.

To run this packaging step on a build machine through GitHub Actions and get a downloadable APK (or a release link), see [Building the APK in CI](CI_APK.md). The same command is available as `ci/build_apk.sh`.

Install for testing:

```
adb install -r TILLDIE-arm64.apk
```

## 6. LAN setup and testing

- All devices must be on the **same Wi-Fi network or the same phone hotspot**. The game never contacts the internet.
- The **host** taps **Play → Host**, picks a location/difficulty, and starts the lobby. The lobby shows the host's LAN IP.
- Clients tap **Play → Join**. Discovered sessions appear automatically (UDP broadcast beacon on **port 27101**, ping responder on **27102**); if discovery is blocked by the access point, type the host IP manually and join.
- Game traffic uses UE's default port **7777** (UDP). For a host that is not the access point itself, allow inbound UDP 7777 and 27101–27102 in the host firewall.
- Some corporate/guest Wi-Fi networks enable **AP isolation**, which blocks device-to-device traffic entirely. Use a phone hotspot in that case.
- Android 13+ may ask for **Nearby devices / local network** permission on first launch; grant it so discovery and connections work.
- Microphone permission is requested for voice chat. If it is denied, voice is simply unavailable; the positional radio callout still works.

## 7. Performance tuning on device

The project ships with the **mobile** renderer, no Lumen, no Nanite, no virtual shadow maps, and a 30/60 FPS frame cap in Settings. For low-end devices:

- Set **Quality** to 0–1 and **Shadow Quality** to 0 in Settings (these drive UE scalability groups at runtime).
- Turn off the video camera monitor when not in use — the monitor's scene capture is the most expensive feature.
- Keep the number of placed motion/sound sensors reasonable; each one ticks and replicates.

## 8. Troubleshooting

| Symptom | Likely cause / fix |
| --- | --- |
| `Failed to load map /Engine/Maps/Entry` | Use the empty `Boot.umap` fallback in section 4 |
| Black screen after launch | The entry map is empty by design; the GameMode builds the menu. Check the log for `LogTillDie` errors and that `GlobalDefaultGameMode` points at `ATDGameMode` |
| Clients cannot discover the host | AP isolation, multicast blocked, or firewall; use manual IP |
| Clients connect but the lobby is empty | Host must be on the lobby phase; check UDP 7777 reachability |
| No voice | Microphone permission denied, or `TD_ENABLE_VOICE` set to 0 in `TillDieVoice.h` |
| Package fails on texture format | Build with **ASTC**, not ETC2, for Vulkan/ES3.1 devices |
| Shader compilation is very slow | First Android launch compiles shaders; later launches use the cached shader library |
