#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "Buildings.h"
#include "CityEnchantments.h"
#include "GameIds.h"
#include "HeroDefs.h"
#include "IUnits.h"
#include "MapPosition.h"
#include "OldGameDecisions.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameHeroes.h"
#include "OldGameItems.h"
#include "OldGameUnits.h"
#include "OverlandEnchantmentSet.h"
#include "Races.h"
#include "TownDefs.h"
#include "UnitDefs.h"
#include "UnitTypes.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "STU_GARB.h"
#include "random.h"

#include "CITYCALC.h"
#include "MainScr.h"
#include "NEXTTURN.h"
#include "Spells132.h"
#include "Terrain.h"
#include "UNITTYPE.h"

#include "Support/OldGame.h"

// Without a header in the old code
extern int16_t _active_stack_path_length;

namespace
{

constexpr uint32_t Seed = 4711;
constexpr int16_t Person = 0;
constexpr int16_t Computer = 1;
constexpr int16_t HeroType = 7;
constexpr int8_t Recalled = 100;
constexpr int8_t BattlePlane = 9;

const FUnit * FindInModule(FUnitId Unit)
{
    return OldGameBridge::GetSession().GetUnits().Find(Unit);
}

size_t CountInModule()
{
    return OldGameBridge::GetSession().GetUnits().GetAll().size();
}

struct FSeenUnit
{
    FUnitId Id;
    int Type = 0;
    int Owner = 0;
    int X = 0;
    int Y = 0;
    int Plane = 0;
    int Experience = 0;

    bool operator==(const FSeenUnit &) const = default;
};

std::vector<FSeenUnit> LookAtSlots()
{
    std::vector<FSeenUnit> Seen;
    for(int Slot = 0; Slot < _units; Slot++)
    {
        const s_UNIT & Unit = _UNITS[Slot];
        Seen.push_back({OldGameBridge::ToUnitId(Slot), Unit.type, Unit.owner_idx, Unit.wx, Unit.wy, Unit.wp, Unit.XP});
    }
    return Seen;
}

int16_t AddUnit(int16_t Player, EUnitType Type)
{
    EXPECT_TRUE(OldGameBridge::CreateUnit(Type, Player, 10, 11, 0));
    return static_cast<int16_t>(_units - 1);
}

int16_t AddHero(int16_t Player)
{
    OldGameBridge::HireHero(Player, HeroType);
    OldGameBridge::SetHeroGone(Player, HeroType);
    return static_cast<int16_t>(_units - 1);
}

s_OWNED_HERO & GetGear(int16_t Player, int16_t Slot)
{
    return _players[Player].Heroes[_UNITS[Slot].Hero_Slot];
}

// Some units more, heroes at the end, and every unit can be told by its experience.
void StartWithUnits()
{
    FOldGame::StartNewWorld(Seed);
    for(int Index = 0; Index < 5; Index++)
    {
        AddUnit(Person, EUnitType::HighManBowmen);
        AddUnit(Computer, EUnitType::HighManSpearmen);
    }
    AddHero(Person);
    AddHero(Computer);
    for(int Slot = 0; Slot < _units; Slot++)
    {
        _UNITS[Slot].XP = Slot;
    }
    ASSERT_GE(_units, 12);
    ASSERT_TRUE(OldGameBridge::AreUnitsInStep());
}

struct FNumbers
{
    int GoldUpkeep = 0;
    int ManaUpkeep = 0;
    int Moves = 0;
    int MaxHits = 0;

    bool operator==(const FNumbers &) const = default;
};

FNumbers GetNumbers(int Slot)
{
    return {OldGameBridge::GetUnitGoldUpkeep(Slot), OldGameBridge::GetUnitManaUpkeep(Slot), OldGameBridge::GetUnitMoves(Slot),
        OldGameBridge::GetUnitMaxHits(Slot)};
}

constexpr int16_t Untouched = 77;

// Cavalry, Forester, Mountaineer, Swimming, Sailing, Flying, and one behind them that has to stay
using FFlags = std::array<int16_t, 7>;

FFlags GetFlags(const std::vector<int16_t> & Slots)
{
    FFlags Flags;
    Flags.fill(Untouched);
    OldGameBridge::GetStackMoveFlags(Slots.data(), static_cast<int>(Slots.size()), Flags.data());
    return Flags;
}

int16_t GetMovesLeft(const std::vector<int16_t> & Slots)
{
    return OldGameBridge::GetStackMovesLeft(Slots.data(), static_cast<int>(Slots.size()));
}

std::vector<int16_t> GetRiders(const std::vector<int16_t> & Slots)
{
    std::vector<int16_t> Riders(Slots.size() + 1, Untouched);
    const int16_t Count = OldGameBridge::FindBoatRiders(Slots.data(), static_cast<int>(Slots.size()), Riders.data());
    EXPECT_EQ(Riders[static_cast<size_t>(Count)], Untouched);
    Riders.resize(static_cast<size_t>(Count));
    return Riders;
}

int16_t AddUnitWith(EUnitType Type, uint32_t Enchantments)
{
    const int16_t Slot = AddUnit(Person, Type);
    _UNITS[Slot].enchantments = Enchantments;
    return Slot;
}

void GiveItem(int16_t Player, int16_t Hero, uint32_t Powers)
{
    const int16_t Item = OldGameBridge::MakeItem(0, Player, 0);
    ASSERT_NE(Item, ST_UNDEFINED);
    _ITEMS_writable[Item].powers = Powers;
    OldGameBridge::TakeOverGame();
    GetGear(Player, Hero).Items[1] = Item;
}

// As after an old save was corrected, or when a dead slot was used again
void ReverseTheModule()
{
    std::vector<FUnit> Units = OldGameBridge::ReadUnits();
    std::reverse(Units.begin(), Units.end());
    OldGameBridge::GetSession().GetUnits().TakeOver(std::move(Units));
    ASSERT_NE(OldGameBridge::ToUnitId(0), OldGameBridge::GetSession().GetUnits().GetAll().front());
    ASSERT_TRUE(OldGameBridge::AreUnitsInStep());
}

template<typename TGet>
auto FromAllSlots(TGet Get)
{
    std::vector<int> Values;
    std::transform(_UNITS, _UNITS + _units, std::back_inserter(Values), [Get](const s_UNIT & Unit) { return static_cast<int>(Get(Unit)); });
    return Values;
}

int GetDamage(const s_UNIT & Unit) { return Unit.Damage; }
int GetExperience(const s_UNIT & Unit) { return Unit.XP; }
uint8_t GetMutations(int Slot) { return static_cast<uint8_t>(_UNITS[Slot].mutations); }

template<typename TCondition>
EUnitType FindType(TCondition Condition)
{
    for(int Type = ToIndex(EUnitType::Trireme); Type < NUM_UNIT_TYPES; Type++)
    {
        if(Condition(_unit_type_table[Type]))
        {
            return static_cast<EUnitType>(Type);
        }
    }
    ADD_FAILURE() << "no unit is like this";
    return EUnitType::Trireme;
}

EUnitType FindTypeWithResistance(int From, int To)
{
    return FindType([From, To](const s_UNIT_TYPE & Type) { return (Type.Resist >= From) && (Type.Resist <= To); });
}

// Of all figures together, with and without Charm of Life
EUnitType FindTypeWithHits(int Hits, int CharmedHits)
{
    return FindType([Hits, CharmedHits](const s_UNIT_TYPE & Type)
    {
        const int Bonus = std::max(Type.Hits / 4, 1);
        return (Type.Figures * Type.Hits == Hits) && (Type.Figures * (Type.Hits + Bonus) == CharmedHits) && (Type.race_type != ToIndex(ERace::Death));
    });
}

// Where the garbage is not above the limit for the first cost, or is above it for any turn
uint32_t FindGarbageSeed(bool bIsHarmless)
{
    for(uint32_t GarbageSeed = 1;; GarbageSeed++)
    {
        Set_Stack_Garbage_Seed(GarbageSeed);
        const int16_t Garbage = Stack_Garbage();
        if(bIsHarmless ? (Garbage <= 0) : (Garbage > 10000))
        {
            return GarbageSeed;
        }
    }
}

std::optional<FMercenaryOffer> RollOffer(int16_t Player, uint32_t GameSeed, bool bIsHarmless = true)
{
    Set_Stack_Garbage_Seed(FindGarbageSeed(bIsHarmless));
    Set_Random_Seed(GameSeed);
    return OldGameBridge::RollMercenaries(Player);
}

// None: nobody comes, or the player does not want them.
std::optional<FMercenaryOffer> FindAcceptedOffer(int16_t Player, uint32_t GameSeed)
{
    const std::optional<FMercenaryOffer> Offer = RollOffer(Player, GameSeed);
    return (Offer && OldGameBridge::MakeDecisionMaker(Player)->HireMercenaries(*Offer)) ? Offer : std::nullopt;
}


// Turn 100, much gold, no Charismatic, and a seed that gives an offer
void StartWithOffer(int16_t Player, uint32_t & GameSeed, FMercenaryOffer & Offer)
{
    _turn = 100;
    _players[Player].gold_reserve = 30000;
    _players[Player].charismatic = 0;
    for(GameSeed = 1; GameSeed < 100; GameSeed++)
    {
        const std::optional<FMercenaryOffer> Rolled = RollOffer(Player, GameSeed);
        if(Rolled && (Rolled->Cost % 2 == 0))
        {
            Offer = *Rolled;
            return;
        }
    }
    FAIL() << "nobody comes";
}

bool IsFromMyrror(EUnitType Type)
{
    const ERace Race = static_cast<ERace>(static_cast<int>(_unit_type_table[ToIndex(Type)].race_type));
    return (Race == ERace::Beastman) || (Race == ERace::DarkElf) || (Race == ERace::Draconian) || (Race == ERace::Dwarf) || (Race == ERace::Troll);
}

// From which planes mercenaries come
std::array<bool, NUM_PLANES> FindPlanesOfOffers(int16_t Player)
{
    std::array<bool, NUM_PLANES> bComeFrom = {};
    for(uint32_t GameSeed = 1; GameSeed <= 200; GameSeed++)
    {
        if(const std::optional<FMercenaryOffer> Offer = RollOffer(Player, GameSeed))
        {
            bComeFrom[IsFromMyrror(Offer->Type) ? MYRROR_PLANE : ARCANUS_PLANE] = true;
        }
    }
    return bComeFrom;
}

constexpr uint8_t AnyChaosMutation = CC_FLIGHT | CC_ARMOR | CC_BREATH;

// The slot behind the last unit, which goes into the save, too
std::array<unsigned char, sizeof(s_UNIT)> LookBehindTheLastUnit()
{
    std::array<unsigned char, sizeof(s_UNIT)> Bytes;
    std::memcpy(Bytes.data(), static_cast<const void *>(&_UNITS[_units]), Bytes.size());
    return Bytes;
}

// Every third one is dead, so there are more slots than units.
void FillSlots(int Count)
{
    while(_units < Count)
    {
        ASSERT_TRUE(OldGameBridge::CreateUnitWithoutLimit(EUnitType::Sprites, NEUTRAL_PLAYER_IDX, 1, 1, 0));
        if((_units % 3) == 0)
        {
            OldGameBridge::KillUnit(_units - 1, EUnitLoss::Killed);
        }
    }
    ASSERT_LT(CountInModule(), static_cast<size_t>(Count));
}

// Nothing that would change a new unit
void TakePowersFrom(int16_t Player)
{
    s_WIZARD & Wizard = _players[Player];
    Wizard.alchemy = 0;
    Wizard.warlord = 0;
    Wizard.Globals[ToIndex(EOverlandEnchantment::Crusade)] = 0;
    Wizard.Globals[ToIndex(EOverlandEnchantment::ChaosSurge)] = 0;
}

int16_t FindTown(int16_t Player)
{
    const s_CITY * const Town = std::find_if(_CITIES, _CITIES + _cities, [Player](const s_CITY & City) { return City.owner_idx == Player; });
    EXPECT_NE(Town, _CITIES + _cities);
    return static_cast<int16_t>(Town - _CITIES);
}

// As a town asks for it. False: there are too many.
bool CreateFromTown(int Player, FMapPosition Position, int Experience, int Weapons)
{
    FNewUnit NewUnit;
    NewUnit.Type = EUnitType::HighManSpearmen;
    NewUnit.Owner = OldGameBridge::ToWizardId(Player);
    NewUnit.Position = Position;
    NewUnit.Experience = Experience;
    NewUnit.Weapons = Weapons;
    NewUnit.bIsFromTown = true;
    NewUnit.Limit = (Player == Person) ? 980 : 950;
    const int CountBefore = _units;
    const std::optional<FUnitId> Id = OldGameBridge::CreateUnits()->Create(NewUnit, OldGameBridge::ReadOverlandEnchantments());
    EXPECT_EQ(_units, CountBefore + (Id.has_value() ? 1 : 0));
    EXPECT_TRUE(!Id.has_value() || (*Id == OldGameBridge::ToUnitId(CountBefore)));
    return Id.has_value();
}

// Ends the production of the town. Gives the new unit, none when there is no new one.
std::optional<FUnit> FinishInTown(int16_t Town, EUnitType Type)
{
    const int CountBefore = _units;
    _CITIES[Town].construction = static_cast<int16_t>(100 + ToIndex(Type));
    _CITIES[Town].Prod_Accu = 10000;
    FOldGame::GrowOneTown(Town);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    if(_units == CountBefore)
    {
        return std::nullopt;
    }
    EXPECT_EQ(_units, CountBefore + 1);
    const FUnit * Unit = FindInModule(OldGameBridge::ToUnitId(_units - 1));
    EXPECT_NE(Unit, nullptr);
    return (Unit != nullptr) ? std::optional(*Unit) : std::nullopt;
}

} // namespace


