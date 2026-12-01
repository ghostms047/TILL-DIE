# Architecture

TILL DIE is a single runtime module, `TillDie`, written in C++ and configured so that a stock UE 5.4 build produces the whole game. There are no Blueprints, no widgets authored in UMG, no imported assets, and no `.umap` level content.

## Why everything is procedural

The project was authored as text. Binary assets (meshes, textures, sounds, levels, widget blueprints) cannot be authored as source, so the game deliberately uses only things that can be expressed in code:

| Need | Solution |
| --- | --- |
| Geometry | `/Engine/BasicShapes/Cube` (and cylinder/sphere) instanced at runtime with per-prop materials and scales |
| Levels | Authored room rectangles in `TillDieLocations.cpp`, assembled by `ATDLocationBuilder` |
| UI | Slate widgets built in C++ (`TillDieUI.cpp`) |
| Audio | Procedurally synthesized `USoundWaveProcedural` cues (`TillDieAudio.cpp`) |
| Localization | Runtime string table (`TillDieStrings.cpp`) keyed by `FName` |
| Navigation | Custom A* grid pathfinding built from the generated geometry |

That also keeps the APK small and the build reproducible.

## Module map

```
TILLDIE.uproject            Modules: TillDie (Runtime), plugins: AudioCapture, AndroidPermission, OnlineSubsystemNull
Source/TillDie/Public|Private
  TillDie.h/.cpp                 Module implementation + log category
  TillDieTypes.h                 Enums, structs (entity definitions, mission config, save-adjacent types, results)
  TillDieRegistry.h/.cpp         Content registry: 12 entities, 13 equipment items, evidence metadata, difficulty profiles
  TillDieStrings.h/.cpp          EN/FA string table (~200 keys) resolved at runtime
  TillDieSaveGame.h              USaveGame holding profile, settings, purchases
  TillDieGameInstance.h/.cpp     Persistence, settings application, LAN discovery/hosting, app lifecycle, toasts
  TillDieLocations.h/.cpp        8 authored locations (rooms, links, spawn transforms)
  TillDieInteractable.h          UINTERFACE for everything the player can use
  TillDieWorldObjects.h/.cpp     Power system, room lights, doors, switches, props, hiding spots, breaker, van, charger
  TillDieLocationBuilder.h/.cpp  Runtime level assembly, nav grid + A*, residue spawning
  TillDieEntity.h/.cpp           Entity actor: state machine, traits, manifestations, hunts, kills, sensors
  TillDieSanityComponent.h/.cpp  Fear/sanity drain, hunt effects, recovery
  TillDieCharacter.h/.cpp        First-person pawn: camera, flashlight, hiding, equipment, death
  TillDiePlayerState.h/.cpp      Replicated per-player state (name, ready, status, evidence mask, money/XP)
  TillDiePlayerController.h/.cpp Touch input, prompts, spectator, host/join/start RPCs, results, UI host
  TillDieEquipment.h/.cpp        Equipment base class + 13 device implementations
  TillDieGameState.h/.cpp        Replicated session state: phase, evidence, objectives, hunt, power, subtitles
  TillDieGameMode.h/.cpp         Lobby, mission lifecycle, objectives, evidence validation, rewards, extraction
  TillDieAudio.h/.cpp            Procedural cue library and spatial playback
  TillDieVoice.h/.cpp            Mic capture, chunked RPC transport, per-speaker playback, radio callout
  TillDieUI.h/.cpp               Slate root: menus, lobby, HUD, journal, results, settings, credits
```

## Authority and replication

The host is an authoritative **listen server** (`AGameModeBase` subclass). Clients send intent; the server decides.

| State | Owner | Replication |
| --- | --- | --- |
| Phase (Lobby/Prep/Mission/Results) | `ATDGameState` | `ReplicatedUsing` phase + countdown |
| Evidence mask + per-player marks | `ATDGameState`, `ATDPlayerState` | Replicated |
| Entity identity, state, hunt timer | `ATDEntity` | `ReplicatedUsing` state/identity; server simulates |
| Player health, status, money, XP | `ATDPlayerState` | Replicated |
| Equipment placement, battery, readings | `ATDEquipmentActor` | Actor replication + server RPCs for use |
| Doors, lights, power, breaker | `ATDWorldObjects` | Replicated booleans/float; interaction RPCs |
| Objectives and rewards | `ATDGameMode` | Multicast to all, results sent per controller |
| Voice audio | `ATDVoiceComponent` | Unreliable server→multicast chunk RPCs |

Client→server calls are `Server*` RPCs with `WithValidation` where input is involved (`Interact`, `UseEquipment`, equipment `ServerUse`, lobby config, ready). The server re-checks range, ownership, phase, and cooldowns before applying anything, so a modified client cannot place equipment through walls, mark fake evidence, or start a hunt.

