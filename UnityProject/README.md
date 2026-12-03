# TILL DIE — Unity project

A first-person, LAN co-op paranormal investigation game for Android (ARM64), built for Unity
2022.3 LTS with URP. Everything in this project is original: 18 entities, 12 evidence categories,
8 locations, weapons-grade deduction journal, paranormal event director, hunt system, equipment,
progression and UI were written for this game only. No third-party art, audio, maps, text or code is
included, and the project ships **no binary assets at all** — materials, textures, meshes, ghost
bodies, equipment models, sound effects and ambience are generated at runtime from code.

---

## 1. Requirements

- **Unity 2022.3 LTS** (project pin: `2022.3.62f1`) with **Android Build Support**,
  including **SDK/NDK tools** and **OpenJDK**.
- Target device: Android 8.0 (API 26) or newer, ARM64, landscape.
- If the exact editor patch is missing, the Hub will offer the closest 2022.3 build — any 2022.3
  version works.

## 2. First run

1. Open `UnityProject/` in Unity Hub.
2. Wait for the first import. `Assets/Editor/TillDieProjectSetup.cs` then configures the project
   automatically: creates the URP asset, sets Linear colour space, IL2CPP + ARM64, API 26 minimum,
   landscape-only, Vulkan/GLES3, and creates `Assets/Scenes/Bootstrap.unity` plus the build scene list.
   (Re-run any time from **TILL DIE → Configure Project**.)
3. Press **Play**. The game bootstraps itself from any scene
   (`[RuntimeInitializeOnLoadMethod]`), so an empty scene is enough.

## 3. Controls

**Touch (Android)**

| Control | Action |
| --- | --- |
| Left stick | Move |
| Right side drag | Look |
| Use (large) | Fire the held tool / log a reading |
| Use (upper) | Context interaction: doors, hiding, pickups, reviving |
| Sprint (hold) | Run, drains stamina |
| Crouch | Toggle crouch (quiet, and safe from some entities) |
| Torch | Toggle the suit torch |
| Slots 1–4 | Swap equipped item (bottom centre) |
| Journal | Open the deduction journal |

**Keyboard / mouse (editor testing)**: WASD, Shift sprint, Ctrl/C crouch, E interact, LMB use,
F torch, 1–4 slots, Q cycle, G drop, J journal, Esc pause.

## 4. What is implemented

**Investigation loop** — arrive, explore, provoke activity, collect evidence with tools, record it in
the journal, eliminate entities, identify the entity, survive hunts, extract, get paid, level up.

**18 original entities** (`Assets/Scripts/Data/EntityDatabase.*.cs`). Each has its own evidence
profile, rolled personality (aggression, curiosity, mobility, territoriality, intelligence, patience,
visibility, interaction rate, hunt tendency, target preference), hunt profile, event bias, signature
ability, rare behaviour and hidden behaviour. Examples of mechanically different behaviour:

- **Mirrorveil** teleports between reflections and switches targets mid-hunt.
- **Hushling** is silent, fast, never opens doors, and is attracted by noise.
- **Cinder Monk** raises room temperature and drains equipment batteries.
- **Sumpwalker** never leaves its wing and its territory seals during hunts.
- **Grey Warden** locks doors, checks hiding places, cannot enter rooms whose door is open.
- **Tallowman** writes new markings every time it is photographed.
- **The Ninth Guest** mimics teammate callouts and only hunts isolated players.
- **Ironsmith** accelerates continuously during a hunt.
- **Thornwidow** moves above the light and cannot sense crouching players.
- **Glass Saint** freezes completely while observed.
- **Redmatron** ignores wards, requires three confirmed evidence before hunting, and sees through walls.

**12 evidence categories** (`EvidenceType.cs`): electromagnetic, thermal, paranormal audio, visual
manifestation, writing/markings, ultraviolet trace, environmental reaction, motion, radio response,
object manipulation, digital interference, residual imprint. Evidence is *gated by the simulation*:
`EvidenceProbe` checks the entity's authored `Presence` (guaranteed / conditional / behavioural / rare /
suppressed / absent) against its live state, distance and difficulty before anything can be logged.

**Deduction journal** — every evidence row can be marked Confirmed / Possible / Impossible; the
remaining entity list is recomputed from those marks, and identification is submitted from the same
screen.

**Ghost AI** — a real state machine with 13 states (dormant, roaming, investigating, watching,
interacting, manifesting, disturbing, chasing, hunting, searching, retreating, switching target,
returning) driven by distance, noise, light, sanity, hiding, equipment use, time and the rolled
personality. Movement uses A* over a generated navigation grid, so no NavMesh bake is required.

**Paranormal events** — lamps dying, flickering chains, doors moving, props displaced, whispers,
distant footsteps, shadow figures, electrical faults, temperature shifts, equipment interference and
player-specific hallucinations, all weighted by the entity's event bias.

**Hunts** — configurable duration/cadence, door sealing, light failure, hiding-place checks,
speed ramps, target switching, and per-entity preconditions (see entity list).

**Fear/sanity** — drains from darkness, isolation, presence, manifestations, hunts and specific
abilities; it drives breathing, audio low-pass, camera shake, hallucinations and ghost targeting.

**Equipment** — 14 tools with batteries, live readouts, deployment, pickups and real evidence output:
field meter, thermal probe, spirit radio, UV torch, still camera, video camera, motion sensor, field
recorder, chalk kit, paranormal sensor, torch, strong torch, ward, resonance emitter.

