#include "ISession.h"

#include <utility>

#include "IBattlePathfinder.h"
#include "IBattles.h"
#include "IDiplomacy.h"
#include "IHeroes.h"
#include "IItems.h"
#include "ILairs.h"
#include "IMapPathfinder.h"
#include "ISpells.h"
#include "ITowns.h"
#include "IUnits.h"
#include "IWizards.h"
#include "OldModules.h"
#include "RandomGenerator.h"

namespace
{

template<typename IModule>
IModule & Choose(const std::unique_ptr<IModule> & Old, IModule & New)
{
    return (Old != nullptr) ? *Old : New;
}


class FSession final : public ISession
{
public:
    FSession(const FStaticData & Data, const FGameSettings & InSettings, uint32_t Seed, FOldModules InOldModules)
        : OldModules(std::move(InOldModules))
        , Settings(InSettings)
        , Random(Seed)
        , Wizards(CreateWizards(Data.Spells, Ids))
        , Items(CreateItems(Data.Items, Data.Spells, *Wizards, Choose<IRandom>(OldModules.Random, Random), Ids, OldModules.RollFourPowers))
        , Heroes(CreateHeroes(Data.UnitTypes, Data.HeroTypes, *Wizards, Choose<IRandom>(OldModules.Random, Random)))
        , Units(CreateUnits(Data.UnitTypes, Choose(OldModules.Wizards, *Wizards), Choose(OldModules.Heroes, *Heroes), Choose(OldModules.Items, *Items),
            Choose<IRandom>(OldModules.Random, Random), Ids, Events))
        , Towns(CreateTowns(Data.Towns, Data.UnitTypes, Settings, Choose(OldModules.Wizards, *Wizards), Choose(OldModules.Units, *Units),
            Choose<IRandom>(OldModules.Random, Random), Ids, Events))
        , Diplomacy(CreateDiplomacy(*Wizards, Random))
        , Spells(CreateSpells(Data.Spells, *Wizards, Random))
        , Battles(CreateBattles(*Wizards, *Units, Random))
        , Lairs(CreateLairs(Data.UnitTypes, Choose(OldModules.Wizards, *Wizards), Choose(OldModules.Units, *Units), Choose(OldModules.Items, *Items),
            Choose(OldModules.Spells, *Spells), Choose(OldModules.Battles, *Battles), Choose<IRandom>(OldModules.Random, Random), Ids, Events))
        , MapPathfinder(CreateMapPathfinder())
        , BattlePathfinder(CreateBattlePathfinder())
    {
    }

    IWizards & GetWizards() override { return *Wizards; }
    IItems & GetItems() override { return *Items; }
    IHeroes & GetHeroes() override { return *Heroes; }
    IUnits & GetUnits() override { return *Units; }
    ITowns & GetTowns() override { return *Towns; }
    ILairs & GetLairs() override { return *Lairs; }
    const IMapPathfinder & GetMapPathfinder() const override { return *MapPathfinder; }
    const IBattlePathfinder & GetBattlePathfinder() const override { return *BattlePathfinder; }
    FGameEvents & GetEvents() override { return Events; }
    void SetSettings(const FGameSettings & InSettings) override { Settings = InSettings; }

    void Serialize(FArchive & Archive) override
    {
        Archive.Block("Session", 1, [&] { Archive << Settings << Random << Ids; });
        Wizards->Serialize(Archive);
        Items->Serialize(Archive);
        Heroes->Serialize(Archive);
        Units->Serialize(Archive);
        Towns->Serialize(Archive);
        Diplomacy->Serialize(Archive);
        Spells->Serialize(Archive);
        Lairs->Serialize(Archive);
    }

private:
    FOldModules OldModules;

    FGameSettings Settings;     // Towns has a reference to it
    FRandom Random;
    FIdGenerator Ids;
    FGameEvents Events;

    // A module only depends on those above it.
    std::unique_ptr<IWizards> Wizards;
    std::unique_ptr<IItems> Items;
    std::unique_ptr<IHeroes> Heroes;
    std::unique_ptr<IUnits> Units;
    std::unique_ptr<ITowns> Towns;
    std::unique_ptr<IDiplomacy> Diplomacy;
    std::unique_ptr<ISpells> Spells;
    std::unique_ptr<IBattles> Battles;
    std::unique_ptr<ILairs> Lairs;
    std::unique_ptr<IMapPathfinder> MapPathfinder;
    std::unique_ptr<IBattlePathfinder> BattlePathfinder;
};

} // namespace


std::unique_ptr<ISession> CreateSession(const FStaticData & Data, const FGameSettings & Settings, uint32_t Seed)
{
    return CreateSession(Data, Settings, Seed, FOldModules());
}


std::unique_ptr<ISession> CreateSession(const FStaticData & Data, const FGameSettings & Settings, uint32_t Seed, FOldModules OldModules)
{
    return std::make_unique<FSession>(Data, Settings, Seed, std::move(OldModules));
}
