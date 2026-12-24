// Units against the old functions it replaces, on real worlds. Some of the turns get what is rare in a game: enchantments, mutations, damage,
// full squares, heroes with items, Time Stop and overland enchantments.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameHeroes.h"
#include "OldGameItems.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "STU_GARB.h"
#include "random.h"
#include "stu_compat.h"

#include "CITYCALC.h"
#include "COMBINIT.h"
#include "Combat.h"
#include "ItemMake.h"
#include "MainScr.h"
#include "NEXTTURN.h"
#include "Spells129.h"
#include "Spells132.h"
#include "Terrain.h"
#include "UnitMove.h"
#include "WZD_o059.h"

#include "Support/EmptyModules.h"
#include "Support/OldGame.h"

namespace
{

template<typename T>
std::vector<char> CopyBytes(const T * Data, size_t Count)
{
    const char * Bytes = reinterpret_cast<const char *>(Data);
    return std::vector<char>(Bytes, Bytes + (Count * sizeof(T)));
}


template<typename T>
void RestoreBytes(const std::vector<char> & Bytes, T * Data)
{
    std::memcpy(static_cast<void *>(Data), Bytes.data(), Bytes.size());
}


// Everything the functions here change. Much faster than a snapshot of the whole world.
class FOldState
{
public:
    FOldState()
        : Units(CopyBytes(_UNITS, NUM_UNITS)), Players(CopyBytes(_players, NUM_PLAYERS)), Items(CopyBytes(_ITEMS, NUM_ITEMS))
        , HeroNames(CopyBytes(hero_names_table, NUM_HERO_TYPES)), Cities(CopyBytes(_CITIES, static_cast<size_t>(_cities)))
        , UnitCount(_units), TimeStop(g_timestop_player_num), Difficulty(_difficulty), Turn(_turn), Seed(Get_Random_Seed())
    {
        for(int Player = 0; Player < _num_players; Player++)
        {
            Heroes.push_back(CopyBytes(_HEROES2[Player], 1));
        }
    }

    void Restore() const
    {
        RestoreBytes(Units, _UNITS);
        RestoreBytes(Players, _players);
        RestoreBytes(Items, _ITEMS_writable);
        RestoreBytes(HeroNames, hero_names_table);
        RestoreBytes(Cities, _CITIES);
        for(size_t Player = 0; Player < Heroes.size(); Player++)
        {
            RestoreBytes(Heroes[Player], _HEROES2_writable[Player]);
        }
        _units_writable = UnitCount;
        g_timestop_player_num = TimeStop;
        _difficulty = Difficulty;
        _turn = Turn;
        Set_Random_Seed(Seed);
        OldGameBridge::TakeOverGame();
    }

private:
    std::vector<char> Units;
    std::vector<char> Players;
    std::vector<char> Items;
    std::vector<char> HeroNames;
    std::vector<char> Cities;
    std::vector<std::vector<char>> Heroes;
    int16_t UnitCount;
    int16_t TimeStop;
    int16_t Difficulty;
    int16_t Turn;
    uint32_t Seed;
};


// The heroes of the old game, but changes stay here, so they can be compared.
class FCopiedHeroes final : public FEmptyHeroes
{
public:
    FCopiedHeroes()
    {
        for(int Player = 0; Player < _num_players; Player++)
        {
            for(int Type = 0; Type < NUM_HERO_TYPES; Type++)
            {
                const FWizardId Wizard = OldGameBridge::ToWizardId(Player);
                Heroes[{Wizard, Type}] = OldGameBridge::ReadHero(Wizard, static_cast<EUnitType>(Type));
            }
        }
    }

    const FHero & Get(FWizardId Wizard, EUnitType Type) const override { return Heroes.at({Wizard, ToIndex(Type)}); }
    void Set(FWizardId Wizard, EUnitType Type, const FHero & Hero) override { Heroes.at({Wizard, ToIndex(Type)}) = Hero; }

private:
    std::map<std::pair<FWizardId, int>, FHero> Heroes;
};


// The new module, filled from the old world
FArmyTotals CountAsOldCode(int16_t Player)
{
    FArmyTotals Totals;
    for(int16_t Index = 0; Index < _units; Index++)
    {
        if(_UNITS[Index].owner_idx == Player)
        {
            Totals.GoldUpkeep += Unit_Gold_Upkeep(Index);
            Totals.ManaUpkeep += Unit_Mana_Upkeep(Index);
        }
    }
    int16_t NormalUnits[NUM_PLAYERS] = {};
    Players_Normal_Units(NormalUnits);
    Totals.NormalUnits = NormalUnits[Player];

    for(const s_OWNED_HERO & Hero : _players[Player].Heroes)
    {
        if(Hero.unit_idx > -1)
        {
            const s_UNIT & Unit = _UNITS[Hero.unit_idx];
            const uint32_t Abilities = _HEROES2[Player]->heroes[Unit.type].abilities;
            Totals.NobleHeroes += ((Abilities & HSA_NOBLE) != 0) ? 1 : 0;
            Totals.SageResearch += ((Abilities & HSA_SAGE) != 0) ? (Unit.Level * 3) : 0;
            Totals.SageResearch += ((Abilities & HSA_SAGE2) != 0) ? (Unit.Level * 9) : 0;
        }
    }
    const int JustCause = (_players[Player].Globals[ToIndex(EOverlandEnchantment::JustCause)] > 0) ? 10 : 0;
    Totals.HeroFame = Player_Fame(Player) - static_cast<int16_t>(_players[Player].fame) - JustCause;
    return Totals;
}


struct FNewUnits
{
    FNewUnits()
    {
        for(int Player = 1; Player <= NEUTRAL_PLAYER_IDX; Player++)
        {
            Units->SetUpkeepPercent(OldGameBridge::ToWizardId(Player), (_difficulty == god_Impossible) ? 50 : ((_difficulty == god_Hard) ? 75 : 100));
        }
    }

