#include "LairGenerator.h"

#include <algorithm>
#include <array>
#include <cstdlib>

#include "GameDefs.h"
#include "RandomGenerator.h"
#include "UnitDefs.h"

// Budgets stay below 16,000 and counts below 60 for all settings, so int gives the same as the 16 and 8 bits of the original.

namespace
{

constexpr size_t FreeEntryCount = 3;           // for ruins, see AddRuins()
constexpr int MapMargin = 2;
constexpr int MinLairDistance = 2;

constexpr int MaxFirstGuards = MAX_STACK - 1;
constexpr int MaxGuardRolls = 200;
constexpr size_t FirstGuardType = static_cast<size_t>(ToIndex(EUnitType::MagicSpirit));   // the first fantastic unit

constexpr int MinTreasureBudget = 50;
constexpr int CoinsCost = 200;
constexpr size_t MaxItems = 3;
constexpr int MinItemBudget = 300;
constexpr int MinPrisonerBudget = 400;
constexpr int PrisonerCost = 1000;
constexpr int MaxSpellRarity = 4;
constexpr int MinSpecialBudget = 1000;
constexpr int MinDoubleSpecialBudget = 2000;
constexpr int SpecialCost = 3000;

int GetSpellCost(int Rarity)
{
    return Rarity * Rarity * 50;
}

int RoundDownToTen(int Value)
{
    return (Value / 10) * 10;
}

ELairType GetLairType(ENodeType Node)
{
    switch(Node)
    {
        case ENodeType::Nature: return ELairType::NatureNode;
        case ENodeType::Chaos: return ELairType::ChaosNode;
        default: return ELairType::SorceryNode;
    }
}

// Without the wrap around of the map, because random lairs keep away from its edges
int GetDistance(FMapSquare First, FMapSquare Second)
{
    return std::max(std::abs(First.X - Second.X), std::abs(First.Y - Second.Y));
}

} // namespace


FLairGenerator::FLairGenerator(const FUnitTypeTable & InUnitTypes, const FGameSettings & InSettings, IRandom & InRandom)
    : UnitTypes(InUnitTypes)
    , Settings(InSettings)
    , Random(InRandom)
{
}


std::vector<FLair> FLairGenerator::Generate(const FLairSites & Sites)
{
    std::vector<FLair> Lairs;
    for(const FMapSquare Tower : Sites.Towers)
    {
        Lairs.push_back(MakeTower(Tower));
    }

    // The same guards and treasure on the other plane
    std::vector<FLair> OtherSides = Lairs;
    for(FLair & OtherSide : OtherSides)
    {
        OtherSide.Position.Plane = EPlane::Myrror;
    }
    Lairs.insert(Lairs.end(), OtherSides.begin(), OtherSides.end());

    for(const FLairSites::FNodeSite & Node : Sites.Nodes)
    {
        Lairs.push_back(MakeNode(Node));
    }

    AddScatteredLairs(Lairs, Sites, EStrength::Strong, NUM_STRONG_LAIRS);
    AddScatteredLairs(Lairs, Sites, EStrength::Weak, NUM_WEAK_LAIRS);

    Lairs.resize(Lairs.size() + FreeEntryCount);
    return Lairs;
}


FLair FLairGenerator::MakeTower(FMapSquare Square)
{
    const int Budget = 650 + (50 * Random.Roll(11));
    return MakeLair(ELairType::Tower, FMapPosition{Square, EPlane::Arcanus}, Budget);
}


FLair FLairGenerator::MakeNode(const FLairSites::FNodeSite & Node)
{
    const int Budget = (Node.Power * Node.Power * (4 + Random.Roll(11)) * (Settings.MagicPower + 1)) / 2;
    return MakeLair(GetLairType(Node.Type), Node.Position, Budget);
}


void FLairGenerator::AddScatteredLairs(std::vector<FLair> & Lairs, const FLairSites & Sites, EStrength Strength, int Count)
{
    for(int Index = 0; Index < Count; Index++)
    {
        const FMapPosition Position = RollFreePosition(Lairs, Sites);
        const int Budget = RollBudget(Strength, Position.Plane);
        const ELairType Type = RollScatteredType();
        Lairs.push_back(MakeLair(Type, Position, Budget));
    }
}