**Locations** — Rowan House, Pinewood Motel, Hearth Cabin, Ashfield School, Mercy Ward, Dock 9
Warehouse, Sublevel Four, Veyra Apartments. Rooms and corridors are authored as rectangles; doorways
are carved automatically at shared walls; lights, props, hiding spots and windows are furnished
procedurally, and the ghost's favourite room is biased toward the entity's preferred area names.

**Multiplayer** — host/join over LAN with UDP discovery (port 27101) and a TCP session (port 7777),
up to 4 players. Authoritative host; synced players, doors, lamps, props, ghost state, evidence,
journal marks, hunts, deaths, revives, hiding, breaker state, chat and extraction.

**Progression** — money, XP, investigation levels, equipment purchases, loadout selection, location
unlocks, persistent save via `PlayerPrefs`. No paid currency, no pay-to-win.

**UI** — main menu, multiplayer, equipment, journal, progress, settings, credits, HUD, pause and
results, built at runtime in UGUI. English and Persian, with a manual right-to-left reorder for the
legacy text renderer.

**Audio** — all synthesised at runtime: footsteps, breathing, whispers, creaks, radio static, sweep,
EVP voice, electrical buzz, metal impact, choir, scream, heartbeat, hunt tone and per-location
ambience beds. Silence is used deliberately.

**Performance** — geometry batched into three meshes per location (floors/walls/ceilings) instead of
hundreds of objects, distance-culled lamps, vertex-lit point lights, no real-time shadows on the sun
in Low, particle budget caps, object-free pooling for audio, AI thinking at 3.5 Hz, and Low/Medium/High
presets applied to shadows, AA, pixel light count, LOD bias and fog distance. Target: 30 FPS Low,
60 FPS Medium/High.

## 5. Building the APK

**From the editor:** TILL DIE → Build Android APK. Output: `Builds/TILLDIE-arm64.apk`.

**Headless (CI):**

```bash
Unity -batchmode -quit -projectPath UnityProject \
  -executeMethod TillDie.EditorTools.BuildAndroid.BuildFromCommandLine
```

Environment variables: `TILLDIE_OUTPUT` (folder), and optionally `TILLDIE_KEYSTORE`,
`TILLDIE_KEYALIAS`, `TILLDIE_KEYPASS` for a release keystore. Without a keystore Unity signs with the
debug key, which installs fine for testing.

Internet permission is requested through `PlayerSettings.Android.forceInternetPermission`, which is
required for LAN play and is set by the project setup script.

## 6. Project layout

```
Assets/Scripts/
  Core/        Bootstrap, Game hub, GameSession (+ network partial), difficulty, settings
  Data/        12 evidence types, 18 entities, 8 maps, 14 equipment definitions
  World/       Map generator, batched geometry, procedural materials, nav grid, doors,
               lamps, hiding spots, props, atmosphere
  Player/      Controller, camera, stamina, noise, death/revive, sanity, interaction, inventory
  Equipment/   Equipment behaviour + procedural model factory
  AI/          Ghost state machine, personality rolls, abilities, procedural ghost bodies
  Systems/     Evidence, journal, events, hunts, objectives, procedural audio, audio director
  Net/         Protocol + TCP/UDP transport and LAN discovery
  UI/          Localisation, widget factory, touch controls, menu/HUD/journal/shop/progress
Assets/Editor/ Project setup and Android build
```

## 7. Honest limitations

- **Not compiled or run in this environment.** The container has no Unity installation, so the C#
  was verified with a Roslyn syntax pass only. Open the project once in Unity 2022.3 to confirm
  compilation against the real Unity assemblies; the first import will surface any API drift.
- **Lighting is real-time.** Geometry is generated at runtime, so lightmaps cannot exist until you
  run **TILL DIE → Generate Level Preview In Scene** and bake from the Lighting window. The shipped
  build uses a single shadowed directional light plus culled vertex-lit lamps.
- **Persian text** uses an OS font (`Noto Naskh Arabic` / `Tahoma` fallbacks) because no font file is
  bundled; on a device without an Arabic-capable font, Persian falls back to English glyphs. The RTL
  reorder is a best-effort line reversal, not full bidi shaping. For production, drop a licensed
  Persian font into `Assets/Fonts` and point `Localization.PersianFont` at it.
- **Volumetric fog** is faked with dense linear fog plus drifting mist quads, not a volumetric
  renderer — that is what keeps it viable on low-end Android hardware.
- **No profiler run.** The optimisation work is architectural (batching, culling, budgets) but frame
  rate on real devices still needs measuring on target hardware.

## 8. Screenshots

Two menu commands write PNGs to `Screenshots/` at the project root:

- **TILL DIE → Capture Screenshots** renders 1600×900 stills of four real levels (room view +
  entity sighting each), a line-up of all eighteen entity bodies, and an individual portrait per
  entity. It calls the same `MapGenerator` and `GhostVisuals` the game uses, with the game's own
  moonlight, fog and torch values, so nothing in the images is mocked up. Real-time lighting only —
  bake first if you want lightmaps in the shots.
- **TILL DIE → Capture UI Screenshot (Play Mode)** enters play mode, lets the runtime UI build, saves
  the real main menu, then leaves play mode again. The menus are constructed at runtime, which is why
  they need a play-mode pass.

Do not use `Assets/Editor/TillDieScreenshots.cs` for press material before checking the output — the
cameras are placed automatically and may need a nudge per map.