TEST(FOldGameUnits, ADeadUnitIsGoneAndItsSlotStays)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const int16_t PersonsHero = static_cast<int16_t>(_units - 2);
    const int16_t ComputersHero = static_cast<int16_t>(_units - 1);
    constexpr int16_t Killed = 3;
    std::vector<FSeenUnit> Expected = LookAtSlots();
    const FUnitId Dead = Expected[Killed].Id;
    ASSERT_TRUE(Dead.IsValid());

    OldGameBridge::KillUnit(Killed, EUnitLoss::Killed);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    EXPECT_EQ(FindInModule(Dead), nullptr);
    EXPECT_FALSE(OldGameBridge::ToUnitId(Killed).IsValid());
    EXPECT_EQ(_UNITS[Killed].owner_idx, ST_UNDEFINED);
    std::vector<FSeenUnit> Seen = LookAtSlots();
    ASSERT_EQ(Seen.size(), Expected.size());
    Seen.erase(Seen.begin() + Killed);
    Expected.erase(Expected.begin() + Killed);
    EXPECT_EQ(Seen, Expected);
    // The old limits count its slot.
    const std::unique_ptr<IUnits> Units = OldGameBridge::CreateUnits();
    EXPECT_EQ(Units->GetCount(), _units);
    EXPECT_EQ(CountInModule(), static_cast<size_t>(_units - 1));

    Delete_Dead_Units();
    EXPECT_EQ(Units->GetCount(), _units);
    EXPECT_EQ(CountInModule(), static_cast<size_t>(_units));
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    EXPECT_EQ(LookAtSlots(), Expected);
    EXPECT_EQ(GetGear(Person, static_cast<int16_t>(PersonsHero - 1)).unit_idx, PersonsHero - 1);
    EXPECT_EQ(GetGear(Computer, static_cast<int16_t>(ComputersHero - 1)).unit_idx, ComputersHero - 1);

    // What is behind the last unit now does not belong to the module.
    _UNITS[_units].XP = 77;
    EXPECT_EQ(LookAtSlots(), Expected);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, SeveralDieInOneLoop)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const int16_t PersonsHero = static_cast<int16_t>(_units - 2);
    const int16_t Last = static_cast<int16_t>(_units - 1);
    const auto Dies = [Last](int Slot) { return (Slot == 0) || (Slot == 5) || (Slot == 6) || (Slot == Last); };

    const std::vector<FSeenUnit> Before = LookAtSlots();
    std::vector<FSeenUnit> Expected;
    for(int16_t Slot = 0; Slot < _units; Slot++)
    {
        if(Dies(Slot))
        {
            OldGameBridge::KillUnit(Slot, EUnitLoss::Killed);
            EXPECT_TRUE(OldGameBridge::AreUnitsInStep()) << "slot " << Slot;
        }
        else
        {
            Expected.push_back(Before[static_cast<size_t>(Slot)]);
        }
    }
    EXPECT_EQ(CountInModule(), Expected.size());

    Delete_Dead_Units();
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    EXPECT_EQ(LookAtSlots(), Expected);
    EXPECT_EQ(GetGear(Person, static_cast<int16_t>(PersonsHero - 3)).unit_idx, PersonsHero - 3);
}


TEST(FOldGameUnits, ARecalledUnitKeepsItsOwner)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const int16_t Hero = static_cast<int16_t>(_units - 1);
    const size_t Count = CountInModule();
    for(const int16_t Slot : {int16_t{2}, Hero})
    {
        const FUnitId Id = OldGameBridge::ToUnitId(Slot);
        const int8_t Owner = _UNITS[Slot].owner_idx;
        ASSERT_NE(FindInModule(Id), nullptr);

        _UNITS[Slot].owner_idx = Recalled;
        _UNITS[Slot].XP += 3;
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
        ASSERT_NE(FindInModule(Id), nullptr);
        EXPECT_EQ(FindInModule(Id)->Owner, OldGameBridge::ToWizardId(Owner));

        // Another unit changes in the meantime.
        OldGameBridge::CreateUnits()->SetDamage(OldGameBridge::ToUnitId(1), 1);
        EXPECT_EQ(_UNITS[Slot].owner_idx, Recalled);
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

        _UNITS[Slot].owner_idx = Owner;
        EXPECT_EQ(OldGameBridge::ToUnitId(Slot), Id);
        EXPECT_EQ(FindInModule(Id)->Experience, Slot + 3);
        EXPECT_EQ(CountInModule(), Count);
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    }
}


TEST(FOldGameUnits, ARecalledUnitThatIsRemovedComesBackAsAnother)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    constexpr int16_t Slot = 2;
    const size_t Count = CountInModule();
    const int8_t Owner = _UNITS[Slot].owner_idx;
    const FUnitId Id = OldGameBridge::ToUnitId(Slot);
    _UNITS[Slot].owner_idx = Recalled;
    OldGameBridge::CreateUnits()->Remove(Id, EUnitLoss::Killed);
    EXPECT_EQ(_UNITS[Slot].owner_idx, Recalled);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    _UNITS[Slot].owner_idx = Owner;
    EXPECT_NE(OldGameBridge::ToUnitId(Slot), Id);
    EXPECT_NE(FindInModule(OldGameBridge::ToUnitId(Slot)), nullptr);
    EXPECT_EQ(CountInModule(), Count);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, ASummonedOneIsNoUnit)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const size_t Count = CountInModule();

    // From the map, as when it dies
    const int16_t Slot = AddUnit(Person, EUnitType::PhantomWarriors);
    const FUnitId Id = OldGameBridge::ToUnitId(Slot);
    EXPECT_NE(FindInModule(Id), nullptr);
    _UNITS[Slot].wp = BattlePlane;
    EXPECT_EQ(FindInModule(Id), nullptr);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    _UNITS[Slot].XP = 20;
    _UNITS[Slot].Damage = 1;
    _UNITS[Slot].owner_idx = Computer;
    EXPECT_FALSE(OldGameBridge::ToUnitId(Slot).IsValid());
    EXPECT_EQ(_units, Slot + 1);
    EXPECT_EQ(CountInModule(), Count);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    // On the plane of the battle from the start, as the spells create it
    ASSERT_TRUE(OldGameBridge::CreateUnitWithoutLimit(EUnitType::PhantomWarriors, Person, 0, 0, BattlePlane));
    EXPECT_EQ(_units, Slot + 2);
    EXPECT_EQ(CountInModule(), Count);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    OldGameBridge::KillUnit(Slot, EUnitLoss::Killed);
    OldGameBridge::KillUnit(Slot + 1, EUnitLoss::Killed);
    Delete_Dead_Units();
    EXPECT_EQ(_units, Slot);
    EXPECT_EQ(CountInModule(), Count);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


// End_Of_Combat() does this before KillUnit(), so the fallen unit is still one.
TEST(FOldGameUnits, AFallenUnitBecomesAZombie)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    constexpr int16_t Slot = 4;
    const size_t Count = CountInModule();
    const FUnitId Id = OldGameBridge::ToUnitId(Slot);
    const int8_t Winner = (_UNITS[Slot].owner_idx == Computer) ? int8_t{Person} : int8_t{Computer};
    _UNITS[Slot].type = ToIndex(EUnitType::Zombies);
    _UNITS[Slot].owner_idx = Winner;
    EXPECT_EQ(OldGameBridge::ToUnitId(Slot), Id);
    ASSERT_NE(FindInModule(Id), nullptr);
    EXPECT_EQ(FindInModule(Id)->Type, EUnitType::Zombies);
    EXPECT_EQ(FindInModule(Id)->Owner, OldGameBridge::ToWizardId(Winner));
    EXPECT_EQ(CountInModule(), Count);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, ADeadSlotUsedAgainIsANewUnit)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    constexpr int16_t Slot = 4;
    const size_t Count = CountInModule();
    const FUnitId Dead = OldGameBridge::ToUnitId(Slot);
    OldGameBridge::KillUnit(Slot, EUnitLoss::Killed);

    // The same fields as in End_Of_Combat(), the plane last
    s_UNIT & Unit = _UNITS[Slot];
    Unit.type = ToIndex(EUnitType::Zombies);
    Unit.owner_idx = Computer;
    Unit.XP = 0;
    Unit.Level = 0;
    Unit.wx = 20;
    Unit.wy = 21;
    EXPECT_FALSE(OldGameBridge::ToUnitId(Slot).IsValid());      // still on no plane
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    Unit.wp = 1;

    const FUnitId Id = OldGameBridge::ToUnitId(Slot);
    EXPECT_NE(Id, Dead);
    EXPECT_EQ(FindInModule(Dead), nullptr);
    const FUnit * Zombie = FindInModule(Id);
    ASSERT_NE(Zombie, nullptr);
    EXPECT_EQ(Zombie->Type, EUnitType::Zombies);
    EXPECT_EQ(Zombie->Owner, OldGameBridge::ToWizardId(Computer));
    EXPECT_EQ(Zombie->Position, (FMapPosition{{20, 21}, EPlane::Myrror}));
    EXPECT_EQ(CountInModule(), Count);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    Unit.Damage = 2;
    EXPECT_EQ(OldGameBridge::ToUnitId(Slot), Id);
    EXPECT_EQ(FindInModule(Id)->Damage, 2);
    Delete_Dead_Units();
    EXPECT_EQ(OldGameBridge::ToUnitId(Slot), Id);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, AHeroHasHisGear)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    for(const int16_t Player : {Person, Computer})
    {
        const int16_t Slot = AddHero(Player);
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
        const FUnitId Id = OldGameBridge::ToUnitId(Slot);
        s_OWNED_HERO & Gear = GetGear(Player, Slot);
        const int16_t Item = OldGameBridge::MakeItem(0, Player, 0);
        ASSERT_NE(Item, ST_UNDEFINED);
        Gear.Items[1] = Item;
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
        Gear.name.Set("Somebody");
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

        const FUnit * Hero = FindInModule(Id);
        ASSERT_TRUE((Hero != nullptr) && Hero->Hero.has_value());
        EXPECT_EQ(Hero->Hero->Slot, _UNITS[Slot].Hero_Slot);
        EXPECT_EQ(Hero->Hero->Name, "Somebody");
        EXPECT_FALSE(Hero->Hero->Items[0].IsValid());
        EXPECT_EQ(Hero->Hero->Items[1], OldGameBridge::ToItemId(Item));
        EXPECT_TRUE(Hero->Hero->Items[1].IsValid());

        OldGameBridge::KillUnit(Slot, (Player == Person) ? EUnitLoss::Killed : EUnitLoss::Dismissed);
        EXPECT_EQ(FindInModule(Id), nullptr);
        EXPECT_EQ(Gear.unit_idx, ST_UNDEFINED);
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

        Gear.name.Set("Nobody");        // of a free place, nothing happens
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    }
}


