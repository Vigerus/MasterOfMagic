// The new lairs against the old code, on real worlds: the same world and the same random numbers must give the same result.

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameData.h"
#include "PlayerDecisions.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"

#include "Combat.h"
#include "Lair.h"
#include "MAPGEN.h"
#include "NEXTTURN.h"
#include "WZD_o059.h"

#include "Support/OldGame.h"

namespace
{

constexpr int16_t Computer = 1;         // a person would need windows
constexpr size_t LairCount = NUM_LAIRS;
constexpr size_t FreeLairCount = 3;     // at the end, not used by a new game

// A computer player as the old code plays it: always enters, and never gets a prisoner.
class FComputerDecisions final : public IPlayerDecisions
{
public:
    bool EnterLair(const FLairQuestion &) override { return true; }
    bool AcceptPrisoner(const FPrisonerQuestion &) override { return false; }
};


// Tells which lair differs, and how
void ExpectSameLairs(const std::vector<FLair> & New, const std::vector<FLair> & Old, size_t Count = LairCount)
{
    const auto ToText = [](const FLair & Lair)
    {
        std::ostringstream Text;
        Text << "type " << ToIndex(Lair.Type) << " at " << Lair.Position.Square.X << "," << Lair.Position.Square.Y << "," << static_cast<int>(Lair.Position.Plane)
            << (Lair.bIsIntact ? " intact" : " cleared");
        for(const FLairGuards & Kind : Lair.Guards)
        {
            Text << ", guards " << ToIndex(Kind.Type) << ": " << Kind.Count << " of " << Kind.InitialCount;
        }
        Text << ", gold " << Lair.Gold << " mana " << Lair.Mana << " spell " << Lair.SpellRarity << " specials " << Lair.SpecialCount
            << " prisoner " << Lair.bHasPrisoner << " items";
        for(const int Value : Lair.ItemValues)
        {
            Text << " " << Value;
        }
        return Text.str();
    };

    ASSERT_GE(New.size(), Count);
    ASSERT_GE(Old.size(), Count);
    for(size_t Index = 0; Index < Count; Index++)
    {
        EXPECT_EQ(ToText(New[Index]), ToText(Old[Index])) << "lair " << Index;
        EXPECT_TRUE(New[Index] == Old[Index]) << "lair " << Index;
    }
}


// The new lairs next to the rest of the old game.
class FNewLairs
{
public:
    ILairs & Get() { return *Lairs; }

private:
    FUnitTypeTable UnitTypes = OldGameBridge::MakeUnitTypeTable();
    std::unique_ptr<IWizards> Wizards = OldGameBridge::CreateWizards();
    std::unique_ptr<IUnits> Units = OldGameBridge::CreateUnits();
    std::unique_ptr<IItems> Items = OldGameBridge::CreateItems();
    std::unique_ptr<ISpells> Spells = OldGameBridge::CreateSpells();
    std::unique_ptr<IBattles> Battles = OldGameBridge::CreateBattles();
    std::unique_ptr<IRandom> Rolls = OldGameBridge::CreateRandom();
    FIdGenerator Ids;
    FGameEvents Events;
    std::unique_ptr<ILairs> Lairs =
        CreateLairs(UnitTypes, *Wizards, *Units, *Items, *Spells, *Battles, *Rolls, Ids, Events, OldGameBridge::ReadLairs());
};


struct FOutcome
{
    bool bWon = false;
    std::vector<FLair> Lairs;
    std::string World;      // also the wizards, units, items and the state of the generator
};

FOutcome Describe(bool bWon)
{
    FOutcome Outcome;
    Outcome.bWon = bWon;
    Outcome.Lairs = OldGameBridge::ReadLairs();

    // Without the hash of the lairs, which has bytes that mean nothing
    std::istringstream Lines(FOldGame::DescribeWorld());
    for(std::string Line; std::getline(Lines, Line);)
    {
        if(Line.rfind("lairs ", 0) != 0)
        {
            Outcome.World += Line + "\n";
        }
    }
    return Outcome;
}


FOutcome EnterWithOldCode(int16_t Slot)
{
    // As Eval_Move_Path() does
    _combat_environ = cnv_Lair;
    _combat_environ_idx = Slot;
    return Describe(Lair_Combat(Slot, Computer) == ST_TRUE);
}


FOutcome EnterWithNewCode(int16_t Slot)
{
    FNewLairs New;
    FComputerDecisions Decisions;
    const FLairId Lair = New.Get().GetAll()[static_cast<size_t>(Slot)].Id;
    const ELairResult Result = New.Get().Enter(Lair, OldGameBridge::ToWizardId(Computer), Decisions);
    OldGameBridge::WriteLairs(New.Get().GetAll());
    return Describe(Result == ELairResult::Won);
}


// Runs both on the same world, which is as before afterwards.
FOutcome CompareEntering(int16_t Slot, const std::function<void()> & Prepare)
{
    FOldGame::TakeSnapshot();
    Prepare();
    const FOutcome Old = EnterWithOldCode(Slot);

    FOldGame::RestoreSnapshot();
    Prepare();
    const FOutcome New = EnterWithNewCode(Slot);
    FOldGame::RestoreSnapshot();

    EXPECT_EQ(New.bWon, Old.bWon) << "lair " << Slot;
    ExpectSameLairs(New.Lairs, Old.Lairs);
    EXPECT_EQ(New.World, Old.World) << "lair " << Slot;
    return Old;
}


void CreateArmy(const FLair & Lair, EUnitType Type, int Count)
{
    for(int Index = 0; Index < Count; Index++)
    {
        Create_Unit(static_cast<int16_t>(ToIndex(Type)), Computer, Lair.Position.Square.X, Lair.Position.Square.Y,
            static_cast<int16_t>(Lair.Position.Plane), 2000);
    }
}


// Treasure and wizard at random, so that also the rare cases come up.
void ChangeTreasure(FLair & Lair, std::mt19937 & Dice)
{
    const auto Pick = [&Dice](int Count) { return static_cast<int>(Dice() % static_cast<uint32_t>(Count)); };

    Lair.Type = static_cast<ELairType>(Pick(ToIndex(ELairType::Count)));
    Lair.bIsIntact = true;
    Lair.Guards = {};
    Lair.Gold = Pick(2) * 10 * Pick(100);
    Lair.Mana = Pick(2) * 10 * Pick(100);
    Lair.SpecialCount = Pick(3);
    Lair.SpellRarity = (Lair.SpecialCount > 0) ? 0 : Pick(5);
    Lair.bHasPrisoner = (Pick(2) == 0);
    Lair.ItemValues.assign(static_cast<size_t>(Pick(4)), 300 + (10 * Pick(100)));
}

void ChangeWizard(FWizard & Wizard, std::mt19937 & Dice)
{
    const auto Pick = [&Dice](int Count) { return static_cast<int>(Dice() % static_cast<uint32_t>(Count)); };

    const int MaxBooks = 1 + Pick(6);
    for(int & Count : Wizard.Books)
    {
        Count = Pick(MaxBooks);
    }
    // Not both, a game never has that.
    Wizard.Books[(Pick(2) == 0) ? sbr_Life : sbr_Death] = 0;

    const int RetortChance = 1 + Pick(4);
    for(size_t Index = 0; Index < Wizard.Retorts.size(); Index++)
    {
        Wizard.Retorts[Index] = (Pick(8) < RetortChance);
    }
}

} // namespace


