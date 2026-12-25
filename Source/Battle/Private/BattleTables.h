#ifndef BATTLE_BATTLE_TABLES_H
#define BATTLE_BATTLE_TABLES_H

#include "BattleState.h"
#include "StaticData.h"

struct FBattleTables
{
    const FUnitTypeTable & UnitTypes;
    const FSpellTable & Spells;

    const FUnitTypeInfo & GetInfo(const FBattleUnit & Unit) const { return UnitTypes[static_cast<size_t>(ToIndex(Unit.Source.Type))]; }
};

#endif // BATTLE_BATTLE_TABLES_H
