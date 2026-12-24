#include "OldGameItems.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "LBX_Load.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "STU_GARB.h"
#include "stu_compat.h"

#include "ItemMake.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"

using namespace OldGameBridge;

namespace
{

// Which item of the module is in which slot of _ITEMS. No ID: the slot is free.
std::array<FItemId, LAST_ACTIVE_ITEM_IDX> ItemIds;

constexpr int FreeCost = 0;

template<size_t TSize>
std::string ToString(const char (&Text)[TSize])
{
    return std::string(Text, strnlen(Text, TSize));
}

IItems & Module()
{
    return GetSession().GetItems();
}

int FindFreeSlot()
{
    const auto Found = std::find_if(_ITEMS, _ITEMS + LAST_ACTIVE_ITEM_IDX, [](const s_ITEM & Old) { return Old.cost <= 0; });
    return static_cast<int>(std::distance(_ITEMS, Found));
}

FItem ReadItem(const s_ITEM & Old)
{
    FItem Item;
    Item.Name = ToString(Old.name);
    Item.Icon = Old.icon_idx;
    Item.Type = Old.type;
    Item.Cost = Old.cost;
    Item.Attack = Old.attack;
    Item.ToHit = Old.tohit;
    Item.Defense = Old.defense;
    Item.Moves = Old.moves2;
    Item.Resistance = Old.resistance;
    Item.SpellSkill = Old.spell_skill;
    Item.SpellSave = Old.spell_save;
    Item.Powers = Old.powers;
    Item.Spell = static_cast<ESpell>(static_cast<uint8_t>(Old.embed_spell_idx));
    Item.SpellCharges = Old.embed_spell_cnt;
    return Item;
}

// As Create_Item_Record() does
int GetSlotType(int ItemType)
{
    switch(ItemType)
    {
        case it_Bow:
            return ist_Bow_Slot;
        case it_Staff:
        case it_Wand:
            return ist_Staff_Slot;
        case it_Misc:
            return ist_Misc_Slot;
        case it_Shield:
        case it_Chainmail:
        case it_Platemail:
            return ist_Armor_Slot;
        default:
            return ist_Sword_Slot;
    }
}

void WriteItem(const FItem & Item, s_ITEM & Old)
{
    std::memset(&Old, 0, sizeof(Old));
    stu_strncpy(Old.name, Item.Name.c_str(), sizeof(Old.name) - 1);
    Old.icon_idx = static_cast<int16_t>(Item.Icon);
    Old.Slot_Type = static_cast<int8_t>(GetSlotType(Item.Type));
    Old.type = static_cast<int8_t>(Item.Type);
    Old.cost = static_cast<int16_t>(Item.Cost);
    Old.attack = static_cast<int8_t>(Item.Attack);
    Old.tohit = static_cast<int8_t>(Item.ToHit);
    Old.defense = static_cast<int8_t>(Item.Defense);
    Old.moves2 = static_cast<int8_t>(Item.Moves);
    Old.resistance = static_cast<int8_t>(Item.Resistance);
    Old.spell_skill = static_cast<int8_t>(Item.SpellSkill);
    Old.spell_save = static_cast<int8_t>(Item.SpellSave);
    Old.powers = Item.Powers;
    Old.embed_spell_idx = static_cast<int8_t>(ToIndex(Item.Spell));
    Old.embed_spell_cnt = static_cast<int16_t>(Item.SpellCharges);
}

// The module has just created it. As the old code does, a copy stays in the slot for new items.
int16_t ShowNewItem(FItemId Id)
{
    if(!Id.IsValid())
    {
        return ST_UNDEFINED;
    }
    const int Slot = FindFreeSlot();
    assert((Slot < LAST_ACTIVE_ITEM_IDX) && "the module has room for as many as the window");
    WriteItem(*Module().Find(Id), _ITEMS_writable[RANDOM_ITEM_IDX]);
    _ITEMS_writable[Slot] = _ITEMS[RANDOM_ITEM_IDX];
    ItemIds[static_cast<size_t>(Slot)] = Id;
    return static_cast<int16_t>(Slot);
}

void ShowUsedPrefabs()
{
    for(const size_t Prefab : Module().GetUsedPrefabs())
    {
        _prefab_item_table[Prefab] = 1;
    }
}


// The items of the connected session. _ITEMS and the vaults in _players follow.
class FLinkedItems final : public IItems
{
public:
    FItemId CreateRandom(int Power, FWizardId Wizard, int CostLimit) override
    {
        return ShowCreated(Module().CreateRandom(Power, Wizard, CostLimit));
    }

    FItemId CreateRandomForBooks(int Power, const std::array<int, NUM_MAGIC_TYPES> & Books, int CostLimit) override
    {
        return ShowCreated(Module().CreateRandomForBooks(Power, Books, CostLimit));
    }

    FItemId Add(const FItem & Item) override { return ShowCreated(Module().Add(Item)); }

