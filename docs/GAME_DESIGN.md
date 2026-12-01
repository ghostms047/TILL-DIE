# Game design

> Investigate. Survive. Escape.

TILL DIE is a 1–4 player co-op paranormal investigation game for Android. A crew of investigators enters a haunted location, gathers evidence with instruments, narrows down the entity in a journal, and escapes before it kills them. Everything below is implemented in code; numbers are read from `TillDieRegistry.cpp`, `TillDieLocations.cpp`, and the gameplay classes.

## Loop

1. **Lobby** — host picks a location and difficulty, everyone buys/upgrades equipment and fills a 4-slot loadout, marks ready.
2. **Preparation** — the crew spawns outside the exit van. Gear can be placed and cameras monitored before entering.
3. **Investigation** — players enter, restore power, place sensors and cameras, and provoke the entity to generate evidence.
4. **Identification** — evidence marks are recorded in the journal; candidates are filtered down to one entity.
5. **Hunt** — as aggression rises, the entity manifests, hunts, and can kill. Hiding, darkness, doors, and distance matter.
6. **Extraction** — with the entity identified, players return to the van to leave.
7. **Results** — payout for evidence, objectives, survival, and a correct identification; XP and levels persist locally.

## Evidence (9 types)

| Evidence | Produced by | Notes |
| --- | --- | --- |
| Electromagnetic | EMF reader | Requires the entity to be near and active |
| Freezing | Thermometer | Room temperature drop around the entity |
| UV Residue | UV torch | Handprints and glyphs seeded in the entity's favourite room |
| Voice Response | Spirit box | Direct question/answer loop with the entity |
| Spectral Writing | Writing book | Place it, leave the room, come back to a reply |
| Apparition | Photo/video camera | Visual capture during manifestation |
| Motion Anomaly | Motion sensor | Triggered by non-player movement |
| Disturbance | Sound sensor, props | Knocks, whispers, object movement |
| Distortion | Video camera, EMF reader | Interference on electronic equipment |

Each of the 12 entities is defined by **exactly three** of these, and no two entities share a combination, so identification is always solvable by deduction. The journal shows every entity with its three evidence slots; marking evidence greys out entities that no longer fit. On Nightmare the journal's entity names are hidden until the evidence is complete (a difficulty flag in the registry).

## Entities (12)

The twelve entities are the Warden of Ash, the Hollow Bride, Saltbound Child, The Quiet Tenant, The Lampkeeper, The Murmur, Pale Weaver, The Still Man, Cinder Sister, The Long Guest, Hollow Choir, and The Understory.

Defined in `FTDLibrary::Entities()` with: name, lore, 3 evidence, a dominant **trait**, base aggression, sanity drain multiplier, movement speed, favourite room, apparition colour, and a hint. Traits shape behaviour:

| Trait | Behaviour |
| --- | --- |
| Territorial | Stays near its favourite room; hunts are shorter but more frequent there |
| Wanderer | Roams widely, changes rooms often, finds players more easily |
| Technophile | Interferes with electronics, drains batteries, prefers lit rooms |
| Darkness | Stronger in the dark, weakens in light |
| Mirror | Mimics voices/alerts to split the team |
| Deceiver | Fakes evidence-adjacent cues, prefers isolation |
| ... | Additional traits modify hunt trigger rate, manifestation length, and interaction weights |

The entity also has a **favourite room** used by UV residue, temperature drops, and the journal hint ("it prefers the Basement"). The registry's lore and hints are the in-game biology text shown in the journal.

## Entity AI

```
Dormant → Roaming → Investigating → Manifesting → Hunting → Cooldown → Roaming
```

- **Dormant:** quiet for the first part of a mission.
- **Roaming:** picks a walkable target, paths with A*, occasionally triggers an interaction (door, prop, light, device) if a player is close enough for it to matter.
- **Investigating:** moves to a noise/light/voice stimulus; longer investigation raises aggression.
- **Manifesting:** visible apparition, camera-detectable, produces evidence; ends on its own or when observed.
- **Hunting:** warned first (lights flicker, audio stinger, subtitle), then chases the nearest unprotected player; kills on contact; loses track in darkness or behind closed doors.
- **Cooldown:** forced quiet period after a hunt, scaled by difficulty.

Aggression is driven by time spent inside, provocations, equipment use, and team noise, and is reduced by leaving the building, cutting power, or long quiet periods. Wards protect a player from a kill attempt, and they are consumed.

## Equipment (13, with tiers)

