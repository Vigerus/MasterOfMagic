// Where a resource comes from, line by line, for the windows of the city screen.
// The original calculates these lines on their own, and not always as the town earns them. The player sees them as they always were,
// so they are not made from the parts of CalculateWork().

#include "TownDetails.h"

#include <array>
#include <cstddef>
#include <numeric>

#include "TownFacts.h"
#include "TownParts.h"
#include "TownValues.h"

namespace
{

// The lines, in the order of the labels in LISTDAT.LBX

namespace FoodLine
{
enum EFoodLine : size_t { Farmers, AnimistsGuild, Granary, FarmersMarket, ForestersGuild, WildGame, GaiasBlessing, Famine };
}

namespace ProductionLine
{
enum EProductionLine : size_t { Workers, Farmers, Terrain, Sawmill, ForestersGuild, MinersGuild, MechaniciansGuild, GaiasBlessing, Inspirations, CursedLands };
}

namespace GoldLine
{
enum EGoldLine : size_t { Taxes, TradeGoods, Silver, Gold, Gems, MinersGuild, Trade, Marketplace, Bank, MerchantsGuild, Prosperity };
}

namespace PowerLine
{
enum EPowerLine : size_t
{
    Fortress, People, Shrine, Temple, Parthenon, Cathedral, AlchemistsGuild, WizardsGuild, Mithril, Adamantium, Quork, Crysx, MinersGuild, DarkRituals,
    EvilPresence
};
}

namespace ResearchLine
{
enum EResearchLine : size_t { Library, SagesGuild, University, WizardsGuild };
}


int SumOfLines(const FTownDetails & Lines)
{
    return std::accumulate(Lines.begin(), Lines.end(), 0);
}


// More than the land gives counts only half.
int LimitFood(int Food, int FoodOfLand)
{
    return (Food > FoodOfLand) ? (FoodOfLand + ((Food - FoodOfLand) / 2)) : Food;
}


int CalculateFoodWithBlessing(const FTown & Town, int FarmedFood, int FoodOfLand)
{
    const int PerFarmer = GetFoodPerFarmer(Town);
    // Original bug: farmers who make 3 count twice.
    const int Food = (Town.Farmers * PerFarmer) + ((PerFarmer == 3) ? FarmedFood : 0);
    return LimitFood(Food, FoodOfLand);
}


FTownDetails ListFood(const FTown & Town, const FTownFacts & Facts)
{
    const bool bIsBlessed = Town.Has(ECityEnchantment::GaiasBlessing);
    const int FoodOfLand = CalculateFoodOfLand(Town, Facts.Land);
    // Original bug: rounded twice, so it is not always the food without the blessing.
    const int UnblessedFood = bIsBlessed ? ((FoodOfLand * 2) / 3) : FoodOfLand;

    FTownDetails Lines = {};
    // Original bug: what is too much for the land is halved here already, before the Foresters' Guild and Famine
    Lines[FoodLine::Farmers] = LimitFood(Town.Farmers * ((Town.Race == ERace::Halfling) ? 3 : 2), UnblessedFood);
    Lines[FoodLine::AnimistsGuild] = LimitFood(Town.Farmers * GetFoodPerFarmer(Town), UnblessedFood) - Lines[FoodLine::Farmers];
    int FarmedFood = Lines[FoodLine::Farmers];
    if(Town.Has(EBuilding::ForestersGuild))
    {
        Lines[FoodLine::ForestersGuild] = (FarmedFood > UnblessedFood) ? 1 : 2;
        FarmedFood += 2;
    }
    if(bIsBlessed)
    {
        FarmedFood = CalculateFoodWithBlessing(Town, FarmedFood, FoodOfLand);
        Lines[FoodLine::GaiasBlessing] = FarmedFood - Lines[FoodLine::Farmers] - Lines[FoodLine::AnimistsGuild];
    }
    // Original bug: half of the food so far, which is without the Animists' Guild and not limited again
    Lines[FoodLine::Famine] = Town.Has(ECityEnchantment::Famine) ? (FarmedFood / 2) : 0;
    Lines[FoodLine::Granary] = Town.Has(EBuilding::Granary) ? 2 : 0;
    Lines[FoodLine::FarmersMarket] = Town.Has(EBuilding::FarmersMarket) ? 3 : 0;
    Lines[FoodLine::WildGame] = Facts.Land.GetWildGameFood();
    return Lines;
}


FTownDetails ListProduction(const FTown & Town, const FTownFacts & Facts)
{
    const int Workers = Town.Population - Town.Farmers - CountRebels(Town, Facts);
    const bool bWorksHard = (Town.Race == ERace::Dwarf) || (Town.Race == ERace::Klackon);
    const int Halves = Workers * (bWorksHard ? 6 : 4);
    const int Base = (Halves + Town.Farmers + 1) / 2;
    // Original bug: each line is rounded alone, so together they can be less than what the town makes.
    const auto GetBonus = [&Town, Base](EBuilding Building, int Percent) { return Town.Has(Building) ? GetPercent(Base, Percent) : 0; };

    FTownDetails Lines = {};
    Lines[ProductionLine::Workers] = Halves / 2;
    Lines[ProductionLine::Farmers] = Base - Lines[ProductionLine::Workers];
    Lines[ProductionLine::Terrain] = GetPercent(Base, Facts.Land.GetProductionPercent(false));
    Lines[ProductionLine::GaiasBlessing] =
        GetPercent(Base, Facts.Land.GetProductionPercent(Town.Has(ECityEnchantment::GaiasBlessing))) - Lines[ProductionLine::Terrain];
    Lines[ProductionLine::ForestersGuild] = GetBonus(EBuilding::ForestersGuild, 25);
    Lines[ProductionLine::Sawmill] = GetBonus(EBuilding::Sawmill, 25);
    Lines[ProductionLine::MinersGuild] = GetBonus(EBuilding::MinersGuild, 50);
    Lines[ProductionLine::MechaniciansGuild] = GetBonus(EBuilding::MechaniciansGuild, 50);
    Lines[ProductionLine::Inspirations] = Town.Has(ECityEnchantment::Inspirations) ? Base : 0;
    // Original bug: rounded down, although the town loses the smaller half
    Lines[ProductionLine::CursedLands] = Town.Has(ECityEnchantment::CursedLands) ? (SumOfLines(Lines) / 2) : 0;
    return Lines;
}


void ListGoldOfLand(const FTown & Town, const FTownFacts & Facts, FTownDetails & Lines)
{
    const FMiners WithoutGuild = {GetMiners(Town).bAreDwarves, false};
    Lines[GoldLine::Silver] = Facts.Land.GetGoldFrom(EMineral::Silver, WithoutGuild);
    Lines[GoldLine::Gold] = Facts.Land.GetGoldFrom(EMineral::Gold, WithoutGuild);
    Lines[GoldLine::Gems] = Facts.Land.GetGoldFrom(EMineral::Gems, WithoutGuild);
    // Original bug: half of all together, but the town gets it for each square, rounded there.
    const int Minerals = Lines[GoldLine::Silver] + Lines[GoldLine::Gold] + Lines[GoldLine::Gems];
    Lines[GoldLine::MinersGuild] = Town.Has(EBuilding::MinersGuild) ? (Minerals / 2) : 0;
}


FTownDetails ListGold(const FTown & Town, const FTownFacts & Facts)
{
    const bool bIsDwarven = (Town.Race == ERace::Dwarf);
    const int Taxes = CalculateTaxes(Town, Facts, CountRebels(Town, Facts));
    // Original bug: the taxes of Dwarves count twice for the town, but only once for the percents here.
    const int Base = (bIsDwarven ? (Taxes / 2) : Taxes) + Facts.Land.GetGold(GetMiners(Town));

    FTownDetails Lines = {};
    ListGoldOfLand(Town, Facts, Lines);
    Lines[GoldLine::Taxes] = Taxes;
    Lines[GoldLine::Trade] = GetPercent(Base, CalculateTradePercent(Town, Facts));
    Lines[GoldLine::Marketplace] = Town.Has(EBuilding::Marketplace) ? GetPercent(Base, 50) : 0;
    Lines[GoldLine::Bank] = Town.Has(EBuilding::Bank) ? GetPercent(Base, 50) : 0;
    // Original bug: without the minerals
    Lines[GoldLine::MerchantsGuild] = Town.Has(EBuilding::MerchantsGuild) ? Taxes : 0;
    if(Town.Has(ECityEnchantment::Prosperity))
    {
        // Original bug: the taxes of Dwarves are doubled a second time.
        Lines[GoldLine::Prosperity] = (Taxes * (bIsDwarven ? 2 : 1)) + Lines[GoldLine::Silver] + Lines[GoldLine::Gold] + Lines[GoldLine::Gems]
            + Lines[GoldLine::MinersGuild];
    }
    Lines[GoldLine::TradeGoods] = (Town.Product.Kind == FProduct::EKind::TradeGoods) ? (Town.Output.Production / 2) : 0;
    return Lines;
}


constexpr std::array ReligiousLines = {PowerLine::Shrine, PowerLine::Temple, PowerLine::Parthenon, PowerLine::Cathedral, PowerLine::DarkRituals};


void ListPowerOfReligion(const FTown & Town, const FTownFacts & Facts, FTownDetails & Lines)
{
    const int Percent = Facts.bHasHolyOrUnholyPower ? 150 : 100;
    // Original bugs: a Shrine never gets the bonus, and the others are rounded alone.
    Lines[PowerLine::Shrine] = Town.Has(EBuilding::Shrine) ? 1 : 0;
    Lines[PowerLine::Temple] = Town.Has(EBuilding::Temple) ? GetPercent(2, Percent) : 0;
    Lines[PowerLine::Parthenon] = Town.Has(EBuilding::Parthenon) ? GetPercent(3, Percent) : 0;
    Lines[PowerLine::Cathedral] = Town.Has(EBuilding::Cathedral) ? GetPercent(4, Percent) : 0;
    Lines[PowerLine::DarkRituals] = Town.Has(ECityEnchantment::DarkRituals) ? GetPercent(SumOfBuildings(Town, ReligiousPower), Percent) : 0;

    // Original bug: halved, rounded up, and doubled afterwards. The town gets half and all of it added to what it has.
    const bool bIsHalved = (Facts.bIsGoodMoon && Facts.bHasDeathBooks) || (Facts.bIsBadMoon && Facts.bHasLifeBooks);
    const bool bIsDoubled = (Facts.bIsGoodMoon && Facts.bHasLifeBooks) || (Facts.bIsBadMoon && Facts.bHasDeathBooks);
    int Sum = 0;
    for(const size_t Line : ReligiousLines)
    {
        Lines[Line] = bIsHalved ? ((Lines[Line] + 1) / 2) : Lines[Line];
        Lines[Line] *= bIsDoubled ? 2 : 1;
        Sum += Lines[Line];
    }
    // Original bug: Evil Presence takes no power at all, and it leaves alone whom this line shows, a wizard with books of Death.
    Lines[PowerLine::EvilPresence] = (Town.Has(ECityEnchantment::EvilPresence) && Facts.bHasDeathBooks) ? Sum : 0;
}


void ListPowerOfLand(const FTown & Town, const FTownFacts & Facts, FTownDetails & Lines)
{
    const FMiners Miners = GetMiners(Town);
    const FMiners WithoutGuild = {Miners.bAreDwarves, false};
    Lines[PowerLine::Mithril] = Facts.Land.GetPowerFrom(EMineral::Mithril, WithoutGuild);
    Lines[PowerLine::Adamantium] = Facts.Land.GetPowerFrom(EMineral::Adamantium, WithoutGuild);
    Lines[PowerLine::Quork] = Facts.Land.GetPowerFrom(EMineral::Quork, WithoutGuild);
    Lines[PowerLine::Crysx] = Facts.Land.GetPowerFrom(EMineral::Crysx, WithoutGuild);
    Lines[PowerLine::MinersGuild] = Facts.Land.GetPower(Miners) - Facts.Land.GetPower(WithoutGuild);
}


FTownDetails ListPower(const FTown & Town, const FTownFacts & Facts)
{
    FTownDetails Lines = {};
    if(Facts.bIsManaShort)
    {
        return Lines;
    }
    ListPowerOfReligion(Town, Facts, Lines);
    ListPowerOfLand(Town, Facts, Lines);
    Lines[PowerLine::Fortress] = CalculatePowerOfCapital(Town, Facts);
    Lines[PowerLine::People] = CalculatePowerOfPeople(Town);
    // The town gets this for its Animists' Guild, see CalculatePower().
    Lines[PowerLine::AlchemistsGuild] = Town.Has(EBuilding::AlchemistsGuild) ? 3 : 0;
    Lines[PowerLine::WizardsGuild] = Town.Has(EBuilding::WizardsGuild) ? 3 : 0;
    return Lines;
}


FTownDetails ListResearch(const FTown & Town)
{
    FTownDetails Lines = {};
    Lines[ResearchLine::Library] = Town.Has(EBuilding::Library) ? 2 : 0;
    Lines[ResearchLine::SagesGuild] = Town.Has(EBuilding::SagesGuild) ? 3 : 0;
    Lines[ResearchLine::University] = Town.Has(EBuilding::University) ? 5 : 0;
    Lines[ResearchLine::WizardsGuild] = Town.Has(EBuilding::WizardsGuild) ? 8 : 0;
    return Lines;
}

} // namespace


FTownDetails CalculateDetails(const FTown & Town, ETownResource Resource, const FTownFacts & Facts)
{
    if(Town.IsOutpost())
    {
        return {};
    }
    switch(Resource)
    {
        case ETownResource::Food: return ListFood(Town, Facts);
        case ETownResource::Production: return ListProduction(Town, Facts);
        case ETownResource::Gold: return ListGold(Town, Facts);
        case ETownResource::Power: return Town.Owner.IsValid() ? ListPower(Town, Facts) : FTownDetails{};
        case ETownResource::Research: return Town.Owner.IsValid() ? ListResearch(Town) : FTownDetails{};
        default: return {};
    }
}