TEST(FOldGameUnits, TheWindowFollowsTheModule)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const std::unique_ptr<IUnits> Units = OldGameBridge::CreateUnits();

    FNewUnit New;
    New.Type = EUnitType::HighManBowmen;
    New.Owner = OldGameBridge::ToWizardId(Computer);
    New.Position = FMapPosition{{30, 12}, EPlane::Myrror};
    New.Weapons = wq_Magic;
    const int16_t Slot = _units;
    const std::optional<FUnitId> Id = Units->Create(New, FOverlandEnchantmentSet());
    ASSERT_TRUE(Id.has_value());
    ASSERT_EQ(_units, Slot + 1);
    EXPECT_EQ(OldGameBridge::ToUnitId(Slot), *Id);
    EXPECT_EQ(_UNITS[Slot].type, ToIndex(EUnitType::HighManBowmen));
    EXPECT_EQ(_UNITS[Slot].owner_idx, Computer);
    EXPECT_EQ(_UNITS[Slot].wx, 30);
    EXPECT_EQ(_UNITS[Slot].wy, 12);
    EXPECT_EQ(_UNITS[Slot].wp, 1);
    EXPECT_EQ(_UNITS[Slot].mutations, wq_Magic);
    EXPECT_EQ(_UNITS[Slot].Hero_Slot, ST_UNDEFINED);
    EXPECT_EQ(_UNITS[Slot].Rd_Constr_Left, ST_UNDEFINED);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    Units->SetPosition(*Id, FMapPosition{{31, 13}, EPlane::Arcanus}, true);
    EXPECT_EQ(_UNITS[Slot].wx, 31);
    EXPECT_EQ(_UNITS[Slot].wy, 13);
    EXPECT_EQ(_UNITS[Slot].wp, 0);
    EXPECT_EQ(_UNITS[Slot].in_tower, ST_TRUE);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    const int16_t HeroSlot = static_cast<int16_t>(Slot - 2);
    const FUnitId Hero = OldGameBridge::ToUnitId(HeroSlot);
    const s_OWNED_HERO & Gear = GetGear(Person, HeroSlot);
    const int16_t Item = OldGameBridge::MakeItem(0, Person, 0);
    Units->SetHeroItem(Hero, 2, OldGameBridge::ToItemId(Item));
    EXPECT_EQ(Gear.Items[2], Item);
    Units->SetHeroName(Hero, "Somebody");
    EXPECT_STREQ(Gear.name, "Somebody");
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    // They leave the slots as KillUnit() does.
    Units->Remove(Hero, EUnitLoss::Killed);
    EXPECT_EQ(_units, Slot + 1);
    EXPECT_EQ(_UNITS[HeroSlot].owner_idx, ST_UNDEFINED);
    EXPECT_EQ(_UNITS[HeroSlot].wp, ST_UNDEFINED);
    EXPECT_EQ(_UNITS[HeroSlot].Finished, ST_TRUE);
    EXPECT_EQ(Gear.unit_idx, ST_UNDEFINED);
    EXPECT_EQ(Gear.Items[2], ST_UNDEFINED);
    EXPECT_FALSE(OldGameBridge::ToUnitId(HeroSlot).IsValid());
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    EXPECT_TRUE(OldGameBridge::AreHeroesInStep());

    Units->Remove(*Id, EUnitLoss::Dismissed);
    EXPECT_EQ(_UNITS[Slot].owner_idx, ST_UNDEFINED);
    Delete_Dead_Units();
    EXPECT_EQ(_units, Slot - 1);
    EXPECT_EQ(GetGear(Computer, HeroSlot).unit_idx, HeroSlot);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    const std::optional<FUnitId> Hired = Units->Hire(OldGameBridge::ToWizardId(Person), EUnitType::HeroDwarf, New.Position);
    ASSERT_TRUE(Hired.has_value());
    const int16_t HiredSlot = static_cast<int16_t>(_units - 1);
    EXPECT_EQ(OldGameBridge::ToUnitId(HiredSlot), *Hired);
    ASSERT_NE(_UNITS[HiredSlot].Hero_Slot, ST_UNDEFINED);
    EXPECT_EQ(GetGear(Person, HiredSlot).unit_idx, HiredSlot);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, HaveTheSameNumbersInABattle)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const auto GetType = [](EUnitType Type) -> const s_UNIT_TYPE & { return _unit_type_table[ToIndex(Type)]; };

    // Paid with gold
    const int16_t Bowmen = AddUnit(Person, EUnitType::HighManBowmen);
    _UNITS[Bowmen].Level = UL_ELITE;
    _UNITS[Bowmen].enchantments = UE_ENDURANCE;
    const s_UNIT_TYPE & BowmenType = GetType(EUnitType::HighManBowmen);
    ASSERT_GT(BowmenType.Upkeep, 0);
    EXPECT_EQ(GetNumbers(Bowmen).GoldUpkeep, BowmenType.Upkeep);
    EXPECT_EQ(GetNumbers(Bowmen).Moves, BowmenType.moves2_base + 2);
    EXPECT_EQ(GetNumbers(Bowmen).MaxHits, BowmenType.Hits + 1);

    // Paid with mana
    const int16_t Phantoms = AddUnit(Person, EUnitType::PhantomWarriors);
    _UNITS[Phantoms].enchantments = UE_LION_HEART | UE_FLIGHT;
    const s_UNIT_TYPE & PhantomType = GetType(EUnitType::PhantomWarriors);
    const FNumbers PhantomNumbers = GetNumbers(Phantoms);
    ASSERT_GT(PhantomType.Upkeep, 0);
    EXPECT_EQ(PhantomNumbers.GoldUpkeep, 0);
    EXPECT_GE(PhantomNumbers.ManaUpkeep, PhantomType.Upkeep);
    EXPECT_EQ(PhantomNumbers.Moves, 6);
    EXPECT_EQ(PhantomNumbers.MaxHits, PhantomType.Hits + 3);

    // What all have from overland enchantments
    const int16_t Ship = AddUnit(Person, EUnitType::Trireme);
    _players[Person].Globals[ToIndex(EOverlandEnchantment::WindMastery)] = 1;
    _players[Person].Globals[ToIndex(EOverlandEnchantment::CharmOfLife)] = 1;
    const s_UNIT_TYPE & ShipType = GetType(EUnitType::Trireme);
    EXPECT_EQ(GetNumbers(Ship).Moves, (ShipType.moves2_base * 3) / 2);
    EXPECT_EQ(GetNumbers(Ship).MaxHits, ShipType.Hits + std::max(ShipType.Hits / 4, 1));

    for(const int16_t Slot : {Bowmen, Phantoms, Ship})
    {
        const FNumbers Before = GetNumbers(Slot);
        _UNITS[Slot].wp = BattlePlane;
        ASSERT_FALSE(OldGameBridge::ToUnitId(Slot).IsValid());
        EXPECT_EQ(GetNumbers(Slot), Before) << "slot " << Slot;
    }

    // Recalled: the module still has it with its owner.
    _UNITS[Ship].wp = 0;
    const FNumbers BeforeRecall = GetNumbers(Ship);
    _UNITS[Ship].owner_idx = Recalled;
    EXPECT_EQ(GetNumbers(Ship), BeforeRecall);
    EXPECT_EQ(GetNumbers(AddUnit(Computer, EUnitType::Trireme)).Moves, ShipType.moves2_base / 2);
}


TEST(FOldGameUnits, HaveNumbersWithoutBeingThere)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());

    // What is left behind the last one still looks like a unit.
    const int16_t Behind = AddUnit(Person, EUnitType::PhantomWarriors);
    const FNumbers Before = GetNumbers(Behind);
    ASSERT_GT(Before.ManaUpkeep, 0);
    OldGameBridge::DropLastUnitSlot();
    ASSERT_EQ(_units, Behind);
    EXPECT_EQ(GetNumbers(Behind), Before);

    // The items change the moves, but not those of a dead hero, who has none any more.
    const int16_t Hero = static_cast<int16_t>(_units - 2);
    const int BaseMoves = _unit_type_table[HeroType].moves2_base;
    EXPECT_EQ(GetNumbers(Hero).Moves, BaseMoves);
    const int16_t Item = OldGameBridge::MakeItem(0, Person, 0);
    ASSERT_NE(Item, ST_UNDEFINED);
    _ITEMS_writable[Item].powers = 0;
    _ITEMS_writable[Item].moves2 = 4;
    OldGameBridge::TakeOverGame();
    GetGear(Person, Hero).Items[1] = Item;
    EXPECT_EQ(GetNumbers(Hero).Moves, BaseMoves + 4);

    OldGameBridge::KillUnit(Hero, EUnitLoss::Killed);
    ASSERT_EQ(_UNITS[Hero].owner_idx, ST_UNDEFINED);
    ASSERT_NE(_UNITS[Hero].Hero_Slot, ST_UNDEFINED);
    const FNumbers Dead = GetNumbers(Hero);
    EXPECT_EQ(Dead.Moves, BaseMoves);
    EXPECT_GE(Dead.MaxHits, _unit_type_table[HeroType].Hits);
}


TEST(FOldGameUnits, MoveTogether)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    constexpr int16_t Behind = Untouched;
    const int16_t Walker = AddUnit(Person, EUnitType::HighManBowmen);
    const int16_t Cavalry = AddUnit(Person, EUnitType::HighManCavalry);
    const int16_t Elves = AddUnit(Person, EUnitType::Longbowmen);
    const int16_t Dwarves = AddUnit(Person, EUnitType::DwarfSwordsmen);
    const int16_t Ship = AddUnit(Person, EUnitType::Trireme);
    ASSERT_NE(_unit_type_table[ToIndex(EUnitType::HighManCavalry)].Move_Flags & MV_CAVALRY, 0);
    EXPECT_EQ(GetFlags({Walker}), (FFlags{0, 0, 0, 0, 0, 0, Behind}));
    EXPECT_EQ(GetFlags({Cavalry}), (FFlags{0, 0, 0, 0, 0, 0, Behind}));
    EXPECT_EQ(GetFlags({Walker, Elves}), (FFlags{0, 1, 0, 0, 0, 0, Behind}));
    EXPECT_EQ(GetFlags({Walker, Dwarves}), (FFlags{0, 0, 1, 0, 0, 0, Behind}));
    EXPECT_EQ(GetFlags({Ship, Walker}), (FFlags{0, 0, 0, 0, 1, 0, Behind}));
    EXPECT_EQ(GetFlags({AddUnitWith(EUnitType::HighManBowmen, UE_WATER_WALKING)}), (FFlags{0, 0, 0, 1, 0, 0, Behind}));
    EXPECT_EQ(GetFlags({AddUnitWith(EUnitType::HighManBowmen, UE_FLIGHT)}), (FFlags{0, 0, 0, 0, 0, 1, Behind}));

    // All of it, but never cavalry
    const int16_t FlyingShip = AddUnitWith(EUnitType::Trireme, UE_FLIGHT | UE_PATH_FINDING);
    const int16_t GhostShip = AddUnitWith(EUnitType::Trireme, UE_WATER_WALKING | UE_WRAITH_FORM);
    EXPECT_EQ(GetFlags({FlyingShip, GhostShip}), (FFlags{0, 1, 1, 1, 1, 1, Behind}));

    // The original answers this for a stack of nobody.
    EXPECT_EQ(GetFlags({}), (FFlags{0, 1, 1, 0, 1, 0, Behind}));
}