| Equipment | Role |
| --- | --- |
| EMF Reader | Detects field strength; electromagnetic evidence |
| Thermometer | Temperature readings; freezing evidence |
| UV Torch | Reveals residue; UV evidence |
| Spirit Box | Question/answer loop; voice-response evidence |
| Writing Book | Placeable book that something may write in; spectral-writing evidence |
| Photo Camera | Instant apparition evidence, objective photos. The flash disturbs the entity |
| Video Camera | Placeable camera with a live monitor and night vision; apparition evidence |
| Motion Sensor | Placeable tripwire for non-player movement; motion-anomaly evidence |
| Sound Sensor | Placeable microphone; disturbance evidence |
| Flashlight | Standard beam with battery drain |
| Strong Flashlight | Longer throw, wider beam, faster drain; some entities avoid it |
| Tripod | Mounts cameras and sensors so they are not left on the floor |
| Ward Charm | Burns cold near the entity and seals one room for a short time / blocks one kill |

Battery cells are recharged at the **charging station** next to the exit van (part of every location, not a loadout slot).

Each item has a base price, a maximum tier (1–3), and per-tier behaviour (range, accuracy, battery draw, or effect duration). Upgrades are bought with in-game money and persist locally. Loadout is 4 slots; equipment is bought in the lobby shop, and owned items can be freely swapped between slots.

Batteries: devices drain while active, can be swapped for spare cells, and are recharged at the charging station. The flashlight is the only item that also drains while merely held.

## Locations (8)

Authored in `TillDieLocations.cpp` as room rectangles with names, types, and shared-edge doorways, then built at runtime:

1. Maple Street House — suburban family home
2. Hollis Manor — old family estate with a sealed cellar
3. Redfern Farmhouse — isolated farmland and outbuildings
4. Sunset Rest Motel — roadside rooms and a long corridor
5. Ward 9 Clinic — decommissioned clinic ward
6. Ravenhall School — abandoned school building
7. Pier 4 Warehouse — waterfront storage
8. Cedar Block Apartments — residential block

Each location has a name, a short story shown in the lobby, and a room set that includes an entrance, halls, and rooms tagged for entity preference (e.g. Basement, Bedroom, Chapel, Attic). Furniture, prop placement, residue, and the entity's favourite room are seeded, so two visits to the same location differ.

## Difficulty

| | Beginner | Standard | Advanced | Nightmare |
| --- | --- | --- | --- | --- |
| Aggression | ×0.6 | ×1.0 | ×1.25 | ×1.6 |
| Sanity drain | ×0.7 | ×1.0 | ×1.25 | ×1.5 |
| Hunt chance | ×0.55 | ×0.9 | ×1.3 | ×1.6 |
| Evidence clarity | ×1.35 | ×1.0 | ×0.85 | ×0.65 |
| Starting battery cells | 3 | 2 | 2 | 1 |
| Journal names shown | yes | yes | yes | no |
| Reward scale | ×0.8 | ×1.1 | ×1.4 | ×1.9 |

## Sanity and fear

`UTDSanityComponent` drains sanity based on darkness, isolation, proximity to the manifested entity, and time in the building; being in a lit room with teammates recovers it. Low sanity adds breathing/heartbeat audio, visual distortion, false cues, and increases the chance of a hunt. Sanity reaching zero does not instantly kill; it makes the player much easier for the entity to find.

## Objectives

- **Primary:** identify the entity and escape alive.
- **Secondary (per mission):** photograph the entity, cut the breaker during a hunt, cleanse the favourite room, survive without a ward, keep every teammate alive.
- **Bonus (per player):** first to record a given evidence type, correct identification, no deaths.

Objectives are replicated with completion flags and shown in the journal/HUD. Rewards are computed server-side at extraction or mission end and sent to each controller, which applies money/XP and saves.

## Economy and progression

Money is earned per mission (evidence, objectives, survival, difficulty scale). Money buys equipment and tiers in the lobby shop. XP levels the investigator and is shown in Stats. Everything is local to the device — no purchases, no ads, no online economy.

## Death and spectator

A killed player becomes a spectator: they keep the camera, can watch teammates, see subtitles and the HUD, and can still talk. They cannot interact, mark evidence, or block the entity. The mission continues; survivors can still extract. If everyone dies, the mission ends with a failure result and reduced (not zero) payout.

## Accessibility and mobile UX

- Subtitle scale and toggle, HUD opacity, touch-button scale, look sensitivity, invert Y, vibration toggle.
- Big touch targets, left-thumb movement and right-thumb look, no precision-only interactions.
- All critical audio cues are also subtitled; all prompts are text.
- Language switch (English/Persian) at runtime with right-to-left layout for Persian labels.
- Back button and app backgrounding handled: pause/close panel, local pause on focus loss.