// The parameter is the seed of the world.
class FOldLairsTest : public testing::TestWithParam<uint32_t>
{
protected:
    static void Start(int TurnCount)
    {
        FOldGame::StartNewWorld(GetParam());
        for(int Turn = 0; Turn < TurnCount; Turn++)
        {
            FOldGame::PlayTurn();
        }
        // Bytes that mean nothing, such as the values of items a lair does not have, would show up as differences.
        OldGameBridge::WriteLairs(OldGameBridge::ReadLairs());
    }
};

INSTANTIATE_TEST_SUITE_P(Worlds, FOldLairsTest, testing::Values(12345u, 42u, 777u));


TEST_P(FOldLairsTest, GeneratesTheSameLairs)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(0);

    int SpecialCount = 0;
    int PrisonerCount = 0;
    for(_difficulty = 0; _difficulty <= god_Impossible; _difficulty++)
    {
        for(_magic = 0; _magic <= 2; _magic++)
        {
            const uint32_t StartRandom = Get_Random_Seed();
            Generate_Lairs();
            Set_Upper_Lair_Guardian_Count();
            const std::vector<FLair> OldLairs = OldGameBridge::ReadLairs();
            const uint32_t OldRandom = Get_Random_Seed();

            Set_Random_Seed(StartRandom);
            FNewLairs New;
            New.Get().Generate(OldGameBridge::ReadLairSites(), OldGameBridge::ReadSettings());
            OldGameBridge::WriteLairs(New.Get().GetAll());
            const std::vector<FLair> NewLairs = OldGameBridge::ReadLairs();

            ASSERT_EQ(New.Get().GetAll().size(), LairCount);
            ExpectSameLairs(NewLairs, OldLairs, LairCount - FreeLairCount);
            for(size_t Index = 0; Index < (LairCount - FreeLairCount); Index++)
            {
                SpecialCount += (OldLairs[Index].SpecialCount > 0) ? 1 : 0;
                PrisonerCount += OldLairs[Index].bHasPrisoner ? 1 : 0;
            }
            for(size_t Index = LairCount - FreeLairCount; Index < LairCount; Index++)
            {
                EXPECT_FALSE(NewLairs[Index].bIsIntact);
                EXPECT_FALSE(OldLairs[Index].bIsIntact);
            }
            ASSERT_EQ(Get_Random_Seed(), OldRandom);
            ASSERT_FALSE(HasFailure()) << "difficulty " << _difficulty << ", magic " << _magic;
        }
    }
    EXPECT_GT(SpecialCount, 20);
    EXPECT_GT(PrisonerCount, 20);
}


