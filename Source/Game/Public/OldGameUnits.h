// The units of the module Units for old code, which knows them by their slot in _UNITS.
//
// They belong to the module. _UNITS, and the heroes in _players, are windows onto it: whatever the old code writes into a slot goes to the module at
// once (see OldField.h). Two things differ on purpose:
// - A dead unit is gone from the module at once. Its slot stays, with the owner -1, until Delete_Dead_Units() closes the gap.
// - What only lives in a battle (on plane 9) is not in the module, and a unit that a battle marks as recalled (owner 100) keeps its owner there.

#ifndef GAME_OLD_GAME_UNITS_H
#define GAME_OLD_GAME_UNITS_H

namespace OldGameBridge
{

// For tests: the module and the window are the same.
bool AreUnitsInStep();

// The slot after the last one is filled: from now on it is a unit.
void AddUnitSlot();
void DropLastUnitSlot();
// Closes the gap. The slots behind it move, the units keep their IDs.
void RemoveUnitSlot(int Slot);

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_UNITS_H
