// The way of a person through a lair, with the real windows: every picture and the world afterwards, as the old code had it.

#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameData.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "random.h"

#include "MainScr.h"
#include "NEXTTURN.h"

#include "Support/ExpectedText.h"
#include "Support/OldGame.h"

namespace
{

constexpr FInput Yes{'Y'};
constexpr FInput No{'N'};
constexpr FInput Accept{'A'};
constexpr FInput Reject{0, 270, 187};
constexpr FInput Escape{27};
constexpr FInput HeroWeaponSlot{0, 81, 36};
constexpr FInput FirstVaultSlot{0, 86, 187};
constexpr FInput SecondVaultSlot{0, 107, 187};
constexpr FInput ThirdVaultSlot{0, 128, 187};

struct FVisit
{
    std::string Name;
    std::function<void(FLair &)> Prepare;
    EUnitType Army = EUnitType::GreatDrake;
    std::vector<FInput> Inputs;
};

// A lair on Arcanus with room for an army on land next to it
size_t FindLair(FMapSquare & Neighbour)
{
    const std::vector<FLair> Lairs = OldGameBridge::ReadLairs();
    const size_t FirstScattered = (2 * NUM_TOWERS) + NUM_NODES;
    for(size_t Slot = FirstScattered; Slot < Lairs.size(); Slot++)
    {
        const FMapPosition & Position = Lairs[Slot].Position;
        Neighbour = FMapSquare{static_cast<int16_t>(Position.Square.X - 1), Position.Square.Y};
        if(Lairs[Slot].bIsIntact && (Position.Plane == EPlane::Arcanus) && (_landmasses[Neighbour.ToIndex()] != 0)
            && (OldGameBridge::CreateUnits()->CountAt(FMapPosition{Neighbour, EPlane::Arcanus}, FWizardId()) == 0))
        {
            return Slot;
        }
    }
    ADD_FAILURE() << "no lair";
    return 0;
}

std::string DescribeLair(const FLair & Lair)
{
    std::ostringstream Text;
    Text << "lair type " << ToIndex(Lair.Type) << (Lair.bIsIntact ? " intact" : " cleared");
    for(const FLairGuards & Kind : Lair.Guards)
    {
        Text << ", guards " << ToIndex(Kind.Type) << ": " << Kind.Count << " of " << Kind.InitialCount;
    }
    Text << ", gold " << Lair.Gold << " mana " << Lair.Mana << " spell " << Lair.SpellRarity << " specials " << Lair.SpecialCount << " prisoner "
        << Lair.bHasPrisoner << " items " << Lair.ItemValues.size() << " found " << Lair.FoundBy.size() << " fought " << Lair.FoughtBy.size() << "\n";
    return Text.str();
}

std::string DescribeWorldWithoutLairs()
{
    std::ostringstream Text;
    std::istringstream Lines(FOldGame::DescribeWorld());
    for(std::string Line; std::getline(Lines, Line);)
    {
        if(Line.rfind("lairs ", 0) != 0)        // has bytes that mean nothing
        {
            Text << Line << "\n";
        }
    }
    return Text.str();
}

std::string PlayVisit(const FVisit & Visit)
{
    FMapSquare Neighbour;
    const size_t Slot = FindLair(Neighbour);

    std::vector<FLair> Lairs = OldGameBridge::ReadLairs();
    FLair & Lair = Lairs[Slot];
    Lair.Type = ELairType::Cave;
    Lair.Guards = {};
    Lair.Gold = 0;
    Lair.Mana = 0;
    Lair.SpellRarity = 0;
    Lair.SpecialCount = 0;
    Lair.bHasPrisoner = false;
    Lair.ItemValues.clear();
    Visit.Prepare(Lair);
    OldGameBridge::WriteLairs(Lairs);
    OldGameBridge::TakeOverGame();

    constexpr int16_t ArmySize = 4;
    std::vector<int16_t> Troops;
    for(int Count = 0; Count < ArmySize; Count++)
    {
        Create_Unit(static_cast<int16_t>(ToIndex(Visit.Army)), HUMAN_PLAYER_IDX, Neighbour.X, Neighbour.Y, ARCANUS_PLANE, 2000);
        Troops.push_back(static_cast<int16_t>(_units - 1));
        _UNITS[_units - 1].moves2 = _UNITS[_units - 1].moves2_max;
        _UNITS[_units - 1].Finished = ST_FALSE;
    }
    Troops.resize(MAX_STACK);
    Set_Random_Seed(4711);

    std::ostringstream Text;
    Text << "== " << Visit.Name << "\n";
    Text << FOldGame::UseWindows([&]
    {
        _map_x = static_cast<int16_t>(Lair.Position.Square.X - 6);
        _map_y = static_cast<int16_t>(Lair.Position.Square.Y - 5);
        Move_Units(HUMAN_PLAYER_IDX, Lair.Position.Square.X, Lair.Position.Square.Y, 0, &_map_x, &_map_y, ARCANUS_PLANE, ArmySize, Troops.data());
    }, Visit.Inputs);
    Text << DescribeLair(OldGameBridge::ReadLairs()[Slot]) << DescribeWorldWithoutLairs();
    return Text.str();
}

FLairGuards MakeGuards(EUnitType Type, int Count)
{
    return FLairGuards{Type, Count, Count};
}

} // namespace


