# TILL DIE

**TILL DIE** is a first-person co-op paranormal investigation horror game for **Android**, built with **Unreal Engine 5.4** in C++.

> Investigate. Survive. Escape.

Created by **GHOST**
Telegram: **@Mah_S_5**

---

## Status of this repository

This repository contains the **complete source of the game**: C++ gameplay code, configuration, and documentation. It is a code-only project — there are no imported art, audio, or map assets, because every visual, sound, and location in the game is generated at runtime from engine primitives and procedural synthesis (see [Architecture](docs/ARCHITECTURE.md)).

**Important:** this project was authored in a Linux environment without Unreal Engine or the Android toolchain installed, so it has **not been compiled, cooked, or packaged** here. The code has been written and statically reviewed, but the first real build has to happen on a machine with UE 5.4 and the Android SDK/NDK. See [Building for Android](docs/BUILD_ANDROID.md) and [Known limitations](docs/TODO_AND_LIMITATIONS.md).

## What the game is

1–4 players arrive at a haunted location with a van full of equipment. They set up cameras, read instruments, provoke the entity, and log evidence in a journal. The entity roams, reacts, manifests, and eventually hunts. Players must identify it and get out alive — with optional objectives completed for extra pay.

- **Platform:** Android 10+ (arm64, ES 3.1 / Vulkan, mobile renderer)
- **Players:** 1–4, listen-server host + clients
- **Network:** LAN only — Wi-Fi or phone hotspot. No internet, no dedicated servers, no accounts, no matchmaking, no cloud.
- **Perspective:** first person, touch controls (custom joystick + look area + action buttons)
- **Languages:** English and Persian (فارسی), switchable in Settings

## Feature summary

| Area | Implemented in code |
| --- | --- |
| Multiplayer | Host/join over LAN with UDP beacon discovery (port 27101) and manual IP entry; authoritative listen server |
| Player | First-person character, sprint/stamina, crouch, flashlight with battery, sanity/fear, death and spectator |
| Equipment | 13 items with 1–3 upgrade tiers, buying in the lobby, 4-slot loadout, placement, batteries, charging station |
| Evidence | 9 evidence types logged by equipment, journal marks, entity filtering |
| Entities | 12 original entities, each a unique 3-evidence combination, with traits, favourite room, manifestations, hunts |
| AI | Dormant → Roaming → Investigating → Manifesting → Hunting → Cooldown, custom A* grid pathfinding |
| World | 8 hand-authored room layouts built procedurally at runtime, doors, lights, breakers, hiding spots, props |
| Objectives | Primary (identify + escape), secondary (photo, cleanse, breaker), bonus per player |
| Progression | Money, XP, levels, equipment purchases and upgrades, saved locally |
| Presentation | Slate UI, procedural spatial audio, subtitles, toasts, procedural scares |
| Voice | In-game push-to-talk proximity voice over the existing network connection, plus radio callout fallback |

## Quick start (on a machine with UE 5.4)

```
1. Install Unreal Engine 5.4 and the Android toolchain (docs/BUILD_ANDROID.md).
2. Right-click TILLDIE.uproject → Generate Visual Studio project files
   (or run the equivalent for your IDE).
3. Open TILLDIE.uproject, let it compile the TillDie module.
4. Play In Editor with 1–4 clients (LANSession: Play → Number of Players).
5. Package: Platforms → Android → Package Project (ASTC, arm64).
```

The host picks **Play → Host**, chooses a location and difficulty, and shares the IP shown in the lobby (or uses discovery). Clients pick **Play → Join**, tap the discovered session or type the host IP.

## Controls

**Touch (in game)**

- Left half of the screen: virtual joystick (movement)
- Right half: drag to look
- On-screen buttons: interact, flashlight, sprint, crouch, use equipment, secondary action, journal, pause
- Journal: evidence marks, entity filtering, objectives, equipment info
- All touch controls scale and become more transparent from Settings

**Gamepad / keyboard (editor and supported devices)**

| Action | Key | Gamepad |
| --- | --- | --- |
| Move | WASD | Left stick |
| Look | Mouse | Right stick |
| Interact | E | Face button South |
| Flashlight | F | Face button West |
| Sprint | Left Shift | Left stick press |
| Crouch | Left Ctrl | Face button East |
| Use equipment | Left Mouse | Right trigger |
| Secondary equipment action | Right Mouse | Left trigger |
| Cycle equipment | Mouse wheel / 1–4 | D-pad |
| Journal | Tab | Special Right |
| Pause | Escape | Special Left |

The Android back button opens the pause menu or closes the current panel, and backgrounding the app pauses the local session.

## Repository layout

```
TILLDIE.uproject              Project definition (UE 5.4, Android + desktop targets)
Config/                       Engine, game, and input configuration
Source/TillDie.Target.cs      Game target
Source/TillDieEditor.Target.cs Editor target
Source/TillDie/               Runtime module
  Public/                     Headers (types, registry, strings, gameplay classes)
  Private/                    Implementation
Localization/                 Notes on the runtime string table and adding languages
docs/                         Build guide, architecture, design, limitations
```

## Documentation

- [Building for Android](docs/BUILD_ANDROID.md) — SDK/NDK setup, packaging, LAN testing, entry-map fallback
- [Architecture](docs/ARCHITECTURE.md) — module layout, authority and replication, procedural world, audio/voice
- [Game design](docs/GAME_DESIGN.md) — evidence, entities, equipment, maps, difficulty, economy
- [Known limitations and TODOs](docs/TODO_AND_LIMITATIONS.md) — what is real, what is unverified, what is deliberately out of scope
- [Building the APK in CI](docs/CI_APK.md) — self-hosted runner setup, the GitHub Actions workflow, release downloads, signing

## Credits

```
TILL DIE
Created by GHOST
Telegram
@Mah_S_5
```

All names, entities, locations, writing, code, UI, and synthesized audio in this project are original. Genre inspiration only; no assets or content from other games are used.