TEST(FOldGameUnits, MoveAsFastAsTheSlowestOrTheShip)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const int16_t Fast = AddUnit(Person, EUnitType::HighManBowmen);
    const int16_t Slow = AddUnit(Person, EUnitType::HighManBowmen);
    const int16_t Ship = AddUnit(Person, EUnitType::Trireme);
    _UNITS[Fast].moves2 = 4;
    _UNITS[Slow].moves2 = 1;
    _UNITS[Ship].moves2 = 3;
    EXPECT_EQ(GetMovesLeft({Fast}), 4);
    EXPECT_EQ(GetMovesLeft({Fast, Slow}), 1);
    EXPECT_EQ(GetMovesLeft({Slow, Fast}), 1);
    EXPECT_EQ(GetMovesLeft({Slow, Ship, Fast}), 3);
    EXPECT_EQ(GetMovesLeft({}), 0);
}


TEST(FOldGameUnits, RideInTheirOrder)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const int16_t First = AddUnit(Person, EUnitType::HighManBowmen);
    const int16_t Second = AddUnit(Person, EUnitType::HighManSpearmen);
    const int16_t Third = AddUnit(Person, EUnitType::HighManBowmen);
    const int16_t Flyer = AddUnitWith(EUnitType::HighManBowmen, UE_FLIGHT);
    const int16_t Ship = AddUnit(Person, EUnitType::Trireme);
    const int16_t WindWalker = AddUnitWith(EUnitType::HighManBowmen, UE_WIND_WALKING);
    EXPECT_EQ(GetRiders({Third, Flyer, First, Ship, Second}), (std::vector<int16_t>{Third, First, Second}));
    EXPECT_EQ(GetRiders({Ship, Flyer}), std::vector<int16_t>());
    EXPECT_EQ(GetRiders({Third, First, WindWalker}), std::vector<int16_t>());
    EXPECT_EQ(GetRiders({}), std::vector<int16_t>());
}


TEST(FOldGameUnits, MoveWithTheItemsOfAHero)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const int16_t Hero = static_cast<int16_t>(_units - 2);
    const int16_t Walker = AddUnit(Person, EUnitType::HighManBowmen);
    const FFlags Before = GetFlags({Hero});
    ASSERT_EQ(Before[MM_FLYING], 0);
    EXPECT_EQ(GetRiders({Walker, Hero}), (std::vector<int16_t>{Walker, Hero}));

    ASSERT_NO_FATAL_FAILURE(GiveItem(Person, Hero, IP_FLIGHT));
    EXPECT_EQ(GetFlags({Hero})[MM_FLYING], 1);
    EXPECT_EQ(GetRiders({Walker, Hero}), std::vector<int16_t>{Walker});

    // The dead have no items any more, but a stack may still have them.
    OldGameBridge::KillUnit(Hero, EUnitLoss::Killed);
    OldGameBridge::KillUnit(Walker, EUnitLoss::Killed);
    ASSERT_FALSE(OldGameBridge::ToUnitId(Hero).IsValid());
    ASSERT_FALSE(OldGameBridge::ToUnitId(Walker).IsValid());
    EXPECT_EQ(GetFlags({Hero}), Before);
    EXPECT_EQ(GetRiders({Walker, Hero}), (std::vector<int16_t>{Walker, Hero}));
    _UNITS[Walker].enchantments = UE_WATER_WALKING;
    _UNITS[Walker].moves2 = 1;
    _UNITS[Hero].moves2 = 2;
    EXPECT_EQ(GetFlags({Walker})[MM_SWIMMING], 1);
    EXPECT_EQ(GetRiders({Walker, Hero}), std::vector<int16_t>{Hero});
    EXPECT_EQ(GetMovesLeft({Hero, Walker}), 1);
}


TEST(FOldGameUnits, HaveALevelAlsoInABattle)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    _players[Person].warlord = 1;
    const int16_t OnMap = AddUnit(Person, EUnitType::HighManBowmen);
    const int16_t InBattle = AddUnit(Person, EUnitType::HighManBowmen);
    _UNITS[InBattle].wp = BattlePlane;
    ASSERT_FALSE(OldGameBridge::ToUnitId(InBattle).IsValid());
    for(const int16_t Slot : {OnMap, InBattle})
    {
        s_UNIT & Unit = _UNITS[Slot];
        Unit.XP = 500;
        Unit.enchantments = UE_HEROISM | UE_BLESS;
        OldGameBridge::UpdateUnitLevel(Slot);
        EXPECT_EQ(Unit.Level, UL_ELITE + 1);
        EXPECT_EQ(Unit.XP, 120);
        EXPECT_EQ(Unit.enchantments, static_cast<uint32_t>(UE_BLESS));
    }
    const FUnit * Unit = FindInModule(OldGameBridge::ToUnitId(OnMap));
    ASSERT_NE(Unit, nullptr);
    EXPECT_EQ(Unit->Level, UL_ELITE + 1);
    EXPECT_EQ(Unit->Experience, 120);
    EXPECT_EQ(Unit->Enchantments, static_cast<uint32_t>(UE_BLESS));
    EXPECT_FALSE(OldGameBridge::ToUnitId(InBattle).IsValid());
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    _players[Person].Globals[ToIndex(EOverlandEnchantment::Crusade)] = 1;
    OldGameBridge::UpdateUnitLevel(OnMap);
    EXPECT_EQ(_UNITS[OnMap].Level, UL_ELITE + 2);
    _players[Person].Globals[ToIndex(EOverlandEnchantment::Crusade)] = 0;

    // Warlord also counts for a new one with experience.
    ASSERT_TRUE(OldGameBridge::CreateUnit(EUnitType::HighManBowmen, Person, 10, 11, 0, 60));
    const FUnit * Created = FindInModule(OldGameBridge::ToUnitId(_units - 1));
    ASSERT_NE(Created, nullptr);
    EXPECT_EQ(Created->Level, UL_VETERAN + 1);
    EXPECT_EQ(Created->Experience, 60);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, HealInTheOrderOfTheSlots)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    AddUnit(Person, EUnitType::Trireme);
    AddUnit(Computer, EUnitType::DwarfSwordsmen);
    const auto Heal = []
    {
        for(int Slot = 0; Slot < _units; Slot++)
        {
            _UNITS[Slot].Damage = static_cast<int8_t>(1 + (Slot % 4));
        }
        Set_Random_Seed(Seed);
        OldGameBridge::HealUnits();
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    };
    Heal();
    const std::vector<int> Damage = FromAllSlots(GetDamage);
    const uint32_t NextRandom = Get_Random_Seed();

    ReverseTheModule();
    const FUnitId First = OldGameBridge::ToUnitId(0);
    Heal();
    EXPECT_EQ(FromAllSlots(GetDamage), Damage);
    EXPECT_EQ(Get_Random_Seed(), NextRandom);
    EXPECT_EQ(OldGameBridge::ToUnitId(0), First);
}


TEST(FOldGameUnits, StandStillWhileTimeStops)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    for(int Slot = 0; Slot < _units; Slot++)
    {
        if(_UNITS[Slot].Hero_Slot == ST_UNDEFINED)
        {
            _UNITS[Slot].type = ToIndex(EUnitType::HighManBowmen);      // no monsters, they learn nothing
        }
        _UNITS[Slot].Damage = 1;
        _UNITS[Slot].XP = 0;
    }
    g_timestop_player_num = Computer + 1;
    const std::vector<int> IsMoving = FromAllSlots([](const s_UNIT & Unit) { return (Unit.owner_idx == Computer) ? 1 : 0; });
    OldGameBridge::TrainUnits();
    EXPECT_EQ(FromAllSlots(GetExperience), IsMoving);

    // Often enough for each roll to succeed once
    for(int Turn = 0; Turn < 100; Turn++)
    {
        OldGameBridge::HealUnits();
    }
    EXPECT_EQ(FromAllSlots([](const s_UNIT & Unit) { return 1 - Unit.Damage; }), IsMoving);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, HealWithTheHelpOfTownsAndEnchantments)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    s_UNIT & PersonsHero = _UNITS[_units - 2];
    PersonsHero.XP = 0;         // no new level, which would open a window
    PersonsHero.wx = 10;        // out of the town, he is a healer
    PersonsHero.wy = 12;
    const s_CITY * Town = std::find_if(_CITIES, _CITIES + _cities, [](const s_CITY & City) { return City.owner_idx == Person; });
    ASSERT_NE(Town, _CITIES + _cities);
    ASSERT_LE(Town->bldg_status[ToIndex(EBuilding::AnimistsGuild)], bs_Replaced);

    // One hit in twenty, or in ten
    const EUnitType Type = FindTypeWithHits(20, 25);
    const int16_t Outside = AddUnit(Person, Type);
    const int16_t InTown = AddUnit(Person, Type);
    _UNITS[InTown].wx = Town->wx;
    _UNITS[InTown].wy = Town->wy;
    _UNITS[InTown].wp = Town->wp;
    _UNITS[Outside].Damage = 10;
    _UNITS[InTown].Damage = 10;
    OldGameBridge::HealUnits();
    EXPECT_EQ(_UNITS[Outside].Damage, 9);
    EXPECT_EQ(_UNITS[InTown].Damage, 8);

    // It has twenty with Charm of Life, so it heals every time.
    const int16_t Charmed = AddUnit(Person, FindTypeWithHits(16, 20));
    _players[Person].Globals[ToIndex(EOverlandEnchantment::CharmOfLife)] = 1;
    for(int Damage = 15; Damage > 0; Damage--)
    {
        _UNITS[Charmed].Damage = static_cast<int8_t>(Damage);
        OldGameBridge::HealUnits();
        EXPECT_EQ(_UNITS[Charmed].Damage, Damage - 1);
    }

    // Herb Mastery is in the training.
    const int16_t Other = AddUnit(Computer, Type);
    _players[Person].Globals[ToIndex(EOverlandEnchantment::HerbMastery)] = 1;
    _UNITS[Outside].Damage = 10;
    _UNITS[Other].Damage = 10;
    OldGameBridge::TrainUnits();
    EXPECT_EQ(_UNITS[Outside].Damage, 0);
    EXPECT_EQ(_UNITS[Other].Damage, 10);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, ResistStasis)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    // The roll is from 1 to 10, against the resistance minus 5.
    const int16_t Medium = AddUnit(Computer, FindTypeWithResistance(8, 10));
    const int16_t Weak = AddUnit(Person, FindTypeWithResistance(1, 5));
    const int16_t Strong = AddUnit(Person, FindTypeWithResistance(15, 100));
    const int16_t PersonsHero = static_cast<int16_t>(Medium - 2);
    const int16_t New = AddUnit(Person, EUnitType::HighManBowmen);
    const int Needed = _unit_type_table[_UNITS[Medium].type].Resist - 5;
    std::array<int, 2> Results = {};
    for(uint32_t Start = 4711; Start < 20 * 4711; Start += 4711)
    {
        Set_Random_Seed(Start);
        const bool bResists = Random(10) <= Needed;
        Random(10);
        Random(10);
        const uint32_t NextRandom = Get_Random_Seed();
        Results[bResists ? 1u : 0u]++;

        for(const int16_t Slot : {Weak, Medium, Strong})
        {
            _UNITS[Slot].mutations = static_cast<int8_t>(C_STASISLINGER | CC_ARMOR);
        }
        _UNITS[New].mutations = C_STASISINIT;
        _UNITS[PersonsHero].XP = 0;         // never a new level, which would open a window
        ReverseTheModule();
        Set_Random_Seed(Start);
        OldGameBridge::TrainUnits();
        SCOPED_TRACE("seed " + std::to_string(Start));
        EXPECT_EQ(GetMutations(Weak), C_STASISLINGER | CC_ARMOR);
        EXPECT_EQ(GetMutations(Medium), bResists ? CC_ARMOR : (C_STASISLINGER | CC_ARMOR));
        EXPECT_EQ(GetMutations(Strong), CC_ARMOR);
        EXPECT_EQ(GetMutations(New), C_STASISLINGER);
        EXPECT_EQ(Get_Random_Seed(), NextRandom);
    }
    EXPECT_GT(Results[0], 0);
    EXPECT_GT(Results[1], 0);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