TEST_P(FOldLairsTest, FightsTheSameBattles)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(10);

    struct FArmy
    {
        EUnitType Type;
        int Count;
    };
    constexpr std::array Armies = {FArmy{EUnitType::GreatDrake, 8}, FArmy{EUnitType::StoneGiant, 3}, FArmy{EUnitType::Sprites, 4}};

    int WonCount = 0;
    int LostCount = 0;
    int WeakenedCount = 0;      // lost, but not all guards survived
    const std::vector<FLair> Lairs = OldGameBridge::ReadLairs();
    for(size_t Index = 0; Index < Lairs.size(); Index++)
    {
        const FLair & Lair = Lairs[Index];
        if(!Lair.bIsIntact)
        {
            continue;
        }
        const int16_t Slot = static_cast<int16_t>(Index);
        for(const FArmy & Army : Armies)
        {
            const FOutcome Outcome = CompareEntering(Slot, [&Lair, &Army] { CreateArmy(Lair, Army.Type, Army.Count); });
            (Outcome.bWon ? WonCount : LostCount)++;
            WeakenedCount += (!Outcome.bWon && (Outcome.Lairs[Index].Guards != Lair.Guards)) ? 1 : 0;
        }
    }
    EXPECT_GT(WonCount, 50);
    EXPECT_GT(LostCount, 20);
    EXPECT_GT(WeakenedCount, 5);
}


