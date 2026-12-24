#ifndef UNITS_I_ITEMS_H
#define UNITS_I_ITEMS_H

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

#include "GameIds.h"
#include "HeroDefs.h"
#include "ItemData.h"
#include "Spells.h"
#include "StaticData.h"

class IRandom;
class IWizards;

// What an item is made of: by a wizard, or by a random roll.
struct FItemDesign
{
    int Type = it_Sword;            // it_
    int Icon = 0;
    std::vector<int> Powers;        // up to NUM_ITEM_POWERS indexes into FItemTables::Powers. SpellChargesPower uses Spell.
    ESpell Spell = ESpell::None;
    int SpellCharges = 0;

    static constexpr int SpellChargesPower = 65;
};

// All items of the game, and the vaults of the wizards. What a hero carries is in FUnit.
class IItems
{
public:
    virtual ~IItems() = default;

    // A random item for the books of the wizard: a prefab, or one with random powers. It belongs to nobody yet.
    // Power: 0 any, 1 without special powers, 2 with. CostLimit 0: any cost. No ID when there are too many items already.
    virtual FItemId CreateRandom(int Power, FWizardId Wizard, int CostLimit) = 0;
    // The same for any number of books of each realm. The merchant offers what twelve of all would give.
    virtual FItemId CreateRandomForBooks(int Power, const std::array<int, NUM_MAGIC_TYPES> & Books, int CostLimit) = 0;

    // Adds an item, for example one made with Calculate(). No ID when there are too many items already.
    virtual FItemId Add(const FItem & Item) = 0;
    virtual void Remove(FItemId Item) = 0;

    // None when it is not there (any more). Do not keep the pointer.
    virtual const FItem * Find(FItemId Item) const = 0;

    // The item this design gives, with name and cost, but without adding it.
    virtual FItem Calculate(const FItemDesign & Design) const = 0;

    // The slots in the vault of a wizard. Empty slots have no ID.
    using FVault = std::array<FItemId, NUM_VAULT_ITEM_SLOTS>;
    virtual FVault GetVault(FWizardId Wizard) const = 0;
    virtual void SetVaultItem(FWizardId Wizard, int Slot, FItemId Item) = 0;

    // Indexes in FItemTables::Prefabs, those that will not come again
    virtual std::vector<size_t> GetUsedPrefabs() const = 0;
    virtual int GetCount() const = 0;

    // Only for the old code, which loads and starts games: replaces all items. The vaults are empty afterwards.
    virtual void TakeOver(std::vector<FItem> Items, const std::vector<size_t> & UsedPrefabs) = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

// The slot of a hero that takes this type of item, ist_. A sword-and-staff slot takes all weapons, a bow slot also swords, maces and axes.
bool FitsSlot(int ItemType, int SlotType);

// The tables must live as long as the result.
// RollFourPowers: whether a random item can have four powers instead of three. The original decides it by what is in memory, so the old code gives
// its answer here. Without it the type of the item decides.
std::unique_ptr<IItems> CreateItems(const FItemTables & Tables, const FSpellTable & Spells, IWizards & Wizards, IRandom & Random, FIdGenerator & Ids,
    std::function<bool()> RollFourPowers = {});

#endif // UNITS_I_ITEMS_H
