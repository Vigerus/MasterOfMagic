#ifndef GAME_OLD_GAME_BRIDGE_HELPERS_H
#define GAME_OLD_GAME_BRIDGE_HELPERS_H

#include <cassert>
#include <cstdint>

#include "OldGameBridge.h"
#include "ISession.h"

namespace OldGameBridge
{

// The connected one
ISession & GetSession();
bool HasSession();

// The map without other windows, as the background of the next one. It also shows gold, upkeep and so on, so the moment counts.
void ShowMapBehindWindow();

inline int16_t ToShortIndex(FWizardId Wizard)
{
    return static_cast<int16_t>(ToPlayerIndex(Wizard));
}

// Index in _ITEMS, ST_UNDEFINED for none
int16_t ToItemSlot(FItemId Item);
FItemId ToItemId(int Slot);

inline FMapPosition MakePosition(int X, int Y, int Plane)
{
    return FMapPosition{{static_cast<int16_t>(X), static_cast<int16_t>(Y)}, static_cast<EPlane>(Plane)};
}

FItem ReadItemAt(int Slot);     // of _ITEMS
void TakeOverItems();           // after the wizards
bool RollFourPowers();
bool AreVaultsInStep();

// Slot in _UNITS, ST_UNDEFINED for none
int16_t ToUnitSlot(FUnitId Unit);
FUnitId ToUnitId(int Slot);
void TakeOverUnits();           // after the items
void RefreshUnits();            // the window, after the module has changed

// In the module and in _HEROES2
void ChangeHero(FWizardId Wizard, EUnitType Type, const FHero & Hero);

// For methods of a new interface that have no old function behind them
template<typename T>
T NotConnected(T Value)
{
    assert(false && "use the new module for this");
    return Value;
}

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_BRIDGE_HELPERS_H
