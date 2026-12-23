#ifndef GAMEAPI_GAME_ACTIONS_H
#define GAMEAPI_GAME_ACTIONS_H

#include <variant>
#include <vector>

#include "GameIds.h"
#include "MapPosition.h"

// Why an action was refused, or Done.
enum class EActionResult
{
    Done,
    NotYourTurn,
    NotPossible,        // the action makes no sense: unknown ID, value outside of its range
    NotEnoughGold,
    NotEnoughMana
};

struct FMoveUnits
{
    std::vector<FUnitId> Units;
    FMapPosition Target;
};

// How the magic power is split, in percent. Research also gets what the others leave.
struct FPowerShares
{
    int Mana = 33;
    int Research = 34;
    int Skill = 33;

    bool operator==(const FPowerShares &) const = default;

    void Serialize(FArchive & Archive) { Archive << Mana << Research << Skill; }
};

struct FSetPowerShares
{
    FPowerShares Shares;
};

struct FSetTaxRate
{
    int Rate = 0;       // 0 to 6, in half gold per citizen
};

// Alchemy
struct FExchangeGoldForMana
{
    int Gold = 0;
};

struct FExchangeManaForGold
{
    int Mana = 0;
};

struct FEndTurn
{
};

// Everything a player can do. New kinds are added at the end.
using FGameAction = std::variant<FMoveUnits, FSetPowerShares, FSetTaxRate, FExchangeGoldForMana, FExchangeManaForGold, FEndTurn>;

#endif // GAMEAPI_GAME_ACTIONS_H