    std::vector<FUnit> GetAll() const
    {
        std::vector<FUnit> Result;
        for(const FUnitId Id : Units->GetAll())
        {
            Result.push_back(*Units->Find(Id));
        }
        return Result;
    }

    static const FUnitTypeTable & GetUnitTypes()
    {
        static const FUnitTypeTable UnitTypes = OldGameBridge::MakeUnitTypeTable();
        return UnitTypes;
    }

    const FOverlandEnchantmentSet Enchantments = OldGameBridge::ReadOverlandEnchantments();
    const std::unique_ptr<IWizards> Wizards = OldGameBridge::CreateWizards();
    const std::unique_ptr<IItems> Items = OldGameBridge::CreateItems();
    const std::unique_ptr<IRandom> Generator = OldGameBridge::CreateRandom();
    FCopiedHeroes Heroes;
    FIdGenerator Ids;
    FGameEvents Events;
    const std::unique_ptr<IUnits> Units = CreateUnits(GetUnitTypes(), *Wizards, Heroes, *Items, *Generator, Ids, Events, OldGameBridge::ReadUnits());
};


FUnitId ToUnitId(int Slot)
{
    return FUnitId(static_cast<uint32_t>(Slot + 1));
}


std::vector<FUnitId> ToUnitIds(const int16_t * Slots, int Count)
{
    std::vector<FUnitId> Result;
    std::transform(Slots, Slots + Count, std::back_inserter(Result), ToUnitId);
    return Result;
}


// The IDs of the old game are the slots, which shift when a unit goes.
std::vector<FUnit> WithoutIds(std::vector<FUnit> Units)
{
    for(FUnit & Unit : Units)
    {
        Unit.Id = FUnitId();
    }
    return Units;
}


void ExpectSameUnits(const std::vector<FUnit> & New, const std::vector<FUnit> & Old)
{
    ASSERT_EQ(New.size(), Old.size());
    for(size_t Index = 0; Index < New.size(); Index++)
    {
        const FUnit & Left = New[Index];
        const FUnit & Right = Old[Index];
        ASSERT_EQ(Left, Right) << "unit " << Index << " of " << New.size() << " type " << ToIndex(Left.Type) << " level " << Left.Level << "/" << Right.Level
            << " experience " << Left.Experience << "/" << Right.Experience << " damage " << Left.Damage << "/" << Right.Damage << " moves "
            << Left.Moves << "/" << Right.Moves << " mutations " << static_cast<int>(Left.Mutations) << "/" << static_cast<int>(Right.Mutations);
    }
}


class FUnitsAgainstOldGame : public testing::TestWithParam<int>
{
protected:
    // 0 to Count - 1. Not the generator of the game, which must stay as it is.
    int Pick(int Count) { return static_cast<int>(Dice() % static_cast<uint32_t>(Count)); }
    bool Maybe(int Percent) { return Pick(100) < Percent; }

    void HireHeroes()
    {
        for(int16_t Player = 0; Player < _num_players; Player++)
        {
            while(Maybe(80) && (Hero_Slot_Open(Player) != ST_UNDEFINED))
            {
                const int16_t Slot = Hero_Slot_Open(Player);
                int16_t Type = 0;
                do
                {
                    Type = static_cast<int16_t>(Pick(NUM_HERO_TYPES));
                }
                while(_HEROES2[Player]->heroes[Type].Level < 0);
                Hire_Hero(Player, Type, Slot, ST_FALSE);
                OldGameBridge::SetHeroGone(Player, Type);
                _HEROES2_writable[Player]->heroes[Type].abilities = static_cast<uint32_t>(Dice()) & static_cast<uint32_t>(Dice());
                for(TOldUnitField<int16_t> & Item : _players[Player].Heroes[Slot].Items)
                {
                    Item = Maybe(60) ? OldGameBridge::MakeItem(0, Player, 0) : static_cast<int16_t>(ST_UNDEFINED);
                    if(Item != ST_UNDEFINED)
                    {
                        _ITEMS_writable[Item].powers = static_cast<uint32_t>(Dice()) & static_cast<uint32_t>(Dice()) & static_cast<uint32_t>(Dice());
                        _ITEMS_writable[Item].moves2 = static_cast<int8_t>(Pick(3) * 2);
                    }
                }
            }
        }
    }