    void Remove(FItemId Item) override
    {
        const int Slot = ToItemSlot(Item);
        Module().Remove(Item);
        if(Slot != ST_UNDEFINED)
        {
            _ITEMS_writable[Slot].cost = FreeCost;
            ItemIds[static_cast<size_t>(Slot)] = FItemId();
        }
    }

    const FItem * Find(FItemId Item) const override { return Module().Find(Item); }
    FItem Calculate(const FItemDesign & Design) const override { return Module().Calculate(Design); }
    FVault GetVault(FWizardId Wizard) const override { return Module().GetVault(Wizard); }

    void SetVaultItem(FWizardId Wizard, int Slot, FItemId Item) override
    {
        Module().SetVaultItem(Wizard, Slot, Item);
        _players[ToPlayerIndex(Wizard)].Vault_Items[Slot].Refresh(ToItemSlot(Item));
    }

    std::vector<size_t> GetUsedPrefabs() const override { return Module().GetUsedPrefabs(); }
    int GetCount() const override { return Module().GetCount(); }
    void TakeOver(std::vector<FItem>, const std::vector<size_t> &) override { NotConnected(0); }
    void Serialize(FArchive &) override { NotConnected(0); }

private:
    static FItemId ShowCreated(FItemId Id)
    {
        ShowUsedPrefabs();
        ShowNewItem(Id);
        return Id;
    }
};

FLinkedItems & GetItems()
{
    static FLinkedItems Items;      // has no data
    return Items;
}

} // namespace


bool OldGameBridge::AreItemsInStep()
{
    int Count = 0;
    for(int Slot = 0; Slot < LAST_ACTIVE_ITEM_IDX; Slot++)
    {
        const FItemId Id = ItemIds[static_cast<size_t>(Slot)];
        const FItem * Item = Module().Find(Id);
        const bool bIsUsed = (_ITEMS[Slot].cost > 0);
        if((bIsUsed != Id.IsValid()) || (bIsUsed && ((Item == nullptr) || !(*Item == ReadItemAt(Slot)))))
        {
            return false;
        }
        Count += bIsUsed ? 1 : 0;
    }
    const std::vector<size_t> Used = Module().GetUsedPrefabs();
    const bool bSamePrefabs = std::all_of(Used.begin(), Used.end(), [](size_t Prefab) { return _prefab_item_table[Prefab] == 1; })
        && (std::count(_prefab_item_table, _prefab_item_table + NUM_PREFAB_ITEMS, 1) == static_cast<std::ptrdiff_t>(Used.size()));
    return bSamePrefabs && (Module().GetCount() == Count) && AreVaultsInStep();
}


bool OldGameBridge::AreVaultsInStep()
{
    const std::vector<FWizardId> Wizards = GetWizards().GetAll();
    return std::all_of(Wizards.begin(), Wizards.end(), [](FWizardId Wizard)
    {
        const IItems::FVault Vault = Module().GetVault(Wizard);
        const auto & Old = _players[ToPlayerIndex(Wizard)].Vault_Items;
        return std::equal(Vault.begin(), Vault.end(), std::begin(Old), [](FItemId Item, int Slot) { return Item == ToItemId(Slot); });
    });
}


int16_t OldGameBridge::MakeItem(int Power, int Player, int CostLimit)
{
    return ToItemSlot(GetItems().CreateRandom(Power, ToWizardId(Player), CostLimit));
}


int16_t OldGameBridge::MakeItemForMerchant()
{
    std::array<int, NUM_MAGIC_TYPES> Books;
    Books.fill(12);
    return ToItemSlot(GetItems().CreateRandomForBooks(0, Books, 0));
}


int16_t OldGameBridge::AddItem(int SlotOfDraft)
{
    assert(SlotOfDraft >= LAST_ACTIVE_ITEM_IDX);
    return ToItemSlot(GetItems().Add(ReadItem(_ITEMS[SlotOfDraft])));
}


void OldGameBridge::RemoveItem(int Slot)
{
    const FItemId Item = ToItemId(Slot);
    if(Item.IsValid())
    {
        GetItems().Remove(Item);
    }
}


void OldGameBridge::SetVaultItem(int Player, int VaultSlot, int Slot)
{
    GetItems().SetVaultItem(ToWizardId(Player), VaultSlot, ToItemId(Slot));
}


FItemId OldGameBridge::ToItemId(int Slot)
{
    const bool bIsItem = (Slot >= 0) && (Slot < LAST_ACTIVE_ITEM_IDX);
    return bIsItem ? ItemIds[static_cast<size_t>(Slot)] : FItemId();
}


int16_t OldGameBridge::ToItemSlot(FItemId Item)
{
    const auto Found = std::find(ItemIds.begin(), ItemIds.end(), Item);
    const bool bIsThere = Item.IsValid() && (Found != ItemIds.end());
    return static_cast<int16_t>(bIsThere ? std::distance(ItemIds.begin(), Found) : ST_UNDEFINED);
}


