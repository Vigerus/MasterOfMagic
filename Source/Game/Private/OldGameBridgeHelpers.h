#ifndef GAME_OLD_GAME_BRIDGE_HELPERS_H
#define GAME_OLD_GAME_BRIDGE_HELPERS_H

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>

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

// Slot in _CITIES. No ID for a slot without a town.
FCityId ToTownId(int Slot);
void TakeOverTowns();           // after the units
void RefreshTowns();            // the window, after the module has changed

constexpr int16_t GoneLevel = -20;           // in _HEROES2: in service, or lost for good
void TakeOverHeroes(FWizardId Wizard);      // after the units
void RefreshHeroes(FWizardId Wizard);       // the window, after the module has changed

// In bytes from the start of an old table. None: the field is not in it.
template<typename T>
std::optional<size_t> FindOffset(const void * Field, const T * Table, size_t Count)
{
    const std::less<const void *> IsBefore;
    if((Table == nullptr) || IsBefore(Field, Table) || !IsBefore(Field, Table + Count))
    {
        return std::nullopt;
    }
    return static_cast<size_t>(static_cast<const char *>(Field) - reinterpret_cast<const char *>(Table));
}

// For methods of a new interface that have no old function behind them
template<typename T>
T NotConnected(T Value)
{
    assert(false && "use the new module for this");
    return Value;
}

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_BRIDGE_HELPERS_H
