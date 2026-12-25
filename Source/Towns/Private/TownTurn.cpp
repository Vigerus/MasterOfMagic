// The parts of a turn

#include "TownSubsystem.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>

#include "IUnits.h"
#include "RandomGenerator.h"
#include "TownBuildings.h"
#include "TownValues.h"

namespace
{

constexpr int GrowthForCitizen = 100;
constexpr int GrowthAfterSettlers = 3;      // when they are the last people
constexpr int HousesOfTown = 10;

// Of new units. As TBL_Experience of the original for the levels 1 to 3.
constexpr int ExperienceFromFightersGuild = 20;
constexpr int ExperienceFromWarCollege = 60;
constexpr int ExperienceFromAltarOfBattle = 120;

constexpr int UnitLimitOfComputer = 950;


int GetSize(int Population)
{
    return (Population + 3) / 4;
}


int GetExperience(const FTown & Town)
{
    if(Town.Has(ECityEnchantment::AltarOfBattle))
    {
        return ExperienceFromAltarOfBattle;
    }
    if(Town.Has(EBuilding::WarCollege))
    {
        return ExperienceFromWarCollege;
    }
    return Town.Has(EBuilding::FightersGuild) ? ExperienceFromFightersGuild : 0;
}


int GetWeapons(const FTown & Town, const FTownLand & Land)
{
    if(!Town.Has(EBuilding::AlchemistsGuild))
    {
        return wq_Normal;
    }
    if(Land.HasMineral(EMineral::Adamantium))
    {
        return wq_Adamantium;
    }
    return Land.HasMineral(EMineral::Mithril) ? wq_Mithril : wq_Magic;
}


// Percent for each square
int GetOutpostGrowth(int Mineral)
{
    switch(static_cast<EMineral>(Mineral))
    {
        case EMineral::None:
            return 0;
        case EMineral::Iron:
        case EMineral::Silver:
            return 5;
        default:
            return 10;
    }
}


int GetOutpostLoss(const FTown & Town)
{
    return 5 + (Town.Has(ECityEnchantment::EvilPresence) ? 5 : 0) + (Town.Has(ECityEnchantment::Pestilence) ? 10 : 0)
        + (Town.Has(ECityEnchantment::Famine) ? 10 : 0) + (Town.Has(ECityEnchantment::ChaosRift) ? 10 : 0);
}


} // namespace


void FTownSubsystem::GrowOutposts(const FTownInput & Input)
{
    FSquareList Squares = {};
    for(size_t Index = 0; Index < Towns.size(); Index++)
    {
        FTown & Town = Towns[Index];
        if(Town.IsOutpost())
        {
            const FTownLand Land(Town.Position, Towns, Input.Map);
            GrowOutpost(Town, CalculateFoodOfLand(Town, Land) + SumMineralGrowth(Index, Land, Squares, Input.Map));
        }
    }
}


int FTownSubsystem::SumMineralGrowth(size_t Index, const FTownLand & Land, FSquareList & Squares, const ITownMap & Map) const
{
    const std::vector<FWorkedSquare> & Worked = Land.GetSquares();
    std::transform(Worked.begin(), Worked.end(), Squares.begin(), [](const FWorkedSquare & Square) { return Square.Place; });

    if(Index < Squares.size())
    {
        // Original bug: takes the square with the number of the town, again and again. When the town has fewer squares,
        // it is one of an outpost before.
        const FTownSquare Square = Map.GetSquare(FMapPosition{Squares[Index], Towns[Index].Position.Plane});
        return static_cast<int>(Worked.size()) * GetOutpostGrowth(Square.Mineral);
    }
    // From here on the original reads any memory, so this is what it was meant to do.
    int Growth = 0;
    for(const FWorkedSquare & Square : Worked)
    {
        Growth += GetOutpostGrowth(Square.Land.Mineral);
    }
    return Growth;
}


void FTownSubsystem::GrowOutpost(FTown & Town, int GrowthFromLand) const
{
    // Original bug: the bonus was meant for computer players, but everyone gets it.
    constexpr std::array DifficultyPercents = {100, 100, 150, 200, 400};

    int Growth = GrowthFromLand + Tables.Races[static_cast<size_t>(ToIndex(Town.Race))].OutpostGrowth;
    Growth += Town.Has(ECityEnchantment::GaiasBlessing) ? 20 : 0;
    Growth += Town.Has(ECityEnchantment::StreamOfLife) ? 10 : 0;
    Growth = (Growth * DifficultyPercents[static_cast<size_t>(Settings.Difficulty)]) / 100;

    if(Random.Roll(100) <= Growth)
    {
        Town.Growth += Random.Roll(3);
    }
    if(Random.Roll(100) <= GetOutpostLoss(Town))
    {
        Town.Growth -= Random.Roll(2);
    }
}