// The one of a person is in LevelWindowTest.cpp.
TEST(FOldGameUnits, OpenNoWindowForAHeroOfAnotherPlayer)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const int16_t Hero = static_cast<int16_t>(_units - 1);
    ASSERT_EQ(_UNITS[Hero].owner_idx, Computer);
    _UNITS[Hero].XP = 19;
    _UNITS[Hero].Level = 0;
    _UNITS[Hero - 1].Level = UNIT_LEVEL_MAX;        // no new level for the one of the person
    const std::vector<FInput> Clicks(5, FInput{0, 160, 100});
    EXPECT_EQ(FOldGame::UseWindows([] { OldGameBridge::TrainUnits(); }, Clicks), "");
    EXPECT_EQ(_UNITS[Hero].Level, 1);
    EXPECT_EQ(_UNITS[Hero].XP, 20);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, GetNewMoves)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const int16_t Waiting = AddUnit(Person, EUnitType::HighManBowmen);
    const int16_t OnPatrol = AddUnitWith(EUnitType::HighManBowmen, UE_ENDURANCE);
    const int16_t Ship = AddUnit(Person, EUnitType::Trireme);
    _players[Person].Globals[ToIndex(EOverlandEnchantment::WindMastery)] = 1;
    _UNITS[Waiting].Status = us_Wait;
    _UNITS[OnPatrol].Status = us_Patrol;
    _UNITS[OnPatrol].Finished = ST_FALSE;
    OldGameBridge::RefreshUnitMoves();
    const int BaseMoves = _unit_type_table[ToIndex(EUnitType::HighManBowmen)].moves2_base;
    EXPECT_EQ(_UNITS[Waiting].Status, us_Ready);
    EXPECT_EQ(_UNITS[Waiting].Finished, ST_FALSE);
    EXPECT_EQ(_UNITS[Waiting].moves2, BaseMoves);
    EXPECT_EQ(_UNITS[OnPatrol].Status, us_Patrol);
    EXPECT_EQ(_UNITS[OnPatrol].Finished, ST_TRUE);
    EXPECT_EQ(_UNITS[OnPatrol].moves2_max, BaseMoves + 2);
    EXPECT_EQ(_UNITS[OnPatrol].moves2, BaseMoves + 2);
    EXPECT_EQ(_UNITS[Ship].moves2, (_unit_type_table[ToIndex(EUnitType::Trireme)].moves2_base * 3) / 2);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


// The path the main screen shows for the stack of a person
TEST(FOldGameUnits, FindTheirWay)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());

    // From a coast three squares out to the sea, where nobody is
    int16_t CoastX = ST_UNDEFINED;
    int16_t CoastY = ST_UNDEFINED;
    const auto IsSea = [](int X, int Y) { return Square_Is_Sailable(static_cast<int16_t>(X), static_cast<int16_t>(Y), 0) != ST_FALSE; };
    for(int Y = 5; (Y < 35) && (CoastX == ST_UNDEFINED); Y++)
    {
        for(int X = 5; (X < 50) && (CoastX == ST_UNDEFINED); X++)
        {
            if(!IsSea(X, Y) && IsSea(X + 1, Y) && IsSea(X + 2, Y) && IsSea(X + 3, Y))
            {
                CoastX = static_cast<int16_t>(X);
                CoastY = static_cast<int16_t>(Y);
            }
        }
    }
    ASSERT_NE(CoastX, ST_UNDEFINED);

    const int16_t Walker = AddUnit(Person, EUnitType::HighManBowmen);
    const int16_t Other = AddUnit(Person, EUnitType::HighManBowmen);
    for(const int16_t Slot : {Walker, Other})
    {
        _UNITS[Slot].wx = static_cast<int8_t>(CoastX);
        _UNITS[Slot].wy = static_cast<int8_t>(CoastY);
        _UNITS[Slot].dst_wx = static_cast<int8_t>(CoastX + 3);
        _UNITS[Slot].dst_wy = static_cast<int8_t>(CoastY);
        _UNITS[Slot].Status = us_GOTO;
    }
    _map_plane = 0;
    _unit_stack_count = 2;
    _unit_stack[0] = {Walker, ST_TRUE};
    _unit_stack[1] = {Other, ST_TRUE};
    const auto FindPathLength = [Walker]()
    {
        _active_stack_has_path = ST_FALSE;
        _active_stack_path_length = 0;
        Set_Active_Stack_Movement_Path(Walker);
        return (_active_stack_has_path == ST_TRUE) ? _active_stack_path_length : int16_t{0};
    };
    EXPECT_EQ(FindPathLength(), 0);
    _UNITS[Walker].enchantments = UE_FLIGHT;
    EXPECT_EQ(FindPathLength(), 0);
    _UNITS[Other].enchantments = UE_WIND_WALKING;
    EXPECT_EQ(FindPathLength(), 3);
}


// Casting Plane Shift where nobody is
TEST(FOldGameUnits, NobodyCanShiftToTheSea)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    for(int16_t X = 5; X < 55; X++)
    {
        if((Square_Is_Sailable(X, 20, 1) != ST_FALSE) && OldGameBridge::GetSession().GetUnits().GetAt({{X, 20}, EPlane::Arcanus}).empty()
            && OldGameBridge::GetSession().GetUnits().GetAt({{X, 20}, EPlane::Myrror}).empty())
        {
            EXPECT_EQ(Cast_Plane_Shift_Check(X, 20, 0), 0);
            return;
        }
    }
    FAIL() << "no sea";
}


TEST(FOldGameUnits, CostTheirWizard)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    using namespace OldGameBridge;
    _players[Person].fame = 0;
    const int Gold = GetArmyGoldUpkeep(Person);
    const int Mana = GetArmyManaUpkeep(Person);
    const int Food = GetArmyFoodUpkeep(Person);
    ASSERT_GT(Gold, 0);

    const int16_t Bowmen = AddUnit(Person, EUnitType::HighManBowmen);
    const int NewGold = Gold + GetUnitGoldUpkeep(Bowmen);
    EXPECT_GT(NewGold, Gold);
    EXPECT_EQ(GetArmyGoldUpkeep(Person), NewGold);
    EXPECT_EQ(GetArmyFoodUpkeep(Person), Food + 1);
    const int16_t Phantoms = AddUnit(Person, EUnitType::PhantomWarriors);
    EXPECT_EQ(GetArmyGoldUpkeep(Person), NewGold);
    EXPECT_EQ(GetArmyManaUpkeep(Person), Mana + GetUnitManaUpkeep(Bowmen) + GetUnitManaUpkeep(Phantoms));
    EXPECT_EQ(GetArmyFoodUpkeep(Person), Food + 1);

    _players[Person].fame = 1;
    EXPECT_EQ(GetFame(Person), 1);
    EXPECT_EQ(GetArmyGoldUpkeep(Person), NewGold - 1);
    EXPECT_EQ(GetArmyGoldUpkeepBeforeFame(Person), NewGold);
    _players[Person].Globals[ToIndex(EOverlandEnchantment::JustCause)] = 1;
    EXPECT_EQ(GetFame(Person), 11);
    EXPECT_EQ(GetArmyGoldUpkeep(Person), std::max(NewGold - 11, 0));
    _players[Person].fame = static_cast<uint16_t>(NewGold + 5);
    EXPECT_EQ(GetArmyGoldUpkeep(Person), 0);

    // Below 0 after a big loss, and then it costs more.
    _players[Person].fame = 65000;
    EXPECT_EQ(GetFame(Person), 65010 - 65536);
    EXPECT_EQ(GetArmyGoldUpkeep(Person), NewGold + 526);

    // The neutral player is no wizard.
    EXPECT_EQ(GetFame(NEUTRAL_PLAYER_IDX), 0);
    EXPECT_GT(GetArmyFoodUpkeep(NEUTRAL_PLAYER_IDX), 0);
    EXPECT_EQ(GetArmyGoldUpkeep(NEUTRAL_PLAYER_IDX), GetArmyGoldUpkeepBeforeFame(NEUTRAL_PLAYER_IDX));
}


TEST(FOldGameUnits, OfferThemselvesToThePerson)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    uint32_t GameSeed = 0;
    FMercenaryOffer Offer;
    ASSERT_NO_FATAL_FAILURE(StartWithOffer(Person, GameSeed, Offer));
    EXPECT_GE(Offer.Count, 1);
    EXPECT_GT(Offer.Cost, 1);
    const uint32_t SeedAfterwards = Get_Random_Seed();

    // The last gold is enough, also before turn 50.
    _turn = 49;
    _players[Person].gold_reserve = Offer.Cost;
    EXPECT_EQ(RollOffer(Person, GameSeed), Offer);
    _players[Person].gold_reserve = Offer.Cost - 1;
    EXPECT_EQ(RollOffer(Person, GameSeed), std::nullopt);
    EXPECT_EQ(Get_Random_Seed(), SeedAfterwards);

    // Half the price only helps those who could have paid all of it.
    _players[Person].charismatic = 1;
    EXPECT_EQ(RollOffer(Person, GameSeed), std::nullopt);
    _players[Person].gold_reserve = Offer.Cost;
    FMercenaryOffer HalfPrice = Offer;
    HalfPrice.Cost /= 2;
    EXPECT_EQ(RollOffer(Person, GameSeed), HalfPrice);

    _turn = 30;
    EXPECT_EQ(RollOffer(Person, GameSeed), HalfPrice);
    _turn = 29;
    EXPECT_EQ(RollOffer(Person, GameSeed), std::nullopt);

    // With fame come three of the best.
    _turn = 100;
    _players[Person].gold_reserve = 30000;
    _players[Person].fame = 90;
    const std::optional<FMercenaryOffer> ForTheFamous = RollOffer(Person, GameSeed);
    ASSERT_TRUE(ForTheFamous.has_value());
    EXPECT_EQ(ForTheFamous->Type, Offer.Type);
    EXPECT_EQ(ForTheFamous->Level, 3);
    EXPECT_EQ(ForTheFamous->Count, 3);
}


