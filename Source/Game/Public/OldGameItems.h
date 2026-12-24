// The items of the module Units for old code, which knows them by their index in _ITEMS.
//
// They belong to the module, _ITEMS and the vaults in _players are windows onto it, for reading. Everything that changes them goes through these
// functions. The slots from LAST_ACTIVE_ITEM_IDX on hold items that are still being made; they are no items yet, and old code writes them.

#ifndef GAME_OLD_GAME_ITEMS_H
#define GAME_OLD_GAME_ITEMS_H

#include <cstdint>

namespace OldGameBridge
{

// For tests: the module and the window are the same.
bool AreItemsInStep();

// All give the slot of the new item, or ST_UNDEFINED when there are too many.
int16_t MakeItem(int Power, int Player, int CostLimit);         // see IItems::CreateRandom()
int16_t MakeItemForMerchant();                                  // any power and cost, as for twelve books of each realm
int16_t AddItem(int SlotOfDraft);                               // a copy of one that is being made

void RemoveItem(int Slot);
void SetVaultItem(int Player, int VaultSlot, int Slot);         // Slot ST_UNDEFINED: empties it

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_ITEMS_H