// As the original, which asks for the type of the item before it is rolled and gets what was in memory.
bool OldGameBridge::RollFourPowers()
{
    const int16_t Type = Stack_Garbage();
    return (Type < it_Axe) || (Type == it_Staff) || (Type == it_Wand);
}


void OldGameBridge::TakeOverItems()
{
    for(int Slot = 0; Slot < LAST_ACTIVE_ITEM_IDX; Slot++)
    {
        ItemIds[static_cast<size_t>(Slot)] = (_ITEMS[Slot].cost > 0) ? FItemId(static_cast<uint32_t>(Slot + 1)) : FItemId();
    }
    std::vector<size_t> UsedPrefabs;
    for(size_t Prefab = 0; Prefab < NUM_PREFAB_ITEMS; Prefab++)
    {
        if(_prefab_item_table[Prefab] == 1)
        {
            UsedPrefabs.push_back(Prefab);
        }
    }
    Module().TakeOver(ReadItems(), UsedPrefabs);
    for(const FWizardId Wizard : GetWizards().GetAll())
    {
        const auto & Vault = _players[ToPlayerIndex(Wizard)].Vault_Items;
        for(int Slot = 0; Slot < NUM_VAULT_ITEM_SLOTS; Slot++)
        {
            Module().SetVaultItem(Wizard, Slot, ToItemId(Vault[Slot]));
        }
    }
}


FItemTables OldGameBridge::MakeItemTables()
{
    FItemTables Tables;

    std::vector<s_ITEM_POWER> OldPowers(NUM_ITEM_POWER_RECORDS);
    static_assert(sizeof(s_ITEM_POWER) == SZ_ITEM_POWER_RECORD);
    static char PowersFile[] = "ITEMPOW";
    LBX_Load_Data_Static(PowersFile, 0, reinterpret_cast<SAMB_ptr>(OldPowers.data()), 0, NUM_ITEM_POWER_RECORDS, SZ_ITEM_POWER_RECORD);
    for(const s_ITEM_POWER & Old : OldPowers)
    {
        Tables.Powers.push_back({ToString(Old.name), static_cast<uint16_t>(Old.item_types), Old.cost, Old.type, Old.powers});
    }

    std::vector<s_ITEM_DATA> OldPrefabs(NUM_PREFAB_ITEMS);
    static_assert(sizeof(s_ITEM_DATA) == 56);
    static char PrefabsFile[] = "ITEMDATA";
    LBX_Load_Data_Static(PrefabsFile, 0, reinterpret_cast<SAMB_ptr>(OldPrefabs.data()), 0, NUM_PREFAB_ITEMS, sizeof(s_ITEM_DATA));
    for(s_ITEM_DATA & Old : OldPrefabs)
    {
        // As Add_Item() does
        Old.moves = static_cast<int8_t>(Old.moves * 2);
        s_ITEM OldItem;
        std::memcpy(&OldItem, &Old, sizeof(OldItem));

        FPrefabItem Prefab;
        Prefab.Item = ReadItem(OldItem);
        std::copy(std::begin(Old.spellranks), std::end(Old.spellranks), Prefab.Books.begin());
        Prefab.bHasSpecialPowers = (Old.flag != 0);
        Tables.Prefabs.push_back(Prefab);
    }
    return Tables;
}


FItem OldGameBridge::ReadItemAt(int Slot)
{
    FItem Item = ReadItem(_ITEMS[Slot]);
    Item.Id = ToItemId(Slot);
    return Item;
}


std::vector<FItem> OldGameBridge::ReadItems()
{
    std::vector<FItem> Items;
    for(int Slot = 0; Slot < LAST_ACTIVE_ITEM_IDX; Slot++)
    {
        if(_ITEMS[Slot].cost > 0)
        {
            Items.push_back(ReadItemAt(Slot));
        }
    }
    return Items;
}


void OldGameBridge::WriteItems(const std::vector<FItem> & Items)
{
    const std::array<FItemId, LAST_ACTIVE_ITEM_IDX> OldIds = std::exchange(ItemIds, {});
    for(int Slot = 0; Slot < LAST_ACTIVE_ITEM_IDX; Slot++)
    {
        _ITEMS_writable[Slot].cost = FreeCost;
    }
    for(const FItem & Item : Items)
    {
        assert(Item.Id.IsValid());
        // Where it was, or the first free slot
        const auto Known = std::find(OldIds.begin(), OldIds.end(), Item.Id);
        const int Slot = (Known != OldIds.end()) ? static_cast<int>(std::distance(OldIds.begin(), Known)) : FindFreeSlot();
        assert((Slot < LAST_ACTIVE_ITEM_IDX) && !ItemIds[static_cast<size_t>(Slot)].IsValid());
        WriteItem(Item, _ITEMS_writable[Slot]);
        ItemIds[static_cast<size_t>(Slot)] = Item.Id;
    }
}


std::unique_ptr<IItems> OldGameBridge::CreateItems()
{
    return std::make_unique<FLinkedItems>();
}
