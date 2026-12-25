// What a player can do with a town, what others do to it, and its queue

#include "TownSubsystem.h"

#include <algorithm>
#include <cassert>
#include <cstddef>

#include "GameDefs.h"
#include "IWizards.h"
#include "RandomGenerator.h"
#include "TownBuildings.h"
#include "TownValues.h"

namespace
{

constexpr size_t MaximumTownCount = MAX_CITY_COUNT - 1;     // the original keeps one slot free
constexpr int HousesOfNewOutpost = 3;


// How the original notes down who has cast an enchantment
int GetOldNumber(FWizardId Wizard)
{
    return Wizard.IsValid() ? static_cast<int>(Wizard.GetValue()) : (NEUTRAL_PLAYER_IDX + 1);
}


FProduct MakeTradeGoods()
{
    return FProduct{FProduct::EKind::TradeGoods};
}

} // namespace


void FTownSubsystem::UpdateOutput(FTown & Town, const FTownInput & Input) const
{
    const FTownWork Work = CalculateWork(Town, GetFacts(Town, Input));
    Town.Output = Work.Output;
    Town.Farmers = Work.Farmers;
}


void FTownSubsystem::Update(FCityId Town, const FTownInput & Input)
{
    UpdateOutput(Change(Town), Input);
}


EActionResult FTownSubsystem::SetFarmers(FCityId Town, int Farmers, const FTownInput & Input)
{
    const FTown * Asked = Find(Town);
    if((Asked == nullptr) || Asked->IsOutpost())
    {
        return EActionResult::NotPossible;
    }
    const FTownFacts Facts = GetFacts(*Asked, Input);
    const int Most = Asked->Population - CountRebels(*Asked, Facts);
    const int Fewest = std::min(CountMinimumFarmers(*Asked, Facts), Most);
    if((Farmers < Fewest) || (Farmers > Most))
    {
        return EActionResult::NotPossible;
    }
    FTown & Changed = Change(Town);
    Changed.Farmers = Farmers;
    UpdateOutput(Changed, Input);
    return EActionResult::Done;
}


EActionResult FTownSubsystem::SetQueue(FCityId Town, const std::vector<FProduct> & Queue, const FTownInput & Input)
{
    const FTown * Asked = Find(Town);
    if((Asked == nullptr) || Asked->IsOutpost() || !IsValidQueue(Queue, MakeTest(*Asked, Input.Map)))
    {
        return EActionResult::NotPossible;
    }
    FTown & Changed = Change(Town);
    Changed.Queue = Queue;
    Changed.Product = Queue.front();
    UpdateOutput(Changed, Input);
    return EActionResult::Done;
}


void FTownSubsystem::SynchronizeQueue(FCityId Town)
{
    SynchronizeQueue(Change(Town));
}


void FTownSubsystem::DropImpossibleProducts(FCityId Town, const FTownInput & Input)
{
    DropFromQueue(Change(Town), Input);
}


EActionResult FTownSubsystem::Buy(FCityId Town, const FTownInput & Input)
{
    const FTown * Asked = Find(Town);
    if((Asked == nullptr) || Asked->IsOutpost() || !Asked->Owner.IsValid() || !CanFinish(Asked->Product) || (CalculateCostLeft(*Asked, Input) == 0))
    {
        return EActionResult::NotPossible;
    }
    const int Gold = GetCostToBuy(Town, Input);
    if(Wizards.Get(Asked->Owner).Gold < Gold)
    {
        return EActionResult::NotEnoughGold;
    }
    Wizards.AddGold(Asked->Owner, -Gold);
    FTown & Changed = Change(Town);
    Changed.Production += CalculateCostLeft(Changed, Input);
    return EActionResult::Done;
}


EActionResult FTownSubsystem::Sell(FCityId Town, EBuilding Building, const FTownInput & Input)
{
    const FTown * Asked = Find(Town);
    if((Asked == nullptr) || !Asked->Owner.IsValid())
    {
        return EActionResult::NotPossible;
    }
    const FSellAnswer Answer = CanSell(Town, Building);
    if((Answer.Result != ESellResult::Possible) && (Answer.Result != ESellResult::NeededByProduct))
    {
        return EActionResult::NotPossible;
    }
    FTown & Changed = Change(Town);
    Changed.Buildings[static_cast<size_t>(ToIndex(Building))] = EBuildingState::Removed;
    Changed.bHasSoldBuilding = true;
    Wizards.AddGold(Changed.Owner, Answer.Gold);
    DropImpossibleProducts(Changed, Input);
    UpdateOutput(Changed, Input);
    return EActionResult::Done;
}


std::optional<FCityId> FTownSubsystem::Found(FMapPosition Position, ERace Race, FWizardId Owner, const FTownInput & Input)
{
    if(Towns.size() >= MaximumTownCount)
    {
        return std::nullopt;
    }
    FTown Town;
    Town.Id = Ids.Create<FCityId>();
    Town.Race = Race;
    Town.Position = Position;
    Town.Owner = Owner;
    Town.Growth = HousesOfNewOutpost;
    Town.Buildings[static_cast<size_t>(ToIndex(EBuilding::None))] = EBuildingState::Replaced;   // as the original, so needing it is always fine
    for(const FWizardId Wizard : Wizards.GetAll())
    {
        if(Input.Enchantments.Has(Wizard, EOverlandEnchantment::Awareness))
        {
            Town.KnownBy.push_back(Wizard);
        }
    }
    Towns.push_back(Town);
    return Town.Id;
}


