#include "ItemSubsystem.h"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <utility>

#include "ItemCalculation.h"
#include "IWizards.h"
#include "RandomGenerator.h"
#include "RandomItem.h"

namespace
{

constexpr size_t MaxItemCount = LAST_ACTIVE_ITEM_IDX;
constexpr int PrefabAttempts = 50;


template<typename TItems>
auto FindItem(TItems & Items, FItemId Id)
{
    return std::find_if(Items.begin(), Items.end(), [Id](const FItem & Item) { return Item.Id == Id; });
}


template<typename TId>
bool AreUnique(std::vector<TId> Ids)
{
    std::sort(Ids.begin(), Ids.end());
    return std::adjacent_find(Ids.begin(), Ids.end()) == Ids.end();
}


// The slot made for this type
int GetOwnSlot(int ItemType)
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

} // namespace


FItemSubsystem::FItemSubsystem(const FItemTables & InTables, const FSpellTable & InSpells, const IWizards & InWizards, IRandom & InRandom, FIdGenerator & InIds,
    std::function<bool()> InRollFourPowers)
    : Tables(InTables)
    , Spells(InSpells)
    , Wizards(InWizards)
    , Random(InRandom)
    , Ids(InIds)
    , RollFourPowers(std::move(InRollFourPowers))
{
    assert(Tables.Prefabs.size() <= UsedPrefabs.size());
}


void FItemSubsystem::FWizardVault::Serialize(FArchive & Archive)
{
    Archive << Wizard << Items;
}


FItemId FItemSubsystem::CreateRandom(int Power, FWizardId Wizard, int CostLimit)
{
    return CreateRandomForBooks(Power, Wizards.Get(Wizard).Books, CostLimit);
}


FItemId FItemSubsystem::CreateRandomForBooks(int Power, const std::array<int, NUM_MAGIC_TYPES> & Books, int CostLimit)
{
    if(const std::optional<size_t> Prefab = PickPrefab(Power, Books, CostLimit))
    {
        // Used up also when there is no room for it
        UsedPrefabs[*Prefab] = true;
        return Add(Tables.Prefabs[*Prefab].Item);
    }
    const std::optional<bool> bCanHaveFour = RollFourPowers ? std::optional(RollFourPowers()) : std::nullopt;
    return Add(Calculate(RollItemDesign(Power, CostLimit, Tables, Spells, Random, bCanHaveFour)));
}


std::optional<size_t> FItemSubsystem::PickPrefab(int Power, const std::array<int, NUM_MAGIC_TYPES> & Books, int CostLimit)
{
    for(int Attempt = 0; Attempt < PrefabAttempts; Attempt++)
    {
        const size_t Prefab = static_cast<size_t>(Random.Roll(NUM_PREFAB_ITEMS) - 1);
        if((Prefab < Tables.Prefabs.size()) && IsSuitable(Prefab, Power, Books, CostLimit))
        {
            return Prefab;
        }
    }
    return std::nullopt;
}


bool FItemSubsystem::IsSuitable(size_t Prefab, int Power, const std::array<int, NUM_MAGIC_TYPES> & Books, int CostLimit) const
{
    const FPrefabItem & Info = Tables.Prefabs[Prefab];

    const bool bHasBooks = std::equal(Books.begin(), Books.end(), Info.Books.begin(), [](int Owned, int Needed) { return Owned >= Needed; });
    const bool bFitsPower = (Power == 1) ? !Info.bHasSpecialPowers : ((Power != 2) || Info.bHasSpecialPowers);
    const bool bFitsCost = (CostLimit == 0) || ((Info.Item.Cost <= CostLimit) && (Info.Item.Cost >= CostLimit / 2));
    return !UsedPrefabs[Prefab] && bHasBooks && bFitsPower && bFitsCost;
}


FItemId FItemSubsystem::Add(const FItem & Item)
{
    if(Items.size() >= MaxItemCount)
    {
        return FItemId();
    }
    Items.push_back(Item);
    Items.back().Id = Ids.Create<FItemId>();
    return Items.back().Id;
}


void FItemSubsystem::Remove(FItemId Item)
{
    const auto Found = FindItem(Items, Item);
    assert((Found != Items.end()) && "no item with this ID");
    if(Found == Items.end())
    {
        return;
    }
    Items.erase(Found);
    for(FWizardVault & Vault : Vaults)
    {
        std::replace(Vault.Items.begin(), Vault.Items.end(), Item, FItemId());
    }
}


