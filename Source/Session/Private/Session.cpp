#include "ISession.h"

#include "IBattlePathfinder.h"
#include "IBattles.h"
#include "IDiplomacy.h"
#include "IItems.h"
#include "ILairs.h"
#include "IMapPathfinder.h"
#include "ISpells.h"
#include "ITowns.h"
#include "IUnits.h"
#include "IWizards.h"
#include "RandomGenerator.h"

namespace
{

class FSession final : public ISession
{
public:
    FSession(const FUnitTypeTable & UnitTypes, const FSpellTable & SpellTable, const FGameSettings & InSettings, uint32_t Seed)
        : Settings(InSettings)
        , Random(Seed)
        , Wizards(CreateWizards(SpellTable, Ids))
        , Units(CreateUnits(*Wizards, Random, Ids))
        , Items(CreateItems(*Wizards, Random, Ids))
        , Towns(CreateTowns(*Wizards, Ids))
        , Diplomacy(CreateDiplomacy(*Wizards, Random))
        , Spells(CreateSpells(SpellTable, *Wizards, Random))
        , Battles(CreateBattles(*Wizards, *Units, Random))
        , Lairs(CreateLairs(UnitTypes, *Wizards, *Units, *Items, *Spells, *Battles, Random, Ids, Events))
        , MapPathfinder(CreateMapPathfinder())
        , BattlePathfinder(CreateBattlePathfinder())
    {
    }

    IWizards & GetWizards() override { return *Wizards; }
    ILairs & GetLairs() override { return *Lairs; }
    const IMapPathfinder & GetMapPathfinder() const override { return *MapPathfinder; }
    const IBattlePathfinder & GetBattlePathfinder() const override { return *BattlePathfinder; }
    FGameEvents & GetEvents() override { return Events; }

    void Serialize(FArchive & Archive) override
    {
        Archive.Block("Session", 1, [&] { Archive << Settings << Random << Ids; });
        Wizards->Serialize(Archive);
        Units->Serialize(Archive);
        Items->Serialize(Archive);
        Towns->Serialize(Archive);
        Diplomacy->Serialize(Archive);
        Spells->Serialize(Archive);
        Lairs->Serialize(Archive);
    }

private:
    FGameSettings Settings;
    FRandom Random;
    FIdGenerator Ids;
    FGameEvents Events;

    // A module only depends on those above it.
    std::unique_ptr<IWizards> Wizards;
    std::unique_ptr<IUnits> Units;
    std::unique_ptr<IItems> Items;
    std::unique_ptr<ITowns> Towns;
    std::unique_ptr<IDiplomacy> Diplomacy;
    std::unique_ptr<ISpells> Spells;
    std::unique_ptr<IBattles> Battles;
    std::unique_ptr<ILairs> Lairs;
    std::unique_ptr<IMapPathfinder> MapPathfinder;
    std::unique_ptr<IBattlePathfinder> BattlePathfinder;
};

} // namespace


std::unique_ptr<ISession> CreateSession(const FUnitTypeTable & UnitTypes, const FSpellTable & Spells, const FGameSettings & Settings, uint32_t Seed)
{
    return std::make_unique<FSession>(UnitTypes, Spells, Settings, Seed);
}
