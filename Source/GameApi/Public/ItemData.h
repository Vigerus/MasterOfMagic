#ifndef GAMEAPI_ITEM_DATA_H
#define GAMEAPI_ITEM_DATA_H

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "GameIds.h"
#include "HeroDefs.h"
#include "SpellDefs.h"
#include "Spells.h"

struct FItem
{
    FItemId Id;                     // none for an item that was only calculated
    std::string Name;
    int Icon = 0;
    int Type = it_Sword;            // it_
    int Cost = 0;                   // mana, without the discounts of the wizard

    int Attack = 0;
    int ToHit = 0;
    int Defense = 0;
    int Moves = 0;                  // in half points
    int Resistance = 0;
    int SpellSkill = 0;
    int SpellSave = 0;
    uint32_t Powers = 0;            // IP_

    ESpell Spell = ESpell::None;    // the hero can cast it as often as there are charges in a battle
    int SpellCharges = 0;

    bool operator==(const FItem &) const = default;

    void Serialize(FArchive & Archive)
    {
        Archive << Id << Name << Icon << Type << Cost;
        Archive << Attack << ToHit << Defense << Moves << Resistance << SpellSkill << SpellSave << Powers;
        Archive << Spell << SpellCharges;
    }
};

// The part of the static data for items
struct FItemPowerInfo
{
    std::string Name;
    uint32_t ItemTypes = 0;         // bit n: allowed for item type n
    int Cost = 0;
    int Kind = 0;                   // ipt_, an item has no two of the same kind except ipt_Special
    uint32_t Powers = 0;            // IP_, only for those after the first NUM_ITEM_POWER_BASIC
};

// An item made by the authors of the game. Each appears only once in a game.
struct FPrefabItem
{
    FItem Item;
    std::array<int, NUM_MAGIC_TYPES> Books = {};    // the wizard needs at least these. Index: sbr_
    bool bHasSpecialPowers = false;                 // the "flag" of the data file
};

struct FItemTables
{
    std::vector<FItemPowerInfo> Powers;
    std::vector<FPrefabItem> Prefabs;
};

#endif // GAMEAPI_ITEM_DATA_H