const FItem * FItemSubsystem::Find(FItemId Item) const
{
    const auto Found = FindItem(Items, Item);
    return (Found != Items.end()) ? &*Found : nullptr;
}


FItem FItemSubsystem::Calculate(const FItemDesign & Design) const
{
    return CalculateItem(Design, Tables, Spells);
}


IItems::FVault FItemSubsystem::GetVault(FWizardId Wizard) const
{
    const auto Found = std::find_if(Vaults.begin(), Vaults.end(), [Wizard](const FWizardVault & Vault) { return Vault.Wizard == Wizard; });
    return (Found != Vaults.end()) ? Found->Items : FVault();
}


void FItemSubsystem::SetVaultItem(FWizardId Wizard, int Slot, FItemId Item)
{
    const bool bIsPossible = Wizard.IsValid() && (Slot >= 0) && (Slot < NUM_VAULT_ITEM_SLOTS) && (!Item.IsValid() || Find(Item));
    assert(bIsPossible);
    if(!bIsPossible)
    {
        return;
    }
    auto Found = std::find_if(Vaults.begin(), Vaults.end(), [Wizard](const FWizardVault & Vault) { return Vault.Wizard == Wizard; });
    if(Found == Vaults.end())
    {
        Found = Vaults.insert(Found, FWizardVault{Wizard, {}});
    }
    Found->Items[static_cast<size_t>(Slot)] = Item;
}


bool FItemSubsystem::HasValidItems() const
{
    std::vector<FItemId> ItemIds;
    std::transform(Items.begin(), Items.end(), std::back_inserter(ItemIds), [](const FItem & Item) { return Item.Id; });
    return (Items.size() <= MaxItemCount) && AreUnique(ItemIds)
        && std::all_of(Items.begin(), Items.end(),
            [](const FItem & Item) { return Item.Id.IsValid() && (Item.Type >= it_Sword) && (Item.Type <= it_Platemail); });
}


bool FItemSubsystem::HasValidVaults() const
{
    std::vector<FWizardId> Owners;
    std::transform(Vaults.begin(), Vaults.end(), std::back_inserter(Owners), [](const FWizardVault & Vault) { return Vault.Wizard; });
    const auto ExistsOrIsEmpty = [this](FItemId Item) { return !Item.IsValid() || Find(Item); };
    return AreUnique(Owners)
        && std::all_of(Vaults.begin(), Vaults.end(), [&ExistsOrIsEmpty](const FWizardVault & Vault)
            { return Vault.Wizard.IsValid() && std::all_of(Vault.Items.begin(), Vault.Items.end(), ExistsOrIsEmpty); });
}


std::vector<size_t> FItemSubsystem::GetUsedPrefabs() const
{
    std::vector<size_t> Result;
    for(size_t Prefab = 0; Prefab < UsedPrefabs.size(); Prefab++)
    {
        if(UsedPrefabs[Prefab])
        {
            Result.push_back(Prefab);
        }
    }
    return Result;
}


void FItemSubsystem::TakeOver(std::vector<FItem> InItems, const std::vector<size_t> & InUsedPrefabs)
{
    Items = std::move(InItems);
    Vaults.clear();
    UsedPrefabs = {};
    for(const FItem & Item : Items)
    {
        Ids.Reserve(Item.Id.GetValue());
    }
    for(const size_t Prefab : InUsedPrefabs)
    {
        UsedPrefabs[Prefab] = true;
    }
}


void FItemSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Items", 1, [&]
    {
        Archive << Items << Vaults << UsedPrefabs;
        Archive.Require(HasValidItems() && HasValidVaults());
    });
}


bool FitsSlot(int ItemType, int SlotType)
{
    const int OwnSlot = GetOwnSlot(ItemType);
    switch(SlotType)
    {
        case ist_SwordStaff_Slot:
            return (OwnSlot == ist_Sword_Slot) || (OwnSlot == ist_Staff_Slot);
        case ist_Bow_Slot:
            return (OwnSlot == ist_Sword_Slot) || (OwnSlot == ist_Bow_Slot);
        default:
            return OwnSlot == SlotType;
    }
}


std::unique_ptr<IItems> CreateItems(const FItemTables & Tables, const FSpellTable & Spells, IWizards & Wizards, IRandom & Random, FIdGenerator & Ids,
    std::function<bool()> RollFourPowers)
{
    return std::make_unique<FItemSubsystem>(Tables, Spells, Wizards, Random, Ids, std::move(RollFourPowers));
}
