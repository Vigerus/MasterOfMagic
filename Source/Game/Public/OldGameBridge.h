// Connects the old code with the new modules while both live side by side.
//
// Reading and writing the globals as the data of the new modules, and the old functions behind the new interfaces, so a new module can run
// on a real world next to old code that is not converted yet. Goes away together with the old code.
//
// Player index i is the wizard with ID i + 1, and the same for lairs, units and items. The neutral player and "none" are an invalid ID.

#ifndef GAME_OLD_GAME_BRIDGE_H
#define GAME_OLD_GAME_BRIDGE_H

#include <memory>
#include <vector>

#include "BattleState.h"
#include "IBattles.h"
#include "IHeroes.h"
#include "IItems.h"
#include "ILairs.h"
#include "IMapPathfinder.h"
#include "ISpells.h"
#include "ITownMap.h"
#include "ITowns.h"
#include "IUnits.h"
#include "IWizards.h"
#include "OldGameData.h"
#include "RandomGenerator.h"

struct s_BATTLE_UNIT;

namespace OldGameBridge
{

// The wizards belong to the module now, _players is a window onto it (see OldField.h): whatever the old code writes goes to the module at once.
// This is the module of the connected session; a change through it is in the window at once, too.
IWizards & GetWizards();
// For tests: the module and the window are the same.
bool AreWizardsInStep();

FWizardId ToWizardId(int PlayerIndex);
int ToPlayerIndex(FWizardId Wizard);        // NEUTRAL_PLAYER_IDX for an invalid ID

// _LAIRS. Entries that were never used are garbage there and are read as empty.
std::vector<FLair> ReadLairs();
void WriteLairs(const std::vector<FLair> & Lairs);
FLairSites ReadLairSites();

// _players, without the neutral player. Only what FWizard has is read and written.
// Writing changes only the window, not the module.
std::vector<FWizard> ReadWizards();
void WriteWizards(const std::vector<FWizard> & Wizards);
FPowerInput ReadPowerInput();
FGoldIncomeInput ReadGoldIncomeInput(FWizardId Wizard);
FMagicIncomeInput ReadMagicIncomeInput(FWizardId Wizard);

// _UNITS and the heroes in _players. Dead units are left out, so the table must be without them: Delete_Dead_Units(). Writing sets the number of units.
std::vector<FUnit> ReadUnits();
void WriteUnits(const std::vector<FUnit> & Units);
std::vector<FGarrisonedTown> ReadGarrisonedTowns();
FOverlandEnchantmentSet ReadOverlandEnchantments();
FWizardId ReadTimeStop();

// _HEROES2. Name and experience are only right for heroes in EHeroState::Dead, and only those of player 0 are written.
FHero ReadHero(FWizardId Wizard, EUnitType Type);
void WriteHero(FWizardId Wizard, EUnitType Type, const FHero & Hero);

// _ITEMS, without the slots that only serve as a buffer
std::vector<FItem> ReadItems();
void WriteItems(const std::vector<FItem> & Items);

// _CITIES with their queues, and _FORTRESSES with the capital_race in _players. They belong to the module Towns now, and are windows onto it: whatever
// the old code writes goes to the module at once. The slots are in the order of the module.
// WriteTowns() is for tests: it sets the number of towns, but not the roads between them, and the module takes everything over.
std::vector<FTown> ReadTowns();
void WriteTowns(const std::vector<FTown> & Towns);
void AddTownSlot();                 // makes a town of the slot behind the last one, which is filled before
void RemoveTownSlot(int Slot);      // the slots behind it move up, with their queues
// For tests: the module and the window are the same.
bool AreTownsInStep();
void SetGrandVizier(bool bIsOn);    // and the leader of the person's towns
std::vector<FCapital> ReadCapitals();       // one for each wizard, FCapital::bHasFortress says whether it stands
const ITownMap & GetTownMap();
FTownInput ReadTownInput(const FOverlandEnchantmentSet & Enchantments);     // keeps a reference to the enchantments
FTownBonus ReadTownBonus(FWizardId Wizard);

// The battle in battle_units[] and the globals around it. Only while there is one: the arrays are in memory that is used again.
// Writing changes what IBattleRules changes: the units, the sides and the walls. What is only for drawing stays.
FBattleState ReadBattle();
void WriteBattle(const FBattleState & State);
FBattleWorld ReadBattleWorld();
FBattleUnitSource ReadBattleUnitSource(int UnitSlot);           // index in _UNITS
FBattleUnit ReadBattleUnit(const s_BATTLE_UNIT & Old);
void WriteBattleUnit(const FBattleUnit & Unit, s_BATTLE_UNIT & Old);

FTerrainMoveCosts ReadTerrainMoveCosts(EPlane Plane);

// The generator of the old code, with the same state.
std::unique_ptr<IRandom> CreateRandom();

// The old functions behind the new interfaces. They change the globals. What only a person needs (UI) stops with an assert.
std::unique_ptr<IWizards> CreateWizards();      // as GetWizards()
std::unique_ptr<IUnits> CreateUnits();
std::unique_ptr<IHeroes> CreateHeroes();
std::unique_ptr<IItems> CreateItems();
std::unique_ptr<ISpells> CreateSpells();
std::unique_ptr<IBattles> CreateBattles();      // only for lairs: the monsters must be the guards of the lair at the position

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_BRIDGE_H