void FTownSubsystem::Destroy(FCityId Town)
{
    [[maybe_unused]] const size_t Removed = std::erase_if(Towns, [Town](const FTown & Candidate) { return Candidate.Id == Town; });
    assert((Removed == 1) && "no town with this ID");
}


void FTownSubsystem::SetOwner(FCityId Town, FWizardId Owner, const FTownInput & Input)
{
    FTown & Changed = Change(Town);
    std::replace(Changed.Enchantments.begin(), Changed.Enchantments.end(), Changed.Owner, FWizardId());
    if(Changed.NightshadeCount == GetOldNumber(Changed.Owner))
    {
        Changed.NightshadeCount = 0;    // Original bug: takes the number for a wizard, until it is counted again.
    }
    Changed.Owner = Owner;
    Changed.Product = MakeTradeGoods();
    Changed.Queue.clear();
    Changed.Production = 0;
    Changed.bHasSoldBuilding = false;
    UpdateOutput(Changed, Input);
}


bool FTownSubsystem::RemoveBuilding(FCityId Town, EBuilding Building)
{
    FTown & Changed = Change(Town);
    if(IsNeeded(Changed, Building, Tables))
    {
        return false;
    }
    Changed.Buildings[static_cast<size_t>(ToIndex(Building))] = EBuildingState::Removed;
    return true;
}


std::vector<EBuilding> FTownSubsystem::DestroyBuildings(FTown & Town, int Percent) const
{
    std::vector<EBuilding> Lost;
    for(size_t Index = 1; Index < Town.Buildings.size(); Index++)
    {
        const EBuilding Building = static_cast<EBuilding>(Index);
        EBuildingState & State = Town.Buildings[Index];
        // Original bug: one that is already removed can be destroyed again.
        const bool bCanBeHit = (State == EBuildingState::Built) || (State == EBuildingState::Removed);
        if(bCanBeHit && (Random.Roll(100) <= Percent) && !IsNeeded(Town, Building, Tables))
        {
            State = EBuildingState::Removed;
            Lost.push_back(Building);
        }
    }
    return Lost;
}


std::vector<EBuilding> FTownSubsystem::Damage(FCityId Town, int PopulationLost, int Percent, const FTownInput &)
{
    FTown & Changed = Change(Town);
    const std::vector<EBuilding> Lost = (Percent > 0) ? DestroyBuildings(Changed, Percent) : std::vector<EBuilding>();

    Changed.Population -= std::max(PopulationLost, 0);
    Changed.Size = std::min((Changed.Population + 3) / 4, MAX_CITY_SIZE);
    if(Changed.Population < 1)
    {
        Destroy(Town);      // Original bug: also every outpost
    }
    else
    {
        DropProductWithoutBuildings(Changed);
    }
    return Lost;
}


FCanProduce FTownSubsystem::MakeTest(const FTown & Town, const ITownMap & Map) const
{
    return [this, &Town, &Map](const FProduct & Product, const std::vector<FProduct> & Queue)
    {
        return HasRequirements(Town, Product, Queue) && HasLandFor(Town, Product, Map);
    };
}


// A queue belongs to its town as long as it starts with the product. Old code changes the product alone.
void FTownSubsystem::SynchronizeQueue(FTown & Town) const
{
    if(Town.Queue.empty() || (Town.Queue.front() != Town.Product))
    {
        Town.Queue = MakeQueue(Town.Product, GetLeader(Town.Owner) == ETownLeader::Person);
    }
}


bool FTownSubsystem::IsLedByComputer(const FTown & Town) const
{
    return GetLeader(Town.Owner) == ETownLeader::Computer;
}


void FTownSubsystem::BecomeUndecided(FTown & Town) const
{
    Town.Product = FProduct{FProduct::EKind::Undecided};
    Town.Queue.clear();
}


void FTownSubsystem::TakeFromQueue(FTown & Town) const
{
    Town.Product = Town.Queue.front();
    if((GetLeader(Town.Owner) != ETownLeader::Person) && !CanFinish(Town.Product))
    {
        BecomeUndecided(Town);
    }
}


void FTownSubsystem::StartNextProduct(FTown & Town, const FTownInput & Input) const
{
    SynchronizeQueue(Town);
    RemoveFinished(Town.Queue);
    RemoveImpossible(Town.Queue, MakeTest(Town, Input.Map));
    TakeFromQueue(Town);
}


void FTownSubsystem::SkipProduct(FTown & Town) const
{
    SynchronizeQueue(Town);
    RemoveFirst(Town.Queue);
    TakeFromQueue(Town);
}


void FTownSubsystem::DropFromQueue(FTown & Town, const FTownInput & Input) const
{
    SynchronizeQueue(Town);
    if(RemoveImpossible(Town.Queue, MakeTest(Town, Input.Map)))
    {
        Town.Product = Town.Queue.front();
    }
}


void FTownSubsystem::DropImpossibleProducts(FTown & Town, const FTownInput & Input) const
{
    if(IsLedByComputer(Town))
    {
        DropProductWithoutBuildings(Town);
    }
    else
    {
        DropFromQueue(Town, Input);
    }
}


void FTownSubsystem::DropProductWithoutBuildings(FTown & Town) const
{
    if(HasBuildingsFor(Town, Town.Product, Tables, UnitTypes))
    {
        return;
    }
    if(IsLedByComputer(Town))
    {
        BecomeUndecided(Town);
    }
    else
    {
        // The original only makes a note, so the town goes on until the person has read it. See ForgetRemovedBuildings().
        Report(FTownReport::EKind::ProductImpossible, Town, Town.Product);
    }
}
