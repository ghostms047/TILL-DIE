#pragma once

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"

DECLARE_LOG_CATEGORY_EXTERN(LogTillDie, Log, All);

/** Network port used by the host for the LAN game. */
#define TD_GAME_PORT 7777
/** UDP port used by the LAN session beacon (no internet required). */
#define TD_BEACON_PORT 27101
/** Protocol version for beacon payloads. Bump when the format changes. */
#define TD_BEACON_PROTOCOL 3

/** Max players supported by a lobby (design cap, see spec section 1). */
#define TD_MAX_PLAYERS 4