TEST_P(FOldLairsTest, GivesTheSameRewards)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(10);

    std::mt19937 Dice(GetParam());
    for(int Round = 0; Round < 300; Round++)
    {
        std::vector<FLair> Lairs = OldGameBridge::ReadLairs();
        const size_t Index = Dice() % (LairCount - FreeLairCount);
        ChangeTreasure(Lairs[Index], Dice);

        std::vector<FWizard> Wizards = OldGameBridge::ReadWizards();
        ChangeWizard(Wizards[Computer], Dice);
        const int UnitCount = static_cast<int>(Dice() % 10);        // with 9 there is no room for a prisoner
        const uint32_t Seed = static_cast<uint32_t>(Dice());

        const FOutcome Outcome = CompareEntering(static_cast<int16_t>(Index), [&]
        {
            OldGameBridge::WriteLairs(Lairs);
            OldGameBridge::WriteWizards(Wizards);
            OldGameBridge::TakeOverGame();      // the module has the wizards, too
            CreateArmy(Lairs[Index], EUnitType::Sprites, UnitCount);
            Set_Random_Seed(Seed);
        });
        ASSERT_TRUE(Outcome.bWon);
        ASSERT_FALSE(HasFailure()) << "round " << Round;
    }
}


// The old code decides about ruins, destroys the town and chooses the guards. The new module only gets the result.
TEST_P(FOldLairsTest, PutsRuinsInTheSameEntry)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(1);

    std::vector<s_BATTLE_UNIT> Monsters(3);
    s_BATTLE_UNIT * const OldBattleUnits = battle_units;
    int RuinsCount = 0;
    for(uint32_t Round = 0; Round < 40; Round++)
    {
        FOldGame::TakeSnapshot();
        FNewLairs New;
        const int16_t City = static_cast<int16_t>(Round % static_cast<uint32_t>(_cities));
        const FMapPosition Position{{_CITIES[City].wx, _CITIES[City].wy}, static_cast<EPlane>(_CITIES[City].wp)};

        // Two Hydras and Hell Hounds have won in the town.
        for(size_t Index = 0; Index < Monsters.size(); Index++)
        {
            const EUnitType Type = (Index == 1) ? EUnitType::HellHounds : EUnitType::Hydra;
            Create_Unit(static_cast<int16_t>(ToIndex(Type)), NEUTRAL_PLAYER_IDX, Position.Square.X, Position.Square.Y, _CITIES[City].wp, 2000);
            Monsters[Index] = {};
            Monsters[Index].status = bus_Active;
            Monsters[Index].controller_idx = NEUTRAL_PLAYER_IDX;
            Monsters[Index].unit_idx = static_cast<int16_t>(_units - 1);
        }
        battle_units = Monsters.data();
        _combat_total_unit_count = static_cast<int16_t>(Monsters.size());
        _combat_environ = cnv_Enemy_City;
        _combat_environ_idx = City;
        _combat_wx = Position.Square.X;
        _combat_wy = Position.Square.Y;
        _combat_wp = static_cast<int16_t>(Position.Plane);
        combat_results_gold = static_cast<int16_t>(10 * Round);
        Set_Random_Seed(1000 * (Round + 1));

        if(Rampage_Combat_City() == 668)
        {
            const std::vector<FLair> OldLairs = OldGameBridge::ReadLairs();
            RuinsCount++;
            EXPECT_TRUE(New.Get().HasRoomForRuins());
            EXPECT_TRUE(New.Get().AddRuins(Position, {{EUnitType::Hydra, 2, 2}, {EUnitType::HellHounds, 1, 1}}, combat_results_gold).has_value());
            OldGameBridge::WriteLairs(New.Get().GetAll());
            ExpectSameLairs(OldGameBridge::ReadLairs(), OldLairs);
        }
        battle_units = OldBattleUnits;
        FOldGame::RestoreSnapshot();
    }
    EXPECT_GT(RuinsCount, 5);

    // No free entry, no ruins
    std::vector<FLair> Full = OldGameBridge::ReadLairs();
    for(FLair & Lair : Full)
    {
        Lair.Type = ELairType::Cave;
        Lair.bIsIntact = true;
    }
    OldGameBridge::WriteLairs(Full);
    for(int Round = 0; Round < 10; Round++)
    {
        EXPECT_EQ(Rampage_Combat_City(), 666);
    }
    EXPECT_FALSE(FNewLairs().Get().HasRoomForRuins());
}