TEST(FOldGameUnits, OfferThemselvesToAComputerPlayer)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    uint32_t GameSeed = 0;
    FMercenaryOffer Offer;
    ASSERT_NO_FATAL_FAILURE(StartWithOffer(Computer, GameSeed, Offer));

    // It wants twice the cost, and none before turn 50.
    _players[Computer].gold_reserve = 2 * Offer.Cost;
    _turn = 50;
    EXPECT_EQ(FindAcceptedOffer(Computer, GameSeed), Offer);
    _turn = 49;
    EXPECT_EQ(FindAcceptedOffer(Computer, GameSeed), std::nullopt);
    _turn = 50;
    _players[Computer].gold_reserve = 2 * Offer.Cost - 1;
    EXPECT_EQ(FindAcceptedOffer(Computer, GameSeed), std::nullopt);

    // Twice what it really costs
    _players[Computer].charismatic = 1;
    _players[Computer].gold_reserve = Offer.Cost;
    FMercenaryOffer HalfPrice = Offer;
    HalfPrice.Cost /= 2;
    EXPECT_EQ(FindAcceptedOffer(Computer, GameSeed), HalfPrice);
    _players[Computer].gold_reserve = Offer.Cost - 1;
    EXPECT_EQ(FindAcceptedOffer(Computer, GameSeed), std::nullopt);
}


TEST(FOldGameUnits, OfferThemselvesWhereTheWizardHasAPlace)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    _turn = 100;
    _players[Person].gold_reserve = 30000;
    for(int Slot = 0; Slot < _units; Slot++)
    {
        if(_UNITS[Slot].owner_idx == Person)
        {
            _UNITS[Slot].owner_idx = Computer;
        }
    }
    int Towns[NUM_PLANES] = {ST_UNDEFINED, ST_UNDEFINED};
    for(int City = 0; City < _cities; City++)
    {
        _CITIES[City].owner_idx = NEUTRAL_PLAYER_IDX;
        Towns[_CITIES[City].wp] = City;
    }
    ASSERT_NE(Towns[ARCANUS_PLANE], ST_UNDEFINED);
    ASSERT_NE(Towns[MYRROR_PLANE], ST_UNDEFINED);
    using FPlanes = std::array<bool, NUM_PLANES>;
    EXPECT_EQ(FindPlanesOfOffers(Person), (FPlanes{false, false}));

    _CITIES[Towns[ARCANUS_PLANE]].owner_idx = Person;
    EXPECT_EQ(FindPlanesOfOffers(Person), (FPlanes{true, false}));
    _CITIES[Towns[MYRROR_PLANE]].owner_idx = Person;
    EXPECT_EQ(FindPlanesOfOffers(Person), (FPlanes{true, true}));
    _CITIES[Towns[ARCANUS_PLANE]].owner_idx = Computer;
    EXPECT_EQ(FindPlanesOfOffers(Person), (FPlanes{false, true}));
    _CITIES[Towns[MYRROR_PLANE]].owner_idx = Computer;

    // A tower is on both planes.
    _TOWERS[NUM_TOWERS - 1].owner_idx = Person;
    EXPECT_EQ(FindPlanesOfOffers(Person), (FPlanes{true, true}));
    _TOWERS[NUM_TOWERS - 1].owner_idx = Computer;
    EXPECT_EQ(FindPlanesOfOffers(Person), (FPlanes{false, false}));

    // One unit is enough.
    const int16_t Slot = AddUnit(Person, EUnitType::HighManBowmen);
    EXPECT_EQ(FindPlanesOfOffers(Person), (FPlanes{true, false}));
    _UNITS[Slot].wp = MYRROR_PLANE;
    EXPECT_EQ(FindPlanesOfOffers(Person), (FPlanes{false, true}));
}


// The original compares the first cost with what was in memory. This has a sequence of its own.
TEST(FOldGameUnits, OfferThemselvesDependingOnWhatWasInMemory)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    uint32_t GameSeed = 0;
    FMercenaryOffer Offer;
    ASSERT_NO_FATAL_FAILURE(StartWithOffer(Person, GameSeed, Offer));
    EXPECT_EQ(RollOffer(Person, GameSeed, false), std::nullopt);

    const auto UsesOneNumber = [GameSeed](int16_t Player, bool bIsHarmless)
    {
        Set_Stack_Garbage_Seed(FindGarbageSeed(bIsHarmless));
        static_cast<void>(Stack_Garbage());
        const uint32_t Expected = Get_Stack_Garbage_Seed();
        static_cast<void>(RollOffer(Player, GameSeed, bIsHarmless));
        return Get_Stack_Garbage_Seed() == Expected;
    };
    for(const int Turn : {10, 100})
    {
        _turn = static_cast<int16_t>(Turn);
        for(const int16_t Player : {Person, Computer})
        {
            for(const int Gold : {0, 30000})
            {
                _players[Player].gold_reserve = Gold;
                EXPECT_TRUE(UsesOneNumber(Player, true)) << Turn << " " << Player << " " << Gold;
                EXPECT_TRUE(UsesOneNumber(Player, false)) << Turn << " " << Player << " " << Gold;
            }
        }
    }
}


TEST(FOldGameUnits, GetAChaosMutationAlsoInABattle)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    const int16_t OnMap = AddUnit(Person, EUnitType::HighManSpearmen);
    const int16_t InBattle = AddUnit(Person, EUnitType::HighManSpearmen);
    _UNITS[InBattle].wp = BattlePlane;
    const size_t CountBefore = CountInModule();
    constexpr std::array ChaosMutations = {CC_FLIGHT, CC_ARMOR, CC_BREATH};
    std::array<bool, 3> bWasThere = {};
    for(uint32_t GameSeed = 1; GameSeed <= 20; GameSeed++)
    {
        Set_Random_Seed(GameSeed);
        const size_t Rolled = static_cast<size_t>(Random(3) - 1);
        const uint32_t SeedAfterwards = Get_Random_Seed();
        const uint8_t Expected = static_cast<uint8_t>(wq_Adamantium | UM_UNDEAD | ChaosMutations[Rolled]);
        bWasThere[Rolled] = true;
        for(const int16_t Slot : {OnMap, InBattle})
        {
            _UNITS[Slot].mutations = static_cast<int8_t>(wq_Adamantium | UM_UNDEAD);
            _UNITS[Slot].Damage = 3;
            Set_Random_Seed(GameSeed);
            OldGameBridge::ApplyChaosChannels(Slot);
            EXPECT_EQ(GetMutations(Slot), Expected);
            EXPECT_EQ(_UNITS[Slot].Damage, 3);
            EXPECT_EQ(Get_Random_Seed(), SeedAfterwards);
        }
        const FUnit * Unit = FindInModule(OldGameBridge::ToUnitId(OnMap));
        ASSERT_NE(Unit, nullptr);
        EXPECT_EQ(Unit->Weapons, wq_Adamantium);
        EXPECT_EQ(Unit->Mutations, UM_UNDEAD | ChaosMutations[Rolled]);
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    }
    EXPECT_EQ(bWasThere, (std::array<bool, 3>{true, true, true}));
    EXPECT_EQ(_UNITS[InBattle].wp, BattlePlane);
    EXPECT_EQ(CountInModule(), CountBefore);
}


TEST(FOldGameUnits, AreCreatedInEveryWay)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    TakePowersFrom(Person);
    _players[Person].warlord = 1;       // counts only for some of them
    _players[Person].alchemy = 1;
    constexpr EUnitType Type = EUnitType::HighManSpearmen;
    struct FExpected
    {
        int Plane = 0;
        int Level = 0;
        int Experience = 0;
        int Weapons = wq_Normal;
    };
    const auto Check = [](const FExpected & Expected, auto Create)
    {
        // Something from an earlier unit
        std::memset(static_cast<void *>(&_UNITS[_units]), 0x55, sizeof(s_UNIT));
        _UNITS[_units].Rd_From_X.Refresh(12);
        _UNITS[_units].Rd_From_Y.Refresh(13);
        const int Slot = _units;
        const size_t CountBefore = CountInModule();
        ASSERT_TRUE(Create());
        ASSERT_EQ(_units, Slot + 1);

        const s_UNIT & Unit = _UNITS[Slot];
        const s_UNIT_TYPE & Info = _unit_type_table[ToIndex(Type)];
        EXPECT_EQ(Unit.type, ToIndex(Type));
        EXPECT_EQ(Unit.owner_idx, Person);
        EXPECT_EQ(Unit.wx, 10);
        EXPECT_EQ(Unit.wy, 11);
        EXPECT_EQ(Unit.wp, Expected.Plane);
        EXPECT_EQ(Unit.moves2_max, Info.moves2_base);
        EXPECT_EQ(Unit.Sight_Range, Info.Sight);
        EXPECT_EQ(Unit.moves2, 0);
        EXPECT_EQ(Unit.Finished, ST_TRUE);
        EXPECT_EQ(Unit.Level, Expected.Level);
        EXPECT_EQ(Unit.XP, Expected.Experience);
        EXPECT_EQ(GetMutations(Slot), Expected.Weapons);
        EXPECT_EQ(Unit.Hero_Slot, ST_UNDEFINED);
        EXPECT_EQ(Unit.in_tower, ST_FALSE);
        EXPECT_EQ(Unit.Status, us_Ready);
        EXPECT_EQ(Unit.dst_wx, 0);
        EXPECT_EQ(Unit.dst_wy, 0);
        EXPECT_EQ(Unit.Damage, 0);
        EXPECT_EQ(Unit.enchantments, 0U);
        EXPECT_EQ(Unit.Move_Failed, ST_FALSE);
        EXPECT_EQ(Unit.Draw_Priority, 0);
        EXPECT_EQ(Unit.Rd_Constr_Left, ST_UNDEFINED);
        EXPECT_EQ(Unit.Rd_From_X, 12);
        EXPECT_EQ(Unit.Rd_From_Y, 13);

        const bool bIsOnMap = Expected.Plane != BattlePlane;
        EXPECT_EQ(CountInModule(), CountBefore + (bIsOnMap ? 1 : 0));
        EXPECT_EQ(OldGameBridge::ToUnitId(Slot).IsValid(), bIsOnMap);
        EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    };
    Check({}, [] { return OldGameBridge::CreateUnit(Type, Person, 10, 11, 0); });
    Check({MYRROR_PLANE, UL_VETERAN + 1, 60}, [] { return OldGameBridge::CreateUnit(Type, Person, 10, 11, MYRROR_PLANE, 60); });
    Check({}, [] { return OldGameBridge::CreateUnitWithoutLimit(Type, Person, 10, 11, 0); });
    Check({BattlePlane}, [] { return OldGameBridge::CreateUnitWithoutLimit(Type, Person, 10, 11, BattlePlane); });
    Check({0, 1, 0, wq_Magic}, [] { return CreateFromTown(Person, {{10, 11}, EPlane::Arcanus}, 0, wq_Normal); });
    Check({0, UL_REGULAR + 1, 20, wq_Mithril}, [] { return CreateFromTown(Person, {{10, 11}, EPlane::Arcanus}, 20, wq_Mithril); });
}