    void ChangeWizards()
    {
        for(int Player = 0; Player < _num_players; Player++)
        {
            s_WIZARD & Wizard = _players[Player];
            Wizard.warlord = Maybe(30) ? 1 : 0;
            Wizard.alchemy = Maybe(30) ? 1 : 0;
            Wizard.conjurer = Maybe(30) ? 1 : 0;
            Wizard.charismatic = Maybe(30) ? 1 : 0;
            Wizard.fame = static_cast<uint16_t>(Pick(80));
            for(const EOverlandEnchantment Enchantment : {EOverlandEnchantment::Crusade, EOverlandEnchantment::HerbMastery, EOverlandEnchantment::CharmOfLife,
                EOverlandEnchantment::WindMastery, EOverlandEnchantment::JustCause, EOverlandEnchantment::ChaosSurge})
            {
                Wizard.Globals[ToIndex(Enchantment)] = static_cast<int8_t>(Maybe(30) ? (Player + 1) : 0);
            }
        }
        g_timestop_player_num = static_cast<int16_t>(Maybe(30) ? (1 + Pick(_num_players)) : 0);
        _difficulty = static_cast<int16_t>(god_Normal + Pick(3));
    }

    void ChangeUnits()
    {
        constexpr std::array Levels = {0, 19, 20, 59, 60, 119, 120, 199, 299, 449, 599, 999, 1000};
        for(int Slot = 0; Slot < _units; Slot++)
        {
            s_UNIT & Unit = _UNITS[Slot];
            Unit.enchantments = Maybe(50) ? (static_cast<uint32_t>(Dice()) & static_cast<uint32_t>(Dice())) : 0;
            const int Mutations = Maybe(50) ? (Pick(64) << 2) : 0;
            Unit.mutations = static_cast<int8_t>(Pick(4) | (Mutations & Pick(256)));
            Unit.XP = static_cast<int16_t>(Levels[static_cast<size_t>(Pick(static_cast<int>(Levels.size())))]);
            Unit.Level = static_cast<int8_t>(Pick(9));
            Unit.Damage = static_cast<int8_t>(Maybe(60) ? Pick(Maybe(10) ? 128 : 25) : 0);
            Unit.moves2 = static_cast<int8_t>(Pick(9));
            Unit.Status = static_cast<int8_t>(Pick(12));
            if((Unit.Hero_Slot == ST_UNDEFINED) && Maybe(40))
            {
                Unit.type = static_cast<uint8_t>(ToIndex(EUnitType::Trireme) + Pick(NUM_UNIT_TYPES - ToIndex(EUnitType::Trireme)));
            }
        }
    }

    static int CountUnitsAt(int X, int Y)
    {
        return static_cast<int>(std::count_if(_UNITS, _UNITS + _units, [X, Y](const s_UNIT & Unit) { return (Unit.wx == X) && (Unit.wy == Y); }));
    }

    // Puts units on the squares of others, sometimes in towers and on the other plane. The old code has no room for more than 9 on a square.
    void MoveTogether()
    {
        for(int Slot = 0; Slot < _units; Slot++)
        {
            s_UNIT & Unit = _UNITS[Slot];
            while(CountUnitsAt(Unit.wx, Unit.wy) > MAX_STACK)       // new heroes
            {
                Unit.wx = static_cast<int8_t>(Pick(WORLD_WIDTH));
                Unit.wy = static_cast<int8_t>(Pick(WORLD_HEIGHT));
            }
        }
        for(int Slot = 0; Slot < _units; Slot++)
        {
            s_UNIT & Unit = _UNITS[Slot];
            const s_UNIT & Other = _UNITS[Pick(std::min<int>(_units, 25))];
            if((CountUnitsAt(Other.wx, Other.wy) < MAX_STACK) && ((Unit.owner_idx == Other.owner_idx) || Maybe(5)))
            {
                Unit.wx = Other.wx;
                Unit.wy = Other.wy;
                Unit.wp = Maybe(90) ? Other.wp : static_cast<int8_t>(1 - Other.wp);
            }
            Unit.in_tower = Maybe(10) ? ST_TRUE : ST_FALSE;
        }
    }

    void AddWhatIsRare()
    {
        HireHeroes();
        ChangeWizards();
        ChangeUnits();
        MoveTogether();
        ChangeUnits();
    }

    std::vector<int16_t> PickStack()
    {
        std::vector<int16_t> Stack;
        const int Size = 1 + Pick(Maybe(50) ? 3 : MAX_STACK);
        for(int Index = 0; Index < Size; Index++)
        {
            Stack.push_back(static_cast<int16_t>(Pick(_units)));
        }
        return Stack;
    }

    // Runs the old and the new code on the same world, with the same random numbers. The old world is as before afterwards.
    template<typename TOldCode, typename TNewCode>
    void Compare(TOldCode OldCode, TNewCode NewCode)
    {
        const FOldState Before;
        OldCode();
        Delete_Dead_Units();
        std::vector<FUnit> OldUnits = WithoutIds(OldGameBridge::ReadUnits());
        const std::vector<FItem> OldItems = OldGameBridge::ReadItems();
        const uint32_t OldSeed = Get_Random_Seed();
        Before.Restore();

        FNewUnits New;
        const size_t CountBefore = New.GetAll().size();
        NewCode(New);
        // Create_Unit() leaves what an earlier unit in the slot had there.
        for(size_t Index = CountBefore; Index < OldUnits.size(); Index++)
        {
            OldUnits[Index].RoadStart = FMapSquare();
        }
        ExpectSameUnits(WithoutIds(New.GetAll()), OldUnits);
        EXPECT_EQ(OldGameBridge::ReadItems(), OldItems);
        EXPECT_EQ(Get_Random_Seed(), OldSeed);
        Before.Restore();
    }

