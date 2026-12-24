#include "ItemCalculation.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace
{

// The powers that give points are the first NUM_ITEM_POWER_BASIC, in groups from +1 upwards.
struct FPointPowers
{
    int First;
    int Count;
    int FItem::* Value;
    int PointsPerStep;
};

constexpr FPointPowers AttackPowers = {0, 6, &FItem::Attack, 1};
constexpr FPointPowers DefensePowers = {6, 6, &FItem::Defense, 1};

constexpr std::array PointPowers =
{
    AttackPowers,
    DefensePowers,
    FPointPowers{12, 3, &FItem::ToHit, 1},
    FPointPowers{15, 4, &FItem::Moves, 2},
    FPointPowers{19, 6, &FItem::Resistance, 1},
    FPointPowers{25, 4, &FItem::SpellSkill, 5},
    FPointPowers{29, 4, &FItem::SpellSave, 1}
};

constexpr std::array<int, 10> BaseCosts = {100, 100, 100, 100, 300, 200, 50, 100, 100, 300};                                                    // index: it_
constexpr std::array<const char *, 10> TypeNames = {"Sword", "Mace", "Axe", "Bow", "Staff", "Wand", "Misc", "Shield", "Chain", "Plate"};        // index: it_
constexpr std::array<const char *, 7> KindNames = {"Strength", "Accuracy", "Defense", "Wizardry", "Power", "Speed", "Protection"};              // index: ipt_

struct FMiscName
{
    int LastIcon;
    const char * Name;
};

constexpr std::array MiscNames =
{
    FMiscName{77, "Amulet"},
    FMiscName{83, "Ring"},
    FMiscName{89, "Cloak"},
    FMiscName{93, "Gauntlet"},
    FMiscName{100, "Helm"}
};

constexpr int CostPerCharge = 20;       // times the casting cost
constexpr size_t MaxNameLength = 26;
constexpr size_t NameBufferSize = 30;


template<typename TTable>
const auto & At(const TTable & Table, int Index)
{
    assert((Index >= 0) && (static_cast<size_t>(Index) < Table.size()));
    return Table[static_cast<size_t>(Index)];
}


bool IsIn(const FPointPowers & Group, int Power)
{
    return (Power >= Group.First) && (Power < Group.First + Group.Count);
}


// To do: FSpellInfo gets a Name, then this is Spells[ToIndex(Spell)].Name.
std::string GetSpellName(const FSpellTable &, ESpell)
{
    return std::string();
}


int GetPowerCost(const FItemDesign & Design, int Power, const FItemTables & Tables, const FSpellTable & Spells)
{
    if(Power == FItemDesign::SpellChargesPower)
    {
        return At(Spells, ToIndex(Design.Spell)).CastingCost * Design.SpellCharges * CostPerCharge;
    }
    const bool bIsDouble = (Design.Type == it_Misc) && (Power < NUM_ITEM_POWER_BASIC);
    return At(Tables.Powers, Power).Cost * (bIsDouble ? 2 : 1);
}


int GetCost(const FItemDesign & Design, const FItemTables & Tables, const FSpellTable & Spells)
{
    int Cost = At(BaseCosts, Design.Type);
    for(const int Power : Design.Powers)
    {
        Cost += GetPowerCost(Design, Power, Tables, Spells);
    }
    // The original calculates with 16 bits, and a result that does not fit wraps around.
    return static_cast<int16_t>(Cost);
}


std::string GetTypeName(const FItemDesign & Design)
{
    if(Design.Type != it_Misc)
    {
        return At(TypeNames, Design.Type);
    }
    const auto Found = std::find_if(MiscNames.begin(), MiscNames.end(), [&Design](const FMiscName & Misc) { return Design.Icon <= Misc.LastIcon; });
    return (Found != MiscNames.end()) ? Found->Name : "Orb";
}


std::string GetPowerName(const FItemDesign & Design, int Power, const FItemTables & Tables, const FSpellTable & Spells)
{
    if(Power == FItemDesign::SpellChargesPower)
    {
        return GetSpellName(Spells, Design.Spell);
    }
    const FItemPowerInfo & Info = At(Tables.Powers, Power);
    return (Power < NUM_ITEM_POWER_BASIC) ? At(KindNames, Info.Kind) : Info.Name;
}


// "+3 Sword of Fireball x2": the attack of a weapon or the defense of an armor, the type, and the last of the other powers in the table
std::string GetName(const FItemDesign & Design, const FItemTables & Tables, const FSpellTable & Spells)
{
    std::vector<int> OtherPowers = Design.Powers;
    std::string Name = GetTypeName(Design);

    bool bHasPlus = false;
    if(Design.Type != it_Misc)
    {
        const FPointPowers & PlusPowers = (Design.Type < it_Misc) ? AttackPowers : DefensePowers;
        const auto Plus = std::find_if(OtherPowers.begin(), OtherPowers.end(), [&PlusPowers](int Power) { return IsIn(PlusPowers, Power); });
        if(Plus != OtherPowers.end())
        {
            Name = "+" + std::to_string(*Plus - PlusPowers.First + 1) + " " + Name;
            OtherPowers.erase(Plus);
            bHasPlus = true;
        }
    }

    if(!OtherPowers.empty())
    {
        const int Power = *std::max_element(OtherPowers.begin(), OtherPowers.end());
        Name += " of " + GetPowerName(Design, Power, Tables, Spells);
        if((Power == FItemDesign::SpellChargesPower) && (Name.size() < MaxNameLength))
        {
            Name += " x" + std::to_string(Design.SpellCharges);
        }
    }

    // Original bug: cuts at the size of the buffer, then takes away the "+3 ", also when the name would have been short enough without it.
    if(bHasPlus && (Name.size() > MaxNameLength))
    {
        Name = Name.substr(0, NameBufferSize).substr(3);
    }
    return Name;
}


void AddPower(FItem & Item, int Power, const FItemTables & Tables)
{
    const auto Group = std::find_if(PointPowers.begin(), PointPowers.end(), [Power](const FPointPowers & Powers) { return IsIn(Powers, Power); });
    if(Group == PointPowers.end())
    {
        Item.Powers |= At(Tables.Powers, Power).Powers;
        return;
    }
    Item.*(Group->Value) = (Power - Group->First + 1) * Group->PointsPerStep;
}

} // namespace


FItem CalculateItem(const FItemDesign & Design, const FItemTables & Tables, const FSpellTable & Spells)
{
    assert(Design.Powers.size() <= NUM_ITEM_POWERS);

    FItem Item;
    Item.Name = GetName(Design, Tables, Spells);
    Item.Icon = Design.Icon;
    Item.Type = Design.Type;
    Item.Cost = GetCost(Design, Tables, Spells);
    Item.Spell = Design.Spell;
    Item.SpellCharges = Design.SpellCharges;
    for(const int Power : Design.Powers)
    {
        AddPower(Item, Power, Tables);
    }

    if(Design.Type == it_Chainmail)
    {
        Item.Defense += 1;
    }
    else if(Design.Type == it_Platemail)
    {
        Item.Defense += 2;
    }
    return Item;
}
