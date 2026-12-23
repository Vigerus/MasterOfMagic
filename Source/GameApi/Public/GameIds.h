#ifndef GAMEAPI_GAME_IDS_H
#define GAMEAPI_GAME_IDS_H

#include "StrongId.h"

// A wizard that takes part in the game, person or not. No wizard (an invalid ID) as the owner means monsters or an independent town.
using FWizardId = TStrongId<struct FWizardIdTag>;

using FUnitId = TStrongId<struct FUnitIdTag>;
using FCityId = TStrongId<struct FCityIdTag>;
using FLairId = TStrongId<struct FLairIdTag>;
using FItemId = TStrongId<struct FItemIdTag>;

#endif // GAMEAPI_GAME_IDS_H