    void CompareValues();
    void CompareEnchantmentUpkeep();
    void CompareSquares();
    void CompareStacks();
    void CompareLevels();
    void CompareWeakest();
    void CompareLosses();
    void CompareNewUnits();
    void CompareChaosChannels();
    void CompareHiring();
    void CompareMercenaries();
    void CompareTurn();
    void CompareAll();

    std::mt19937 Dice{static_cast<uint32_t>(GetParam())};

    int WeakestCount = 0;
    int LostHeroCount = 0;
    int HiredCount = 0;
    int OfferCount = 0;
    int ReachedCount = 0;
};


void FUnitsAgainstOldGame::CompareValues()
{
    const FNewUnits New;
    for(int16_t Slot = 0; Slot < _units; Slot++)
    {
        const FUnitId Id = ToUnitId(Slot);
        ASSERT_EQ(New.Units->GetGoldUpkeep(Id), Unit_Gold_Upkeep(Slot));
        ASSERT_EQ(New.Units->GetManaUpkeep(Id), Unit_Mana_Upkeep(Slot));
        ASSERT_EQ(New.Units->GetMoves(Id, New.Enchantments), Unit_Moves2(Slot));
        ASSERT_EQ(New.Units->GetMaxHits(Id, New.Enchantments), Unit_Hit_Points(Slot));
    }

    std::array<int16_t, NUM_PLAYERS> NormalUnits = {};
    Players_Normal_Units(NormalUnits.data());
    for(int16_t Player = 0; Player < _num_players; Player++)
    {
        const FWizardId Wizard = OldGameBridge::ToWizardId(Player);
        const FArmyTotals Totals = New.Units->GetTotals(Wizard);
        const FArmyTotals Old = CountAsOldCode(Player);
        EXPECT_EQ(Totals.GoldUpkeep, Old.GoldUpkeep);
        EXPECT_EQ(Totals.ManaUpkeep, Old.ManaUpkeep);
        EXPECT_EQ(Totals.NobleHeroes, Old.NobleHeroes);
        EXPECT_EQ(Totals.SageResearch, Old.SageResearch);
        EXPECT_EQ(Totals.HeroFame, Old.HeroFame);
        EXPECT_EQ(Totals.NormalUnits, Player_Armies_Food_Upkeep(Player));
        EXPECT_EQ(Totals.NormalUnits, NormalUnits[static_cast<size_t>(Player)]);
        EXPECT_EQ(New.Units->GetFame(Wizard, New.Enchantments), Player_Fame(Player));
        EXPECT_EQ(std::max(Totals.GoldUpkeep - New.Units->GetFame(Wizard, New.Enchantments), 0), Player_Armies_Gold_Upkeep(Player));
        EXPECT_EQ(New.Units->HasFreeHeroSlot(Wizard), Hero_Slot_Open(Player) != ST_UNDEFINED);
    }
}


// Only the first enchantments without a gap cost mana, so this needs every length.
void FUnitsAgainstOldGame::CompareEnchantmentUpkeep()
{
    const FOldState Before;
    for(int Count = 0; Count <= NUM_UNIT_ENCHANTMENTS; Count++)
    {
        _UNITS[0].enchantments = static_cast<uint32_t>((uint64_t{1} << Count) - 1);
        ASSERT_EQ(FNewUnits().Units->GetManaUpkeep(ToUnitId(0)), Unit_Mana_Upkeep(0)) << Count;
    }
    Before.Restore();
}


void FUnitsAgainstOldGame::CompareSquares()
{
    const FNewUnits New;
    std::vector<int16_t> Troops(NUM_UNITS);
    int16_t Count = 0;
    const auto Filter = [&New](std::vector<FUnitId> Ids, const std::function<bool(const FUnit &)> & Condition)
    {
        std::erase_if(Ids, [&](FUnitId Id) { return !Condition(*New.Units->Find(Id)); });
        return Ids;
    };
    for(int Slot = 0; Slot < _units; Slot += 3)
    {
        const s_UNIT & Unit = _UNITS[Slot];
        for(int16_t Plane = 0; Plane < NUM_PLANES; Plane++)
        {
            const FMapPosition Position = {{Unit.wx, Unit.wy}, static_cast<EPlane>(Plane)};
            const FWizardId Owner = OldGameBridge::ToWizardId(Unit.owner_idx);
            const std::vector<FUnitId> All = New.Units->GetAt(Position);

            Player_Army_At_Square(Unit.wx, Unit.wy, Plane, Unit.owner_idx, &Count, Troops.data());
            ASSERT_EQ(New.Units->CountAt(Position, Owner), Count);
            ASSERT_EQ(Filter(All, [&](const FUnit & Found) { return Found.Owner == Owner; }), ToUnitIds(Troops.data(), Count));
            Enemy_Army_At_Square(Unit.wx, Unit.wy, Plane, Unit.owner_idx, &Count, Troops.data());
            ASSERT_EQ(Filter(All, [&](const FUnit & Found) { return Found.Owner != Owner; }), ToUnitIds(Troops.data(), Count));
            Army_At_Square_2(Unit.wx, Unit.wy, Plane, &Count, Troops.data());
            ASSERT_EQ(std::vector(All.begin(), All.begin() + std::min<std::ptrdiff_t>(std::ssize(All), MAX_STACK)), ToUnitIds(Troops.data(), Count));

            const std::vector<FUnitId> OnPlane = Filter(All, [&](const FUnit & Found) { return Found.Position == Position; });
            Army_At_Square_1(Unit.wx, Unit.wy, Plane, &Count, Troops.data());
            ASSERT_EQ(OnPlane, ToUnitIds(Troops.data(), Count));
            Army_At_Square_3(Unit.wx, Unit.wy, Plane, &Count, Troops.data());
            ASSERT_EQ(OnPlane, ToUnitIds(Troops.data(), Count));
        }
    }
}


void FUnitsAgainstOldGame::CompareStacks()
{
    const FNewUnits New;
    for(int Attempt = 0; Attempt < 300; Attempt++)
    {
        std::vector<int16_t> Stack = PickStack();
        const int16_t Size = static_cast<int16_t>(Stack.size());
        const std::vector<FUnitId> Ids = ToUnitIds(Stack.data(), Size);

        std::array<int16_t, 6> Flags = {};
        Army_Movement_Modes(Flags.data(), Stack.data(), Size);
        const FStackMoves Moves = New.Units->GetStackMoves(Ids);
        ASSERT_EQ(Moves.Abilities.bForester, Flags[MM_FORESTER] != 0);
        ASSERT_EQ(Moves.Abilities.bMountaineer, Flags[MM_MOUNTAINEER] != 0);
        ASSERT_EQ(Moves.Abilities.bSwimming, Flags[MM_SWIMMING] != 0);
        ASSERT_EQ(Moves.Abilities.bSailing, Flags[MM_SAILING] != 0);
        ASSERT_EQ(Moves.Abilities.bFlying, Flags[MM_FLYING] != 0);
        ASSERT_EQ(Moves.MovesLeft, Army_Moves2(Stack.data(), Size));

        std::array<int16_t, MAX_STACK> Riders = {};
        const int16_t RiderCount = Army_Boatriders(Size, Stack.data(), Riders.data());
        ASSERT_EQ(New.Units->GetBoatRiders(Ids), ToUnitIds(Riders.data(), RiderCount));
    }
}


void FUnitsAgainstOldGame::CompareLevels()
{
    Compare(
        []
        {
            for(int16_t Slot = 0; Slot < _units; Slot++)
            {
                _UNITS[Slot].Level = static_cast<int8_t>(Calc_Unit_Level(Slot));
            }
        },
        [](FNewUnits & New)
        {
            for(const FUnitId Id : New.Units->GetAll())
            {
                New.Units->UpdateLevel(Id, New.Enchantments);
            }
        });
}


// Neutral units, because the old code kills these at once and does not look for another square.
void FUnitsAgainstOldGame::CompareWeakest()
{
    const FOldState Before;
    const int Size = MAX_STACK + Pick(2);       // the old code has no room for more
    const int First = Pick(std::max(_units - Size, 1));
    const int Last = std::min<int>(First + Size, _units);
    for(int Slot = First; Slot < Last; Slot++)
    {
        s_UNIT & Unit = _UNITS[Slot];
        if(Unit.Hero_Slot == ST_UNDEFINED)
        {
            Unit.owner_idx = NEUTRAL_PLAYER_IDX;
            Unit.wx = 7;
            Unit.wy = 0;        // nobody goes to the top row
            Unit.wp = 0;
            Unit.enchantments = 0;
            Unit.mutations = 0;
            Unit.Level = 1;
        }
    }
    const std::optional<FUnitId> Weakest = FNewUnits().Units->FindWeakestOfTooMany({{7, 0}, EPlane::Arcanus});
    for(int16_t Slot = 0; Slot < _units; Slot++)
    {
        if((_UNITS[Slot].wx == 7) && (_UNITS[Slot].wy == 0) && (_UNITS[Slot].wp == 0))
        {
            Evict_Weakest_Unit(Slot);
            break;
        }
    }
    std::optional<FUnitId> Killed;
    for(int Slot = 0; Slot < _units; Slot++)
    {
        if(_UNITS[Slot].owner_idx == ST_UNDEFINED)
        {
            Killed = ToUnitId(Slot);
        }
    }
    EXPECT_EQ(Weakest, Killed);
    WeakestCount += Weakest ? 1 : 0;
    Before.Restore();
}


void FUnitsAgainstOldGame::CompareLosses()
{
    for(const EUnitLoss Loss : {EUnitLoss::Killed, EUnitLoss::Dismissed, EUnitLoss::Destroyed})
    {
        std::vector<int16_t> Lost;
        for(int16_t Slot = 0; Slot < _units; Slot++)
        {
            if(Maybe((_UNITS[Slot].Hero_Slot != ST_UNDEFINED) ? 50 : 5))
            {
                Lost.push_back(Slot);
            }
        }
        const std::vector<FUnit> Units = OldGameBridge::ReadUnits();
        std::vector<FHero> OldHeroes;
        std::vector<std::pair<std::string, int>> OldNames;
        const auto GetHeroes = [&](const IHeroes & Heroes)
        {
            std::vector<FHero> Result;
            for(const int16_t Slot : Lost)
            {
                const FUnit & Unit = Units[static_cast<size_t>(Slot)];
                if(Unit.Hero)
                {
                    Result.push_back(Heroes.Get(Unit.Owner, Unit.Type));
                }
            }
            return Result;
        };
        const auto IsRemembered = [&](const FUnit & Unit)
        {
            return Unit.Hero && (Unit.Owner == OldGameBridge::ToWizardId(HUMAN_PLAYER_IDX))
                && ((Loss != EUnitLoss::Destroyed) || (Unit.Type == EUnitType::HeroChosen));
        };
        Compare(
            [&]
            {
                for(const int16_t Slot : Lost)
                {
                    Kill_Unit(Slot, static_cast<int16_t>(Loss));
                }
                OldHeroes = GetHeroes(*OldGameBridge::CreateHeroes());
                for(const int16_t Slot : Lost)
                {
                    if(IsRemembered(Units[static_cast<size_t>(Slot)]))
                    {
                        const s_INACTV_HERO & Hero = hero_names_table[_UNITS[Slot].type];
                        OldNames.emplace_back(Hero.name, Hero.experience_points);
                    }
                }
            },
            [&](FNewUnits & New)
            {
                for(const int16_t Slot : Lost)
                {
                    New.Units->Remove(ToUnitId(Slot), Loss);
                }
                std::vector<std::pair<std::string, int>> NewNames;
                for(const int16_t Slot : Lost)
                {
                    const FUnit & Unit = Units[static_cast<size_t>(Slot)];
                    if(IsRemembered(Unit))
                    {
                        const FHero & Hero = New.Heroes.Get(Unit.Owner, Unit.Type);
                        NewNames.emplace_back(Hero.Name, Hero.Experience);
                    }
                }
                EXPECT_EQ(NewNames, OldNames);

                // The old code keeps name and experience elsewhere.
                std::vector<FHero> NewHeroes = GetHeroes(New.Heroes);
                for(std::vector<FHero> * Heroes : {&NewHeroes, &OldHeroes})
                {
                    for(FHero & Hero : *Heroes)
                    {
                        Hero.Name.clear();
                        Hero.Experience = 0;
                    }
                }
                LostHeroCount += static_cast<int>(NewHeroes.size());
                EXPECT_EQ(NewHeroes, OldHeroes);
            });
    }
}


void FUnitsAgainstOldGame::CompareNewUnits()
{
    struct FOrder
    {
        FNewUnit New;
        int16_t Type = 0;
        int16_t Owner = 0;
        int16_t OldParameter = 0;
    };
    constexpr int NoLimit = 100000;
    std::vector<FOrder> Orders;
    for(int Index = 0; Index < 40; Index++)
    {
        FOrder Order;
        const int16_t City = static_cast<int16_t>(Pick(_cities));
        const s_CITY & Town = _CITIES[City];
        do
        {
            Order.Type = static_cast<int16_t>(Pick(NUM_UNIT_TYPES));
        }
        while((FNewUnits::GetUnitTypes()[static_cast<size_t>(Order.Type)].Abilities & UA_CREATEOUTPOST) != 0);
        Order.Owner = Town.owner_idx;
        Order.New.Type = static_cast<EUnitType>(Order.Type);
        Order.New.Owner = OldGameBridge::ToWizardId(Order.Owner);
        Order.New.Position = {{Town.wx, Town.wy}, static_cast<EPlane>(Town.wp)};
        Order.New.Limit = (Order.Owner == HUMAN_PLAYER_IDX) ? 980 : 950;

        const auto HasBuilding = [&Town](EBuilding Building)
        {
            const int Status = Town.bldg_status[ToIndex(Building)];
            return (Status == bs_Built) || (Status == bs_Replaced);
        };
        switch(Pick(4))
        {
            case 0:
                Order.OldParameter = -1;
                break;
            case 1:
                Order.OldParameter = 2000;
                Order.New.Limit = NoLimit;
                break;
            case 2:
                Order.OldParameter = static_cast<int16_t>(-2 - Pick(3));
                Order.New.Experience = TBL_Experience[-Order.OldParameter - 1];
                break;
            default:
                Order.OldParameter = City;
                Order.New.bIsFromTown = true;
                Order.New.Weapons = City_Best_Weapon(City);
                Order.New.Experience = HasBuilding(EBuilding::FightersGuild) ? 20 : 0;
                Order.New.Experience = HasBuilding(EBuilding::WarCollege) ? 60 : Order.New.Experience;
                Order.New.Experience = (Town.enchantments[ToIndex(ECityEnchantment::AltarOfBattle)] > 0) ? 120 : Order.New.Experience;
                break;
        }
        Orders.push_back(Order);
    }
    Compare(
        [&]
        {
            for(const FOrder & Order : Orders)
            {
                const FMapSquare Square = Order.New.Position.Square;
                Create_Unit(Order.Type, Order.Owner, Square.X, Square.Y, static_cast<int16_t>(Order.New.Position.Plane), Order.OldParameter);
            }
        },
        [&](FNewUnits & New)
        {
            for(const FOrder & Order : Orders)
            {
                EXPECT_TRUE(New.Units->Create(Order.New, New.Enchantments).has_value());
            }
        });
}


void FUnitsAgainstOldGame::CompareChaosChannels()
{
    Compare(
        []
        {
            for(int16_t Slot = 0; Slot < _units; Slot++)
            {
                Apply_Chaos_Channels(Slot);
            }
        },
        [](FNewUnits & New)
        {
            for(const FUnitId Id : New.Units->GetAll())
            {
                New.Units->ApplyChaosChannels(Id);
            }
        });
}


void FUnitsAgainstOldGame::CompareHiring()
{
    static const FHeroTypeTable HeroTypes = OldGameBridge::MakeHeroTypeTable();
    for(int16_t Player = 0; Player < _num_players; Player++)
    {
        const int16_t Slot = Hero_Slot_Open(Player);
        const int16_t Type = static_cast<int16_t>(Pick(NUM_HERO_TYPES));
        s_HERO & OldHero = _HEROES2_writable[Player]->heroes[Type];
        const int16_t LevelBefore = OldHero.Level;
        if((Slot == ST_UNDEFINED) || (LevelBefore < 0))
        {
            continue;
        }
        const FWizardId Wizard = OldGameBridge::ToWizardId(Player);
        const FMapPosition Fortress = {{_FORTRESSES[Player].wx, _FORTRESSES[Player].wy}, static_cast<EPlane>(_FORTRESSES[Player].wp)};
        const EUnitType Hero = static_cast<EUnitType>(Type);

        OldHero.Level = static_cast<int16_t>(Pick(9));
        OldGameBridge::TakeOverGame();
        const auto SetName = [&](FNewUnits & New)
        {
            FHero Known = New.Heroes.Get(Wizard, Hero);
            Known.Name = HeroTypes[static_cast<size_t>(Type)].Names[static_cast<size_t>(Player)];
            Known.Experience = 20 * Pick(40);
            New.Heroes.Set(Wizard, Hero, Known);
            return Known;
        };
        Compare(
            [&] { Hire_Hero(Player, Type, Slot, ST_FALSE); },
            [&](FNewUnits & New)
            {
                SetName(New);
                EXPECT_TRUE(New.Units->Hire(Wizard, Hero, Fortress).has_value());
                EXPECT_EQ(New.Heroes.Get(Wizard, Hero).State, EHeroState::Gone);
                HiredCount++;
            });

        if(Player == HUMAN_PLAYER_IDX)      // For the others the old code does not know the experience.
        {
            const int16_t Experience = static_cast<int16_t>(20 * Pick(60));
            Compare(
                [&]
                {
                    stu_strcpy(hero_names_table[Type].name, "Torin");
                    hero_names_table[Type].experience_points = Experience;
                    Hire_Hero(Player, Type, Slot, ST_TRUE);
                },
                [&](FNewUnits & New)
                {
                    FHero Dead = SetName(New);
                    Dead.State = EHeroState::Dead;
                    Dead.Name = "Torin";
                    Dead.Experience = Experience;
                    New.Heroes.Set(Wizard, Hero, Dead);
                    EXPECT_TRUE(New.Units->Resurrect(Wizard, Hero, Fortress, New.Enchantments).has_value());
                });
        }
        OldHero.Level = LevelBefore;
        OldGameBridge::TakeOverGame();
    }
}


// The old code compares the cost with memory that was never set. Here a value is chosen that makes no difference.
void ChooseHarmlessGarbage()
{
    for(uint32_t Seed = 1;; Seed++)
    {
        Set_Stack_Garbage_Seed(Seed);
        if(Stack_Garbage() <= 0)
        {
            Set_Stack_Garbage_Seed(Seed);
            return;
        }
    }
}


void FUnitsAgainstOldGame::CompareMercenaries()
{
    const FOldState Before;
    _turn = static_cast<int16_t>(20 + Pick(200));
    for(int16_t Player = 0; Player < _num_players; Player++)
    {
        FMercenaryInput Input;
        Input.Wizard = OldGameBridge::ToWizardId(Player);
        Input.Turn = _turn;
        Input.Fame = Player_Fame(Player);
        for(int City = 0; City < _cities; City++)
        {
            const s_CITY & Town = _CITIES[City];
            Input.bHasPlace[static_cast<size_t>(Town.wp)] = Input.bHasPlace[static_cast<size_t>(Town.wp)] || (Town.owner_idx == Player);
        }
        for(int Tower = 0; Tower < NUM_TOWERS; Tower++)
        {
            if(_TOWERS[Tower].owner_idx == Player)
            {
                Input.bHasPlace.fill(true);
            }
        }

        constexpr int16_t NoOffer = -1;
        int16_t X = 0;
        int16_t Y = 0;
        int16_t Plane = 0;
        int16_t Count = 0;
        int16_t Type = NoOffer;
        int16_t Cost = 0;
        int16_t Level = 0;
        std::optional<FMercenaryOffer> Offer;
        Compare(
            [&]
            {
                ChooseHarmlessGarbage();
                _players[Player].gold_reserve = 30000;
                Generate_Mercenaries(Player, &X, &Y, &Plane, &Count, &Type, &Cost, &Level);
            },
            [&](FNewUnits & New) { Offer = New.Units->RollMercenaries(Input); });

        ASSERT_EQ(Offer.has_value(), Type != NoOffer);
        if(Offer)
        {
            OfferCount++;
            EXPECT_EQ(ToIndex(Offer->Type), Type);
            EXPECT_EQ(Offer->Level, Level);
            EXPECT_EQ((_players[Player].charismatic != 0) ? (Offer->Cost / 2) : Offer->Cost, Cost);
            // Computer players take none before turn 50.
            EXPECT_EQ(Offer->Count, ((Player != HUMAN_PLAYER_IDX) && (_turn < 50)) ? Offer->Count : Count);
        }
    }
    Before.Restore();
}


// The old code opens a window when a hero of the person reaches a level.
void AvoidLevelWindows()
{
    for(int16_t Slot = 0; Slot < _units; Slot++)
    {
        s_UNIT & Unit = _UNITS[Slot];
        if((Unit.owner_idx == HUMAN_PLAYER_IDX) && (Unit.Hero_Slot != ST_UNDEFINED))
        {
            Unit.Level = UNIT_LEVEL_MAX;
        }
    }
}


bool ResistsStasis(FUnitId Unit)
{
    s_BATTLE_UNIT BattleUnit = {};
    Load_Battle_Unit(static_cast<int16_t>(Unit.GetValue() - 1), &BattleUnit);
    return Combat_Resistance_Check(BattleUnit, -5, sbr_Sorcery) == 0;
}


void FUnitsAgainstOldGame::CompareTurn()
{
    Compare([] { Update_Units_MvsSts(); }, [](FNewUnits & New) { New.Units->RefreshMoves(New.Enchantments); });

    const FOldState Before;
    AvoidLevelWindows();
    Compare([] { Do_All_Units_XP_Check(); }, [this](FNewUnits & New)
    {
        const std::vector<FUnit> UnitsBefore = New.GetAll();
        std::vector<FUnitId> Reached;
        const FDelegateHandle Handle = New.Events.Add([&](const FGameEvent & Event)
        {
            const FHeroReachedLevel & Level = std::get<FHeroReachedLevel>(Event);
            EXPECT_EQ(New.Units->Find(Level.Hero)->Level, Level.Level);
            EXPECT_EQ(New.Units->Find(Level.Hero)->Owner, Level.Wizard);
            Reached.push_back(Level.Hero);
        });
        New.Units->Train(New.Enchantments, OldGameBridge::ReadTimeStop(), ResistsStasis);

        std::vector<FUnitId> Expected;
        for(const FUnit & Unit : UnitsBefore)
        {
            if(Unit.Hero && (New.Units->Find(Unit.Id)->Level > Unit.Level))
            {
                Expected.push_back(Unit.Id);
            }
        }
        EXPECT_EQ(Reached, Expected);
        ReachedCount += static_cast<int>(Reached.size());
    });
    Before.Restore();

    Compare([] { Heal_All_Units(); }, [](FNewUnits & New)
    {
        New.Units->Heal(New.Enchantments, OldGameBridge::ReadTimeStop(), OldGameBridge::ReadGarrisonedTowns());
    });
}


void FUnitsAgainstOldGame::CompareAll()
{
    CompareValues();
    CompareSquares();
    CompareStacks();
    CompareLevels();
    CompareWeakest();
    CompareLosses();
    CompareNewUnits();
    CompareChaosChannels();
    CompareHiring();
    CompareMercenaries();
    CompareTurn();
}

} // namespace


TEST_P(FUnitsAgainstOldGame, EveryTurn)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(static_cast<uint32_t>(GetParam()));
    CompareEnchantmentUpkeep();
    for(int Turn = 1; Turn <= 60; Turn++)
    {
        SCOPED_TRACE("turn " + std::to_string(Turn));
        // Restoring numbers the items anew, so they get these numbers before anything is read.
        OldGameBridge::TakeOverGame();
        CompareAll();
        const FOldState Before;
        AddWhatIsRare();
        OldGameBridge::TakeOverGame();
        CompareAll();
        Before.Restore();
        if(HasFailure())
        {
            return;
        }
        FOldGame::PlayTurn();
    }

    // The rare cases must really have been there.
    EXPECT_GT(WeakestCount, 10);
    EXPECT_GT(LostHeroCount, 100);
    EXPECT_GT(HiredCount, 50);
    EXPECT_GT(OfferCount, 50);
    EXPECT_GT(ReachedCount, 50);
}

INSTANTIATE_TEST_SUITE_P(Seeds, FUnitsAgainstOldGame, testing::Values(12345, 777, 42));