void FTownSubsystem::Grow(const FTownInput & Input, const FTownTurnCalls & Calls)
{
    // Original bug: when a town disappears, the next one is at its index at once, gets the rest of its turn, and loses its own.
    for(size_t Index = 0; Index < Towns.size(); Index++)
    {
        if(Towns[Index].IsOutpost())
        {
            DevelopOutpost(Index, Input, Calls);
        }
        else
        {
            ChangePopulation(Towns[Index], Input);
            Produce(Index, Input, Calls);
        }
        if((Index < Towns.size()) && Calls.AfterTown)
        {
            Calls.AfterTown(Towns[Index].Id);
        }
    }
}


void FTownSubsystem::DevelopOutpost(size_t Index, const FTownInput & Input, const FTownTurnCalls & Calls)
{
    if(Towns[Index].Growth <= 0)
    {
        Report(FTownReport::EKind::Deserted, Towns[Index]);
        Disappear(Index, Calls);
    }
    // Original bug: after a deserted outpost this is the next town, even a large one, which then starts again with one citizen.
    if((Index < Towns.size()) && (Towns[Index].Growth >= HousesOfTown))
    {
        BecomeTown(Towns[Index], Input);
    }
}


void FTownSubsystem::Disappear(size_t Index, const FTownTurnCalls & Calls)
{
    const FTown Town = Towns[Index];
    Destroy(Town.Id);
    if(Calls.TownIsGone)
    {
        Calls.TownIsGone(Town);
    }
}


void FTownSubsystem::BecomeTown(FTown & Town, const FTownInput & Input) const
{
    Town.Population = 1;
    Town.Size = 1;
    Town.Farmers = CountMinimumFarmers(Town, GetFacts(Town, Input));
    UpdateOutput(Town, Input);
    Report(FTownReport::EKind::BecameTown, Town);
}


void FTownSubsystem::ChangePopulation(FTown & Town, const FTownInput & Input)
{
    const FTownFacts Facts = GetFacts(Town, Input);
    const FTownGrowth Growth = CalculateGrowth(Town, Facts);
    Town.Farmers = Growth.Farmers;
    Town.Growth += Growth.Growth;
    if((Town.Growth >= GrowthForCitizen) && (Town.Population < MAX_CITY_POPULATION))
    {
        AddCitizen(Town, Facts);
    }
    if(Town.Growth < 0)
    {
        LoseCitizen(Town);
    }
    if(Town.Has(ECityEnchantment::Pestilence) && (Town.Population > Random.Roll(10)))
    {
        Town.Population--;
        Report(FTownReport::EKind::Shrank, Town);
    }
}


void FTownSubsystem::AddCitizen(FTown & Town, const FTownFacts & Facts) const
{
    const int SpareFarmers = Town.Farmers - CountMinimumFarmers(Town, Facts);
    Town.Population++;
    Town.Growth = 0;        // Original bug: what is over 100 is lost.
    Town.Farmers = std::min(CountMinimumFarmers(Town, Facts) + SpareFarmers, Town.Population);
    Town.Size = std::min(GetSize(Town.Population), MAX_CITY_SIZE);
    if(!Town.Owner.IsValid())
    {
        Town.Population = std::min(Town.Population, MAX_CITY_POPULATION_NEUTRAL_PLAYER);
    }
    Report(FTownReport::EKind::Grew, Town);
}


void FTownSubsystem::LoseCitizen(FTown & Town) const
{
    if(Town.Population <= 1)
    {
        Town.Growth = 5;
        return;
    }
    Town.Population--;
    Town.Growth += GrowthForCitizen;
    Town.Size = GetSize(Town.Population);       // Original bug: can be more than MAX_CITY_SIZE.
    Report(FTownReport::EKind::Shrank, Town);
}


void FTownSubsystem::Produce(size_t Index, const FTownInput & Input, const FTownTurnCalls & Calls)
{
    WorkOnProduct(Index, Input, Calls);
    // When settlers have emptied the town, this is the next one, or none.
    if((Index < Towns.size()) && Calls.ChooseProduct && (Towns[Index].Product.Kind == FProduct::EKind::Undecided)
        && (GetLeader(Towns[Index].Owner) == ETownLeader::PersonWithVizier))
    {
        Calls.ChooseProduct(Towns[Index].Id);
    }
}