Movement, sprint, crouch and look are standard `ACharacter` replication (client-authoritative movement with server correction), which is the normal trade-off for a LAN co-op game.

### Sessions

`UTDGameInstance` replaces OnlineSubsystem sessions with a small custom protocol:

- **Beacon:** host broadcasts a `FTDLanBeacon` packet (protocol 3: name, map, difficulty, players/max, port) over UDP **27101** every 2 s; clients bind and collect sessions into a list with timeout pruning.
- **Ping responder:** hosts answer direct probes on **27102** so a manually typed IP can confirm reachability.
- **Connection:** `ClientTravel("<ip>:7777")`; the map is the shared empty entry map and the GameMode builds the lobby for the arriving player.
- **Hosting:** `ServerTravel("/Engine/Maps/Entry?listen?MaxPlayers=N")`, then the GameMode reads the pending host configuration (location, difficulty, seed, player count) from the GameInstance.

No internet service, account, or matchmaking is involved at any point.

## Runtime world generation

1. `ATDGameMode::StartMission` picks the location definition (`FTDLocations::Get(MapIndex)`), spawns `ATDLocationBuilder`, and calls `BuildServer(Location, Seed)`.
2. The builder lays out rooms as rectangles, emits walls per room edge, carves door openings where two rooms share an edge (plus one exterior door), and adds floors/ceilings.
3. It then places doors, room lights, light switches, the breaker, furniture props (seeded placement), hiding spots, the exit van, and the charging station.
4. Every mesh is an instanced `/Engine/BasicShapes` primitive with a colour-tinted dynamic material, so all geometry batches into a few draw calls.
5. Nav grid: 50 cm cells over the building bounds, walkability derived from the generated geometry with a clearance check. A* on that grid drives entity pathing; `IsWalkableLocation`, `GetRandomPointInRoom`, and line-of-sight checks come from the same builder.
6. Evidence residue (UV handprints, distortion marks) is seeded per room by `SpawnResidueForRoom`.

Because the builder is deterministic given `(location, seed)`, clients and server agree on the world without transferring level data — only the seed is replicated, and each side builds the same layout locally. Doors/lights/entity are replicated actors on top of that.

## Audio

`TillDieAudio.cpp` synthesizes short `USoundWaveProcedural` buffers at runtime: footsteps, door creaks, breaker hum, EMF clicks, camera shutter, spirit-box static, hunt stingers, whispers, and the ambient room tone. Playback goes through `UGameplayStatics::SpawnSoundAtLocation` where spatialization matters (`bAllowSpatialization`, attenuation), so directionality works with headphones. Subtitles are surfaced through `ATDGameState` so the same cues are accessible without audio.

## Voice

`UTDVoiceComponent` captures the microphone with `Audio::FAudioCapture` (1024-frame callbacks), compresses each chunk to 8-bit PCM, and sends it as an **unreliable** server RPC that multicasts to everyone except the speaker. Playback is a per-speaker procedural sound wave with a small jitter buffer. Push-to-talk, mute, and voice volume are settings. `TD_ENABLE_VOICE` (in `TillDieVoice.h`) can disable capture entirely for builds or devices without a mic; the positional radio callout (`ServerCallout`) always works and never needs the microphone.

Voice is intentionally a convenience layer: gameplay-critical communication (objectives, evidence, hunt warnings) is also delivered as text/subtitles and radio callouts, so the game is fully playable without it.

## UI

`STillDieRoot` is added to the viewport by `ATDPlayerController` and owns every screen:

- Menu layer: main menu, host setup, join (discovery + manual IP), equipment shop/loadout, journal, stats, settings, credits, lobby, results, pause.
- HUD: phase/timer, objectives, evidence list, sanity, battery, equipment readout, crosshair, interaction prompt, subtitles, toasts, player list.
- Input: a custom `STDVirtualJoystick` (painted with Slate draw elements), a look area that feeds relative touch deltas to the controller, and scalable action buttons.

All text resolves through `FTDStrings::Get(Key)`, so switching language at runtime rebuilds the visible page. Because the string table returns `FString`/`FText` at read time, it works identically on server and client without replicating text.

## Persistence

`UTDSaveGame` (slot `TillDieProfile`) stores display name, money, XP, level, owned equipment and tiers, loadout, settings (graphics, audio, controls, accessibility), and language. It is written on meaningful changes (purchase, upgrade, mission result, settings apply) and loaded on `Init`. There is no cloud save and no account.

## Failure handling

- If the host leaves, clients are returned to the menu with a toast rather than hanging.
- If no location builder exists (e.g. a client receives entity state before world build), queries fall back gracefully instead of dereferencing null.
- If the journal/entity definitions are missing for an ID, the UI shows an "unknown" entry instead of crashing.
- `ATDGameMode::CleanupLocation` destroys every spawned world object between missions, so repeated sessions do not leak actors.