TEST(FLairWindows, SamePicturesAndWorldAsBefore)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(12345);
    for(int Turn = 0; Turn < 5; Turn++)
    {
        FOldGame::PlayTurn();
    }

    constexpr EUnitType Winner = EUnitType::GreatDrake;
    const std::vector<FVisit> Visits =
    {
        {"no", [](FLair & Lair)
        {
            Lair.Guards = {MakeGuards(EUnitType::Cockatrices, 2), MakeGuards(EUnitType::Sprites, 1)};
        }, Winner, {No}},
        {"lost", [](FLair & Lair)
        {
            Lair.Type = ELairType::Ruins;
            Lair.Guards = {MakeGuards(EUnitType::GreatDrake, 4), MakeGuards(EUnitType::Hydra, 2)};
        }, EUnitType::Sprites, {Yes}},
        {"won", [](FLair & Lair)
        {
            Lair.Guards = {MakeGuards(EUnitType::Sprites, 2), FLairGuards()};
            Lair.Gold = 120;
            Lair.Mana = 1;
        }, Winner, {Yes}},
        {"nothing inside", [](FLair & Lair) { Lair.Type = ELairType::Keep; }, Winner, {}},
        {"items and spell", [](FLair & Lair)
        {
            Lair.Type = ELairType::NatureNode;
            Lair.ItemValues = {400, 900, 1500};
            Lair.SpellRarity = 2;
            Lair.Mana = 250;
        }, Winner, {Escape, Escape, Escape, FirstVaultSlot, Escape, SecondVaultSlot, Escape, ThirdVaultSlot}},
        {"prisoner accepted, item, spell", [](FLair & Lair)
        {
            Lair.Type = ELairType::FallenTemple;
            Lair.bHasPrisoner = true;
            Lair.ItemValues = {700};
            Lair.SpellRarity = 1;
        }, Winner, {Escape, Escape, Accept, Escape, Escape, HeroWeaponSlot}},
        {"prisoner rejected", [](FLair & Lair)
        {
            Lair.Type = ELairType::MonsterLair;
            Lair.bHasPrisoner = true;
            Lair.Gold = 30;
        }, Winner, {Escape, Escape, Reject}},
        {"specials", [](FLair & Lair)
        {
            Lair.Type = ELairType::Dungeon;
            Lair.SpecialCount = 2;
        }, Winner, {}},
        {"tower", [](FLair & Lair)
        {
            Lair.Type = ELairType::Tower;
            Lair.SpecialCount = 1;
        }, Winner, {}},
    };

    FOldGame::TakeSnapshot();
    std::string Text;
    for(const FVisit & Visit : Visits)
    {
        Text += PlayVisit(Visit);
        FOldGame::RestoreSnapshot();
    }
    CheckExpectedText("LairWindows", Text);
}
