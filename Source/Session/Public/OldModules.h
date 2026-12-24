#ifndef SESSION_OLD_MODULES_H
#define SESSION_OLD_MODULES_H

#include <functional>
#include <memory>

#include "IBattles.h"
#include "IHeroes.h"
#include "IItems.h"
#include "ISpells.h"
#include "IUnits.h"
#include "IWizards.h"
#include "RandomGenerator.h"

// Modules that are still played by the old code, behind the new interfaces. A session gives them to its other modules instead of its own.
// Each goes when its module is connected, and at the end this struct.
struct FOldModules
{
    std::unique_ptr<IRandom> Random;
    std::unique_ptr<IWizards> Wizards;      // the module of the session itself, which also keeps _players in step
    std::unique_ptr<IUnits> Units;          // as Wizards, with _UNITS and the heroes in _players
    std::unique_ptr<IHeroes> Heroes;        // as Wizards, with _HEROES2
    std::unique_ptr<IItems> Items;          // as Wizards, with _ITEMS and the vaults
    std::function<bool()> RollFourPowers;   // see CreateItems()
    std::unique_ptr<ISpells> Spells;
    std::unique_ptr<IBattles> Battles;
};

#endif // SESSION_OLD_MODULES_H