void FTownSubsystem::WorkOnProduct(size_t Index, const FTownInput & Input, const FTownTurnCalls & Calls)
{
    FTown & Town = Towns[Index];
    const bool bIsLedByComputer = IsLedByComputer(Town);
    if(!bIsLedByComputer)
    {
        SynchronizeQueue(Town);
    }
    if(!CanFinish(Town.Product))
    {
        if(bIsLedByComputer)
        {
            BecomeUndecided(Town);
        }
        return;
    }

    const bool bIsBuilding = (Town.Product.Kind == FProduct::EKind::Building);
    const bool bIsSlow = bIsBuilding && !Town.Owner.IsValid();
    Town.Production += bIsSlow ? (Town.Output.Production / 2) : Town.Output.Production;
    if(CalculateCostLeft(Town, Input) > 0)
    {
        return;
    }
    if(bIsBuilding)
    {
        FinishBuilding(Town, Input);
    }
    else
    {
        FinishUnit(Index, Input, Calls);
    }
}


void FTownSubsystem::FinishBuilding(FTown & Town, const FTownInput & Input) const
{
    Construct(Town, Town.Product.Building, Tables);
    Report(FTownReport::EKind::ProductFinished, Town, Town.Product);
    Town.Production = 0;
    StartNextProduct(Town, Input);
}


void FTownSubsystem::FinishUnit(size_t Index, const FTownInput & Input, const FTownTurnCalls & Calls)
{
    if(Units.GetCount() + 1 >= MAX_UNIT_COUNT)
    {
        FTown & Town = Towns[Index];
        Report(FTownReport::EKind::TooManyUnits, Town, Town.Product);
        Town.Production = 0;
        SkipProduct(Town);
        return;
    }

    const FMapPosition Position = Towns[Index].Position;
    if(HaveSettlersToStay(Towns[Index]))
    {
        Towns[Index].Growth = GrowthAfterSettlers;
    }
    else if(CreateUnit(Towns[Index], Input))
    {
        Report(FTownReport::EKind::ProductFinished, Towns[Index], Towns[Index].Product);
        SendSettlers(Index, Calls);
        const std::optional<FUnitId> Weakest = Units.FindWeakestOfTooMany(Position);
        if(Weakest.has_value() && Calls.HasNoRoom)
        {
            Calls.HasNoRoom(*Weakest);
        }
    }
    else
    {
        Report(FTownReport::EKind::TooManyUnits, Towns[Index], Towns[Index].Product);
    }
    // Original bug: when the settlers were the last people, the next town loses its product.
    if(Index < Towns.size())
    {
        Towns[Index].Production = 0;
        StartNextProduct(Towns[Index], Input);
    }
}


// False: there are too many, so the work is lost.
bool FTownSubsystem::CreateUnit(const FTown & Town, const FTownInput & Input) const
{
    FNewUnit Unit;
    Unit.Type = Town.Product.Unit;
    Unit.Owner = Town.Owner;
    Unit.Position = Town.Position;
    Unit.Experience = GetExperience(Town);
    Unit.Weapons = GetWeapons(Town, FTownLand(Town.Position, Towns, Input.Map));
    Unit.bIsFromTown = true;
    if(IsLedByComputer(Town))
    {
        Unit.Limit = UnitLimitOfComputer;
    }
    return Units.Create(Unit, Input.Enchantments).has_value();
}


// The last people of a capital. Original bug: only in a town that belongs to nobody, so a wizard can lose his capital this way.
bool FTownSubsystem::HaveSettlersToStay(const FTown & Town) const
{
    const bool bIsCapital = std::any_of(Capitals.begin(), Capitals.end(), [&Town](const FCapital & Capital) { return Capital.Position == Town.Position; });
    const bool bHasRoom = (Units.GetCount() <= UnitLimitOfComputer);
    return !Town.Owner.IsValid() && (Town.Population == 1) && bIsCapital && bHasRoom && IsSettlers(Town.Product.Unit);
}


bool FTownSubsystem::IsSettlers(EUnitType Type) const
{
    return (UnitTypes[static_cast<size_t>(ToIndex(Type))].Abilities & UA_CREATEOUTPOST) != 0;
}


void FTownSubsystem::SendSettlers(size_t Index, const FTownTurnCalls & Calls)
{
    FTown & Town = Towns[Index];
    if(!IsSettlers(Town.Product.Unit))
    {
        return;
    }
    Town.Population--;
    if(Town.IsOutpost())
    {
        Town.Growth = GrowthAfterSettlers;
        Disappear(Index, Calls);
    }
}


void FTownSubsystem::ForgetRemovedBuildings()
{
    for(FTown & Town : Towns)
    {
        ForgetRemoved(Town, Tables);
    }
}


void FTownSubsystem::AllowSelling(FWizardId Wizard)
{
    for(FTown & Town : Towns)
    {
        if(Town.Owner == Wizard)
        {
            Town.bHasSoldBuilding = false;
        }
    }
}
