#include "HeroSubsystem.h"

void FHero::Serialize(FArchive & Archive)
{
    Archive << State << Level << Abilities << CastingSkill << Spells << Name << Experience;
}


std::array<int, NUM_HERO_ITEM_SLOTS> GetItemSlots(int)
{
    return {};
}


std::unique_ptr<IHeroes> CreateHeroes(const FUnitTypeTable &, const FHeroTypeTable &, const IWizards &, IRandom &)
{
    return std::make_unique<FHeroSubsystem>();
}