FMapPosition FLairGenerator::RollFreePosition(const std::vector<FLair> & Lairs, const FLairSites & Sites)
{
    while(true)
    {
        FMapPosition Position;
        Position.Plane = (Random.Roll(2) == 1) ? EPlane::Arcanus : EPlane::Myrror;
        Position.Square.X = static_cast<int16_t>(MapMargin + Random.Roll(WORLD_WIDTH - (3 * MapMargin)));
        Position.Square.Y = static_cast<int16_t>(MapMargin + Random.Roll(WORLD_HEIGHT - (3 * MapMargin)));

        // The plane does not matter: a lair on the other one is in the way, too.
        const auto IsTooClose = [&Position](const FLair & Lair) { return GetDistance(Lair.Position.Square, Position.Square) < MinLairDistance; };
        if(!Sites.IsOcean(Position) && std::none_of(Lairs.begin(), Lairs.end(), IsTooClose))
        {
            return Position;
        }
    }
}


int FLairGenerator::RollBudget(EStrength Strength, EPlane Plane)
{
    if(Strength == EStrength::Weak)
    {
        return 10 * Random.Roll((Plane == EPlane::Arcanus) ? 10 : 20);
    }
    return (Plane == EPlane::Arcanus) ? (50 + (50 * Random.Roll(29))) : (100 + (100 * Random.Roll(24)));
}


ELairType FLairGenerator::RollScatteredType()
{
    constexpr int TypeCount = ToIndex(ELairType::FallenTemple) - ToIndex(ELairType::Cave) + 1;
    return static_cast<ELairType>(ToIndex(ELairType::Cave) + Random.Roll(TypeCount) - 1);
}


FLair FLairGenerator::MakeLair(ELairType Type, FMapPosition Position, int Budget)
{
    FLair Lair;
    Lair.Type = Type;
    Lair.Position = Position;
    Lair.bIsIntact = true;
    AddGuards(Lair, (Budget * (Settings.Difficulty + 1)) / 4);
    AddTreasure(Lair);
    return Lair;
}


void FLairGenerator::AddGuards(FLair & Lair, int Budget)
{
    const ERace Race = RollGuardRace(Lair.Type);

    const std::optional<EUnitType> FirstType = RollGuardType(Race, Budget, 4, std::nullopt);
    if(!FirstType)
    {
        return;
    }
    FLairGuards & First = Lair.Guards[0];
    First.Type = *FirstType;
    First.Count = Budget / GetCost(First.Type);
    if((First.Count > 1) && (Random.Roll(2) == 1))
    {
        First.Count--;
    }
    First.Count = std::min(First.Count, MaxFirstGuards);
    First.InitialCount = First.Count;
    Budget -= GetCost(First);

    const std::optional<EUnitType> SecondType = RollGuardType(Race, Budget, MAX_STACK + 1 - First.Count, First.Type);
    if(!SecondType)
    {
        return;
    }
    FLairGuards & Second = Lair.Guards[1];
    Second.Type = *SecondType;
    Second.Count = std::min(Budget / GetCost(Second.Type), MAX_STACK - First.Count);
    Second.InitialCount = Second.Count;
}


ERace FLairGenerator::RollGuardRace(ELairType Type)
{
    switch(Type)
    {
        case ELairType::SorceryNode: return ERace::Sorcery;
        case ELairType::NatureNode: return ERace::Nature;
        case ELairType::ChaosNode: return ERace::Chaos;

        case ELairType::Tower:
        {
            constexpr std::array Races = {ERace::Death, ERace::Death, ERace::Chaos, ERace::Life, ERace::Nature, ERace::Sorcery};
            return Races[static_cast<size_t>(Random.Roll(static_cast<int>(Races.size())) - 1)];
        }

        case ELairType::AncientTemple:
        case ELairType::Ruins:
        case ELairType::FallenTemple:
        {
            return (Random.Roll(4) == 4) ? ERace::Life : ERace::Death;
        }

        default:
        {
            // Original bug: this should give Death, Chaos or Nature, but a missing break always makes it Nature.
            Random.Roll(5);
            return ERace::Nature;
        }
    }
}


std::optional<EUnitType> FLairGenerator::RollGuardType(ERace Race, int Budget, int MaxDivisor, std::optional<EUnitType> Excluded)
{
    for(int Try = 1; Try <= MaxGuardRolls; Try++)
    {
        const int CostLimit = Budget / Random.Roll(MaxDivisor);
        const std::optional<EUnitType> Type = FindMostExpensive(Race, CostLimit, Excluded);
        if(Type)
        {
            // Original bug: what the last try finds is not used.
            return (Try < MaxGuardRolls) ? Type : std::nullopt;
        }
    }
    return std::nullopt;
}


std::optional<EUnitType> FLairGenerator::FindMostExpensive(ERace Race, int CostLimit, std::optional<EUnitType> Excluded) const
{
    std::optional<EUnitType> Best;
    int BestCost = 0;
    for(size_t Index = FirstGuardType; Index < UnitTypes.size(); Index++)
    {
        const EUnitType Type = static_cast<EUnitType>(Index);
        const FUnitTypeInfo & Info = UnitTypes[Index];
        if((Info.Race == Race) && (Info.TransportCapacity == 0) && (Info.Cost > BestCost) && (Info.Cost < CostLimit) && (Type != Excluded))
        {
            Best = Type;
            BestCost = Info.Cost;
        }
    }
    return Best;
}


