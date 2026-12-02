# Building the APK in CI

`.github/workflows/build-android.yml` cooks, packages, and uploads an Android APK, and can attach it to a GitHub Release so you get a direct download URL. A reusable copy of the packaging command lives in [`ci/build_apk.sh`](../ci/build_apk.sh) so the same steps run locally.

> The workflow has **not been executed** from the authoring environment (no Unreal Engine, no Docker, no Android toolchain there). It encodes the documented UE 5.4 packaging command and standard runner setup; expect to adjust paths or arguments on the first run.

## Why the build runs on a self-hosted runner

Android packaging needs the Unreal Engine **Android toolchain** — SDK 34, NDK r25b, JDK 17, build-tools 34.0.0, Gradle — plus an engine build that can cross-compile to Android.

- Epic's official Linux development container image (`ghcr.io/epicgames/unreal-engine:dev-5.4`) supports **Windows native and Linux native targets only**; Android cross-compilation is listed as unsupported for both the official images and ue4-docker ([Unreal Containers feature matrix](https://unrealcontainers.com/docs/obtaining-images/image-sources)). It ships no Android SDK/NDK either.
- Pulling that image also requires a GitHub personal access token from an account linked to Epic's private `EpicGames/UnrealEngine` repository ([Epic container quick start](https://dev.epicgames.com/documentation/unreal-engine/quick-start-guide-for-using-container-images-in-unreal-engine)), and the image is roughly 20 GB — more than a GitHub-hosted runner's free disk once a cook is added.
- For those reasons Android UE builds on GitHub Actions are normally run on a **self-hosted runner**: the machine that already has the editor and SDK installed.

## One-time runner setup

Any Windows, macOS, or Linux machine that can package the project from the editor can be the runner. Requirements match [`BUILD_ANDROID.md`](BUILD_ANDROID.md) §1: Unreal Engine 5.4, Android SDK 34 / NDK r25b / JDK 17 / build-tools 34.0.0, and enough disk for a cook (allow 30 GB+).

1. **Register the runner.** Repository → Settings → Actions → Runners → *New self-hosted runner*, then follow the generated download/config commands. When asked for labels, keep the default `self-hosted`, add the OS label, and add **`unreal-5.4`** — the workflow targets `runs-on: [self-hosted, unreal-5.4]`.
2. **Install it as a service** so it survives logout, and run it as the same user account that installed Unreal Engine (the engine's derived data cache and per-user config live there).
3. **Set environment variables for the runner service** (system/user environment on Windows, then restart the service):

   | Variable | Example | Purpose |
   | --- | --- | --- |
   | `UE_ROOT` | `C:\Program Files\Epic Games\UE_5.4` | Engine install; the workflow also probes default install paths |
   | `ANDROID_HOME` | `C:\Users\you\AppData\Local\Android\Sdk` | Android SDK |
   | `NDKROOT` | `...\Android\Sdk\ndk\25.1.8937393` | NDK r25b |
   | `JAVA_HOME` | `C:\Program Files\Eclipse Adoptium\jdk-17...` | JDK 17 |

4. **Install the GitHub CLI (`gh`)** and make sure it is on the runner's `PATH`; the release step uses it.
5. On Windows, keep **Git for Windows** installed — the workflow uses `shell: bash`, which the runner resolves to Git Bash.

Verify the machine can package manually before trusting CI:

```
<UE_ROOT>\Engine\Build\BatchFiles\RunUAT.bat -help
```

## Running the workflow

**Actions → Build Android APK → Run workflow**, then choose:

- **configuration:** `Development` (installable debug-style APK, signed with the engine's debug keystore) or `Shipping`.
- **texture_format:** `ASTC` for modern Vulkan/ES 3.1 devices, `Multi` for a device matrix.
- **release_tag:** optional. Leave empty for an artifact only; set something like `v0.1.0` to also publish a GitHub Release.

Pushing a tag such as `v0.1.0` runs it automatically with `Development` and publishes the release.

The workflow:

1. finds the engine (`UE_ROOT` or a default install path) and warns if the Android environment variables are missing;
2. runs `BuildCookRun -platform=Android -cookflavor=<format> -clientconfig=<config> -cook -build -stage -pak -package -archive`;
3. verifies an `.apk` exists, writes a `.sha256`, and uploads both as the artifact `TILLDIE-<config>-arm64-<run number>`;
4. when a release tag is given, creates or updates that release and prints the direct link in the job summary:

```
https://github.com/<owner>/<repo>/releases/download/<tag>/<apk name>
```

Artifacts require being signed in to GitHub to download; the release link is public and works in a browser or with `curl -L -O`.

Install on a device:

```
adb install -r <apk name>
```

## Shipping builds and signing

`Development` packages are signed with the debug keystore UE generates, so they install on any device with "install unknown apps" enabled. `Shipping` builds pass `-distribution`, which requires a real keystore: configure **Project Settings → Platforms → Android → Distribution Signing** (or an untracked `Config/DefaultEngine.ini` fragment on the runner) with the keystore, alias, and passwords. Never commit the keystore or its passwords — `.gitignore` already excludes `*.keystore`, `*.jks`, and `*.secret`.

## Expected first-run issues

- **Compile errors.** The project has never been compiled; the first CI run is effectively the first build. Fix errors on the runner (or locally) and push. See [`TODO_AND_LIMITATIONS.md`](TODO_AND_LIMITATIONS.md) for the systems most likely to need adjustment (Slate attribute details, audio capture API, socket adapter enumeration).
- **`Failed to load map /Engine/Maps/Entry`.** Use the empty `Boot.umap` fallback in [`BUILD_ANDROID.md`](BUILD_ANDROID.md) §4.
- **Very long first cook.** A cold derived data cache plus ASTC shader compilation can take 30–90 minutes; later runs reuse the runner's cache. The job timeout is 300 minutes.
- **SDK version mismatch.** If packaging complains about SDK/NDK versions, install exactly SDK 34, build-tools 34.0.0, NDK r25b, and JDK 17 — the versions UE 5.4 expects. Note the revision number: Google's SDK repository publishes r25b as **`25.1.8937393`**; `25.1.7744987` (sometimes quoted for UE 5.4) is not downloadable there, so point `NDKROOT` at the r25b directory you actually installed.