TEST(FOldGameUnits, ThereIsALimitForSlots)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    // A unit from a town would use random numbers.
    for(const int16_t Player : {Person, Computer})
    {
        _players[Player].Globals[ToIndex(EOverlandEnchantment::ChaosSurge)] = 1;
    }
    const auto CanCreate = [](int16_t Player)
    {
        const bool bCan = OldGameBridge::HasRoomForUnit(Player);
        for(const bool bIsFromTown : {false, true})
        {
            const int CountBefore = _units;
            const size_t CountInModuleBefore = CountInModule();
            const auto SlotBefore = LookBehindTheLastUnit();
            const uint32_t SeedBefore = Get_Random_Seed();
            const bool bIsCreated = bIsFromTown ? CreateFromTown(Player, {{10, 11}, EPlane::Arcanus}, 20, wq_Magic)
                                                : OldGameBridge::CreateUnit(EUnitType::HighManSpearmen, Player, 10, 11, 0, 20);
            EXPECT_EQ(bIsCreated, bCan);
            if(bIsCreated)
            {
                EXPECT_EQ(_units, CountBefore + 1);
                OldGameBridge::DropLastUnitSlot();
            }
            else
            {
                EXPECT_EQ(LookBehindTheLastUnit(), SlotBefore);
                EXPECT_EQ(Get_Random_Seed(), SeedBefore);
            }
            EXPECT_EQ(_units, CountBefore);
            EXPECT_EQ(CountInModule(), CountInModuleBefore);
        }
        return bCan;
    };
    ASSERT_NO_FATAL_FAILURE(FillSlots(950));
    EXPECT_TRUE(CanCreate(Computer));
    EXPECT_TRUE(CanCreate(NEUTRAL_PLAYER_IDX));
    ASSERT_NO_FATAL_FAILURE(FillSlots(951));
    EXPECT_FALSE(CanCreate(Computer));
    EXPECT_FALSE(CanCreate(NEUTRAL_PLAYER_IDX));
    EXPECT_TRUE(CanCreate(Person));
    ASSERT_NO_FATAL_FAILURE(FillSlots(980));
    EXPECT_TRUE(CanCreate(Person));
    ASSERT_NO_FATAL_FAILURE(FillSlots(981));
    EXPECT_FALSE(CanCreate(Person));

    // Guards and what is summoned in a battle come until the table is full.
    ASSERT_NO_FATAL_FAILURE(FillSlots(MAX_UNIT_COUNT));
    const auto SlotBefore = LookBehindTheLastUnit();
    const size_t CountBefore = CountInModule();
    EXPECT_FALSE(CanCreate(Person));
    EXPECT_FALSE(OldGameBridge::CreateUnitWithoutLimit(EUnitType::Sprites, Computer, 1, 1, 0));
    EXPECT_FALSE(OldGameBridge::CreateUnitWithoutLimit(EUnitType::Sprites, Computer, 0, 0, BattlePlane));
    EXPECT_EQ(_units, MAX_UNIT_COUNT);
    EXPECT_EQ(LookBehindTheLastUnit(), SlotBefore);
    EXPECT_EQ(CountInModule(), CountBefore);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, LearnInTheBuildingsOfTheirTown)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    TakePowersFrom(Computer);
    const int16_t Index = FindTown(Computer);
    s_CITY & Town = _CITIES[Index];
    const auto Finish = [&](int FightersGuild, int WarCollege, bool bHasAltar)
    {
        Town.bldg_status[ToIndex(EBuilding::FightersGuild)] = static_cast<int8_t>(FightersGuild);
        Town.bldg_status[ToIndex(EBuilding::WarCollege)] = static_cast<int8_t>(WarCollege);
        Town.enchantments[ToIndex(ECityEnchantment::AltarOfBattle)] = bHasAltar ? 1 : 0;
        const std::optional<FUnit> Unit = FinishInTown(Index, EUnitType::HighManSpearmen);
        EXPECT_TRUE(Unit.has_value());
        const FUnit Finished = Unit.value_or(FUnit());
        EXPECT_EQ(Finished.Owner, OldGameBridge::ToWizardId(Computer));
        EXPECT_EQ(Finished.Type, EUnitType::HighManSpearmen);
        EXPECT_EQ(Finished.Position, OldGameBridge::MakePosition(Town.wx, Town.wy, Town.wp));
        OldGameBridge::DropLastUnitSlot();      // or the town is full soon
        return std::pair(Finished.Experience, Finished.Level);
    };
    EXPECT_EQ(Finish(bs_NotBuilt, bs_NotBuilt, false), std::pair(0, 0));
    EXPECT_EQ(Finish(bs_Removed, bs_Removed, false), std::pair(0, 0));
    EXPECT_EQ(Finish(bs_Built, bs_NotBuilt, false), std::pair(20, int{UL_REGULAR}));
    EXPECT_EQ(Finish(bs_Replaced, bs_NotBuilt, false), std::pair(20, int{UL_REGULAR}));
    EXPECT_EQ(Finish(bs_NotBuilt, bs_Built, false), std::pair(60, int{UL_VETERAN}));
    EXPECT_EQ(Finish(bs_Built, bs_Replaced, false), std::pair(60, int{UL_VETERAN}));
    EXPECT_EQ(Finish(bs_NotBuilt, bs_NotBuilt, true), std::pair(120, int{UL_ELITE}));
    EXPECT_EQ(Finish(bs_Built, bs_Built, true), std::pair(120, int{UL_ELITE}));
}


TEST(FOldGameUnits, GetTheWeaponsOfTheirTown)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    TakePowersFrom(Computer);
    const int16_t Index = FindTown(Computer);
    s_CITY & Town = _CITIES[Index];
    std::fill(_map_square_terrain_specials, _map_square_terrain_specials + (NUM_PLANES * WORLD_SIZE), uint8_t{TS_NONE});
    const auto Finish = [&](int AlchemistsGuild, uint8_t Mineral)
    {
        Town.bldg_status[ToIndex(EBuilding::AlchemistsGuild)] = static_cast<int8_t>(AlchemistsGuild);
        _map_square_terrain_specials[(Town.wp * WORLD_SIZE) + (Town.wy * WORLD_WIDTH) + Town.wx] = Mineral;
        const FUnit Finished = FinishInTown(Index, EUnitType::HighManSpearmen).value_or(FUnit());
        OldGameBridge::DropLastUnitSlot();
        EXPECT_EQ(Finished.Mutations, 0);
        return Finished.Weapons;
    };
    EXPECT_EQ(Finish(bs_NotBuilt, TS_ADAMANTIUM), wq_Normal);
    EXPECT_EQ(Finish(bs_Built, TS_NONE), wq_Magic);
    EXPECT_EQ(Finish(bs_Built, TS_MITHRIL), wq_Mithril);
    EXPECT_EQ(Finish(bs_Built, TS_ADAMANTIUM), wq_Adamantium);
    _players[Computer].alchemy = 1;
    EXPECT_EQ(Finish(bs_NotBuilt, TS_NONE), wq_Magic);
    EXPECT_EQ(Finish(bs_Built, TS_MITHRIL), wq_Mithril);
}


TEST(FOldGameUnits, SettlersLeaveTheirTown)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    TakePowersFrom(Computer);
    const int16_t Index = FindTown(Computer);
    ASSERT_LT(Index, _cities - 1);
    s_CITY & Town = _CITIES[Index];
    Town.population = 3;
    EXPECT_TRUE(FinishInTown(Index, EUnitType::HighManSpearmen).has_value());
    EXPECT_EQ(Town.population, 3);
    EXPECT_TRUE(FinishInTown(Index, EUnitType::HighManSettlers).has_value());
    EXPECT_EQ(Town.population, 2);

    // Without room nobody leaves.
    const int SlotCount = _units;
    ASSERT_NO_FATAL_FAILURE(FillSlots(951));
    EXPECT_FALSE(FinishInTown(Index, EUnitType::HighManSettlers).has_value());
    EXPECT_EQ(Town.population, 2);
    while(_units > SlotCount)
    {
        OldGameBridge::DropLastUnitSlot();
    }

    // The last one empties the town, and the next town moves to its index. The unit is still one of the old town.
    Town.population = 1;
    Town.bldg_status[ToIndex(EBuilding::WarCollege)] = bs_Built;
    Town.bldg_status[ToIndex(EBuilding::AlchemistsGuild)] = bs_Built;
    std::fill(_map_square_terrain_specials, _map_square_terrain_specials + (NUM_PLANES * WORLD_SIZE), uint8_t{TS_MITHRIL});
    const s_CITY Emptied = Town;
    s_CITY & Next = _CITIES[Index + 1];
    Next.owner_idx = Person;
    Next.bldg_status[ToIndex(EBuilding::WarCollege)] = bs_NotBuilt;
    Next.bldg_status[ToIndex(EBuilding::AlchemistsGuild)] = bs_NotBuilt;
    const FMapPosition NextPosition = OldGameBridge::MakePosition(Next.wx, Next.wy, Next.wp);
    const int CityCount = _cities;
    const std::optional<FUnit> Settlers = FinishInTown(Index, EUnitType::HighManSettlers);
    EXPECT_EQ(_cities, CityCount - 1);
    EXPECT_EQ(OldGameBridge::MakePosition(Town.wx, Town.wy, Town.wp), NextPosition);
    ASSERT_TRUE(Settlers.has_value());
    EXPECT_EQ(Settlers->Type, EUnitType::HighManSettlers);
    EXPECT_EQ(Settlers->Owner, OldGameBridge::ToWizardId(Computer));
    EXPECT_EQ(Settlers->Position, OldGameBridge::MakePosition(Emptied.wx, Emptied.wy, Emptied.wp));
    EXPECT_EQ(Settlers->Experience, 60);
    EXPECT_EQ(Settlers->Weapons, wq_Mithril);
}


// The original looks for a fortress only in towns that belong to nobody.
TEST(FOldGameUnits, TheLastSettlersStayWithAFortress)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    const int CityCount = _cities;
    for(const int16_t Player : {Computer, Person})
    {
        const s_FORTRESS & Fortress = _FORTRESSES[Player];
        const int16_t Index = static_cast<int16_t>(std::find_if(_CITIES, _CITIES + _cities, [&Fortress](const s_CITY & City)
            { return (City.wx == Fortress.wx) && (City.wy == Fortress.wy) && (City.wp == Fortress.wp); }) - _CITIES);
        ASSERT_LT(Index, _cities);
        s_CITY & Town = _CITIES[Index];
        Town.owner_idx = NEUTRAL_PLAYER_IDX;
        Town.population = 1;
        EXPECT_FALSE(FinishInTown(Index, EUnitType::HighManSettlers).has_value());
        EXPECT_EQ(Town.population, 1);
        EXPECT_EQ(Town.Pop_10s, 3);
        EXPECT_EQ(_cities, CityCount);
    }
}


// Nobody else has to leave, also not where the last unit of all stands with too many others.
TEST(FOldGameUnits, OneTooManyIsLostAndOnlyThePersonIsTold)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    struct FCase
    {
        int16_t Player = 0;
        int UnitCount = 0;
        bool bIsCreated = false;
        bool bIsTold = false;
    };
    for(const FCase & Case : {FCase{Computer, 951, false, false}, FCase{Person, 951, true, false}, FCase{Person, 980, true, false},
        FCase{Person, 981, false, true}, FCase{Computer, 998, false, false}, FCase{Person, 998, false, true}, FCase{Computer, 999, false, false},
        FCase{Person, 999, false, true}})
    {
        SCOPED_TRACE(Case.UnitCount);
        const int16_t Index = FindTown(Case.Player);
        ASSERT_NO_FATAL_FAILURE(FillSlots(Case.UnitCount));
        const size_t CountBefore = CountInModule();
        bool bIsCreated = false;
        const std::string Pictures = FOldGame::UseWindows(
            [&] { bIsCreated = FinishInTown(Index, EUnitType::HighManSpearmen).has_value(); }, {});
        EXPECT_EQ(bIsCreated, Case.bIsCreated);
        EXPECT_EQ(!Pictures.empty(), Case.bIsTold);
        EXPECT_EQ(CountInModule(), CountBefore + (bIsCreated ? 1U : 0U));
        EXPECT_EQ(_CITIES[Index].Prod_Accu, 0);
        if(bIsCreated)
        {
            OldGameBridge::DropLastUnitSlot();
        }
    }
}