void FLairGenerator::AddTreasure(FLair & Lair)
{
    int Budget = RollTreasureBudget(Lair);
    if(Lair.Type == ELairType::Tower)
    {
        // Original bug: a common spell raises the budget instead of lowering it.
        Lair.SpellRarity = Random.Roll(MaxSpellRarity);
        Budget -= GetSpellCost(Lair.SpellRarity) - 100;
    }

    while(Budget >= MinTreasureBudget)
    {
        const int Kind = Random.Roll(15);
        if(Kind <= 2)
        {
            Budget -= RollGold(Lair, Budget);
        }
        else if(Kind <= 4)
        {
            Budget -= RollMana(Lair, Budget);
        }
        else if(Kind <= 9)
        {
            Budget -= RollItem(Lair, Budget);
        }
        else if(Kind == 10)
        {
            Budget -= AddPrisoner(Lair, Budget);
        }
        else if(Kind <= 13)
        {
            Budget -= RollSpell(Lair, Budget);
        }
        else
        {
            Budget -= RollSpecials(Lair, Budget);
        }
    }

    // Books and retorts replace everything else.
    if(Lair.SpecialCount > 0)
    {
        Lair.Gold = 0;
        Lair.Mana = 0;
        Lair.ItemValues.clear();
        Lair.bHasPrisoner = false;
    }
}


int FLairGenerator::RollTreasureBudget(const FLair & Lair)
{
    int Budget = GetCost(Lair.Guards[0]) + (GetCost(Lair.Guards[1]) / 2);

    // Without what the difficulty has added to the guards, but not on the highest level
    if(Settings.Difficulty != god_Impossible)
    {
        Budget = (Budget * 4) / (Settings.Difficulty + 1);
    }

    const int Percent = (Lair.Position.Plane == EPlane::Arcanus) ? (49 + Random.Roll(76)) : (75 + Random.Roll(100));
    return std::max((Budget * Percent) / 100, MinTreasureBudget);
}


int FLairGenerator::GetCost(EUnitType Type) const
{
    return UnitTypes[static_cast<size_t>(ToIndex(Type))].Cost;
}


int FLairGenerator::GetCost(const FLairGuards & Guards) const
{
    return (Guards.Count > 0) ? (Guards.Count * GetCost(Guards.Type)) : 0;
}


int FLairGenerator::RollGold(FLair & Lair, int Budget)
{
    Lair.Gold += RollCoins(Budget);
    return CoinsCost;
}


int FLairGenerator::RollMana(FLair & Lair, int Budget)
{
    Lair.Mana += RollCoins(Budget);
    return CoinsCost;
}


int FLairGenerator::RollCoins(int Budget)
{
    return RoundDownToTen(std::min(10 * Random.Roll(20), Budget));
}


int FLairGenerator::RollItem(FLair & Lair, int Budget)
{
    if((Lair.ItemValues.size() >= MaxItems) || (Budget < MinItemBudget))
    {
        return 0;
    }
    const int Value = RoundDownToTen(std::min(300 + (100 * Random.Roll(27)), Budget));
    Lair.ItemValues.push_back(Value);
    return Value;
}


int FLairGenerator::AddPrisoner(FLair & Lair, int Budget) const
{
    if(Lair.bHasPrisoner || (Budget < MinPrisonerBudget))
    {
        return 0;
    }
    Lair.bHasPrisoner = true;
    return PrisonerCost;
}


int FLairGenerator::RollSpell(FLair & Lair, int Budget)
{
    const int Rarity = Random.Roll(MaxSpellRarity);
    const int Cost = GetSpellCost(Rarity);
    if((Cost > Budget) || (Lair.SpellRarity >= MaxSpellRarity) || (Lair.SpecialCount > 0))
    {
        return 0;
    }
    // A second spell makes the first one better, for less than that would cost at once.
    Lair.SpellRarity = std::min(Lair.SpellRarity + Rarity, MaxSpellRarity);
    return Cost;
}


int FLairGenerator::RollSpecials(FLair & Lair, int Budget)
{
    // The original compares this roll, but both outcomes are the same.
    Random.Roll(4);
    if(Budget < MinSpecialBudget)
    {
        return 0;
    }
    Lair.SpecialCount = (Budget >= MinDoubleSpecialBudget) ? 2 : 1;
    Lair.SpellRarity = 0;
    return SpecialCost;
}