TEST(FOldGameUnits, AreCreatedWithAChaosMutation)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    const s_CITY * const Town = std::find_if(_CITIES, _CITIES + _cities, [](const s_CITY & City) { return City.owner_idx == Person; });
    ASSERT_NE(Town, _CITIES + _cities);
    _players[Person].alchemy = 1;       // gives magic weapons, which have to stay
    const auto CreateInTown = [Town]
    {
        EXPECT_TRUE(CreateFromTown(Person, OldGameBridge::MakePosition(Town->wx, Town->wy, Town->wp), 0, wq_Normal));
        return _units - 1;
    };
    EXPECT_EQ(GetMutations(CreateInTown()), wq_Magic);

    _players[Person].Globals[ToIndex(EOverlandEnchantment::ChaosSurge)] = 1;
    const int Slot = CreateInTown();
    EXPECT_NE(GetMutations(Slot) & AnyChaosMutation, 0);
    EXPECT_EQ(GetMutations(Slot) & ~AnyChaosMutation, wq_Magic);
    const FUnit * Unit = FindInModule(OldGameBridge::ToUnitId(Slot));
    ASSERT_NE(Unit, nullptr);
    EXPECT_EQ(Unit->Mutations, GetMutations(Slot) & AnyChaosMutation);
    EXPECT_EQ(Unit->Weapons, wq_Magic);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


// As the windows for hiring do, which show a unit before there is one.
TEST(FOldGameUnits, APreviewIsDropped)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const std::vector<FSeenUnit> Before = LookAtSlots();

    const int16_t Slot = AddUnit(Person, EUnitType::HighManBowmen);
    const FUnitId Preview = OldGameBridge::ToUnitId(Slot);
    EXPECT_NE(FindInModule(Preview), nullptr);
    OldGameBridge::DropLastUnitSlot();
    EXPECT_EQ(FindInModule(Preview), nullptr);
    EXPECT_EQ(LookAtSlots(), Before);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    EXPECT_EQ(AddUnit(Person, EUnitType::HighManBowmen), Slot);
    EXPECT_NE(OldGameBridge::ToUnitId(Slot), Preview);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, AreNoticedWhenTheyDiffer)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());

    _UNITS[2].XP.Refresh(99);
    EXPECT_FALSE(OldGameBridge::AreUnitsInStep());
    OldGameBridge::TakeOverGame();
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    EXPECT_EQ(FindInModule(OldGameBridge::ToUnitId(2))->Experience, 99);

    GetGear(Person, static_cast<int16_t>(_units - 2)).name.Refresh("Somebody");
    EXPECT_FALSE(OldGameBridge::AreUnitsInStep());
    OldGameBridge::TakeOverGame();
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    _UNITS[2].owner_idx.Refresh(ST_UNDEFINED);
    EXPECT_FALSE(OldGameBridge::AreUnitsInStep());
    OldGameBridge::TakeOverGame();
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    // One that only the module has
    const FUnit Extra = *FindInModule(OldGameBridge::ToUnitId(1));
    const FUnitId Id = OldGameBridge::GetSession().GetUnits().Adopt(Extra);
    EXPECT_FALSE(OldGameBridge::AreUnitsInStep());
    OldGameBridge::GetSession().GetUnits().Forget(Id);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    // The number of units set directly, as for a new map. The next one is not the one that was in the slot.
    const FUnitId Last = OldGameBridge::ToUnitId(_units - 1);
    _units_writable--;
    EXPECT_FALSE(OldGameBridge::AreUnitsInStep());
    EXPECT_NE(OldGameBridge::ToUnitId(AddUnit(Person, EUnitType::HighManBowmen)), Last);
    OldGameBridge::TakeOverGame();
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, AreTakenOverFromASave)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const auto LookWithoutIds = []()
    {
        std::vector<FSeenUnit> Seen = LookAtSlots();
        std::for_each(Seen.begin(), Seen.end(), [](FSeenUnit & Unit) { Unit.Id = FUnitId(); });
        return Seen;
    };
    const std::vector<FSeenUnit> Before = LookWithoutIds();
    FOldGame::TakeSnapshot();

    OldGameBridge::KillUnit(3, EUnitLoss::Killed);
    Delete_Dead_Units();
    AddUnit(Person, EUnitType::HighManBowmen);
    AddUnit(Person, EUnitType::HighManBowmen);
    _UNITS[0].wx = 5;
    ASSERT_NE(LookWithoutIds(), Before);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    FOldGame::RestoreSnapshot();
    EXPECT_EQ(LookWithoutIds(), Before);
    EXPECT_EQ(CountInModule(), Before.size());
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    // A new one has an ID that nobody has.
    const std::vector<FUnitId> Ids = OldGameBridge::GetSession().GetUnits().GetAll();
    const FUnitId New = OldGameBridge::ToUnitId(AddUnit(Person, EUnitType::HighManBowmen));
    EXPECT_EQ(std::count(Ids.begin(), Ids.end(), New), 0);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());

    // Saved with a dead one, and now there is another unit in its slot
    OldGameBridge::KillUnit(3, EUnitLoss::Killed);
    FOldGame::TakeSnapshot();
    Delete_Dead_Units();
    EXPECT_TRUE(OldGameBridge::ToUnitId(3).IsValid());
    FOldGame::RestoreSnapshot();
    EXPECT_EQ(_UNITS[3].owner_idx, ST_UNDEFINED);
    EXPECT_FALSE(OldGameBridge::ToUnitId(3).IsValid());
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


// Loading puts units on plane 2 of old saves back on the map, after the module has taken over the others.
TEST(FOldGameUnits, AWrongPlaneInASaveIsCorrected)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(StartWithUnits());
    const size_t Count = CountInModule();
    const int16_t Hero = static_cast<int16_t>(_units - 1);
    const std::string Name(GetGear(Computer, Hero).name);
    _UNITS[2].wp = 2;
    _UNITS[Hero].wp = 2;
    EXPECT_EQ(CountInModule(), Count - 2);
    FOldGame::TakeSnapshot();

    FOldGame::LoadSave("SNAPSHOT.GAM", Seed);
    EXPECT_EQ(_UNITS[2].wp, 0);
    EXPECT_EQ(CountInModule(), Count);
    EXPECT_NE(FindInModule(OldGameBridge::ToUnitId(2)), nullptr);
    const FUnit * Loaded = FindInModule(OldGameBridge::ToUnitId(Hero));
    ASSERT_TRUE((Loaded != nullptr) && Loaded->Hero.has_value());
    EXPECT_EQ(Loaded->Hero->Name, Name);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, WhatStaysOfALostUnit)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    const size_t Count = CountInModule();
    for(const int16_t Player : {Person, Computer, int16_t{NEUTRAL_PLAYER_IDX}})
    {
        for(const int8_t Plane : {int8_t{1}, BattlePlane})
        {
            for(const EUnitLoss Loss : {EUnitLoss::Killed, EUnitLoss::Dismissed, EUnitLoss::Destroyed})
            {
                ASSERT_TRUE(OldGameBridge::CreateUnitWithoutLimit(EUnitType::HighManBowmen, Player, 10, 11, Plane));
                const int16_t Slot = static_cast<int16_t>(_units - 1);
                s_UNIT & Unit = _UNITS[Slot];
                Unit.XP = 500;
                Unit.Level = 5;             // with Warlord and Crusade
                Unit.Finished = ST_FALSE;
                const FUnitId Id = OldGameBridge::ToUnitId(Slot);
                EXPECT_EQ(Id.IsValid(), Plane != BattlePlane);

                OldGameBridge::KillUnit(Slot, Loss);
                EXPECT_EQ(FindInModule(Id), nullptr);
                EXPECT_FALSE(OldGameBridge::ToUnitId(Slot).IsValid());
                EXPECT_EQ(CountInModule(), Count);
                EXPECT_EQ(_units, Slot + 1);
                EXPECT_EQ(Unit.owner_idx, ST_UNDEFINED);
                EXPECT_EQ(Unit.wp, ST_UNDEFINED);
                EXPECT_EQ(Unit.Finished, ST_TRUE);
                EXPECT_EQ(Unit.Level, UL_ELITE);
                EXPECT_EQ(Unit.XP, TBL_Experience[UL_ELITE]);
                EXPECT_EQ(Unit.type, ToIndex(EUnitType::HighManBowmen));
                EXPECT_EQ(Unit.wx, 10);
                EXPECT_EQ(Unit.wy, 11);
                EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
            }
        }
    }
}


// All are worth the same, so the last slot goes, whatever the order in the module is.
TEST(FOldGameUnits, TheLastSlotHasToLeaveAFullSquare)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    _difficulty = god_Impossible;           // units of nobody cost only half
    OldGameBridge::TakeOverGame();
    constexpr EUnitType Type = EUnitType::HighManPikemen;
    const auto Add = [](int X, int Y, int Plane)
    {
        EXPECT_TRUE(OldGameBridge::CreateUnitWithoutLimit(Type, Person, X, Y, Plane));
        return static_cast<int16_t>(_units - 1);
    };
    const int16_t First = Add(7, 8, 0);
    ASSERT_GE(OldGameBridge::GetUnitGoldUpkeep(First), 2);
    // Neither of these is on the square.
    Add(8, 8, 0);
    Add(7, 9, 0);
    Add(7, 8, 1);
    const int16_t Dead = Add(7, 8, 0);
    OldGameBridge::KillUnit(Dead, EUnitLoss::Killed);
    _UNITS[Dead].wp = 0;
    while(_units < First + 13)
    {
        Add(7, 8, 0);
    }
    EXPECT_EQ(OldGameBridge::FindWeakestOfTooMany(First), ST_UNDEFINED);        // nine

    // Now it comes last in the module.
    const int16_t Moved = static_cast<int16_t>(First + 6);
    _UNITS[Moved].wp = BattlePlane;
    _UNITS[Moved].wp = 0;
    ASSERT_EQ(OldGameBridge::ToUnitId(Moved), OldGameBridge::GetSession().GetUnits().GetAll().back());
    const int16_t RecalledOne = static_cast<int16_t>(First + 7);
    _UNITS[RecalledOne].owner_idx = Recalled;                                   // it still counts, with the upkeep of its owner
    Add(20, 20, 0);
    const int16_t Last = Add(7, 8, 0);
    EXPECT_EQ(OldGameBridge::FindWeakestOfTooMany(First), Last);
    EXPECT_EQ(OldGameBridge::FindWeakestOfTooMany(Last), Last);

    _UNITS[Last].Level = 1;
    EXPECT_EQ(OldGameBridge::FindWeakestOfTooMany(First), Last - 2);
    _UNITS[RecalledOne].owner_idx = Person;             // the module hears of nothing before
    for(int Slot = First + 1; Slot < Last; Slot++)
    {
        _UNITS[Slot].Level = 1;
    }
    EXPECT_EQ(OldGameBridge::FindWeakestOfTooMany(Last), First);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}


TEST(FOldGameUnits, ANeutralUnitWithoutRoomIsDismissed)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(Seed);
    const int16_t First = _units;
    const auto CountDead = [] { return std::count_if(_UNITS, _UNITS + _units, [](const s_UNIT & Unit) { return Unit.owner_idx == ST_UNDEFINED; }); };
    for(int Index = 0; Index < 9; Index++)
    {
        ASSERT_TRUE(OldGameBridge::CreateUnitWithoutLimit(EUnitType::HighManSpearmen, NEUTRAL_PLAYER_IDX, 7, 8, 0));
    }
    Evict_Weakest_Unit(First);
    EXPECT_EQ(CountDead(), 0);
    ASSERT_TRUE(OldGameBridge::CreateUnitWithoutLimit(EUnitType::HighManSpearmen, NEUTRAL_PLAYER_IDX, 7, 8, 0));
    Evict_Weakest_Unit(First);
    EXPECT_EQ(CountDead(), 1);
    EXPECT_EQ(_UNITS[_units - 1].owner_idx, ST_UNDEFINED);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
}
