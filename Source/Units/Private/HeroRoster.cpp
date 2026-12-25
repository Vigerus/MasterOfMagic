#include "HeroRoster.h"

#include <algorithm>
#include <cassert>
#include <optional>
#include <utility>

#include "HeroDefs.h"

namespace
{

std::optional<FHero> Take(std::vector<FHero> & List, EUnitType Type)
{
    const auto Found = std::find_if(List.begin(), List.end(), [Type](const FHero & Hero) { return Hero.Type == Type; });
    if(Found == List.end())
    {
        return std::nullopt;
    }
    FHero Hero = std::move(*Found);
    List.erase(Found);
    return Hero;
}


// In the order of the types
void Add(std::vector<FHero> & List, FHero Hero)
{
    const auto Next = std::find_if(List.begin(), List.end(), [&Hero](const FHero & Other) { return Other.Type > Hero.Type; });
    List.insert(Next, std::move(Hero));
}

} // namespace


void FHero::Serialize(FArchive & Archive)
{
    Archive << Type << Name << Abilities << CastingSkill << Spells << Unit << Level << Experience;
    Archive.Require((Type >= EUnitType::HeroDwarf) && (Type <= EUnitType::HeroChosen));
    Archive.Require((Level >= 0) && (Level <= HL_DEMIGOD));
}


FHeroRoster::FHeroRoster(std::vector<FHero> InCandidates, std::vector<FHero> InHeroes, std::vector<FHero> InDead)
    : Heroes(std::move(InHeroes))
    , Candidates(std::move(InCandidates))
    , Dead(std::move(InDead))
{
    assert(IsValid());
}


const FHero * FHeroRoster::Find(EUnitType Type) const
{
    for(const std::vector<FHero> * List : {&Heroes, &Candidates, &Dead})
    {
        const auto Found = std::find_if(List->begin(), List->end(), [Type](const FHero & Hero) { return Hero.Type == Type; });
        if(Found != List->end())
        {
            return &*Found;
        }
    }
    return nullptr;
}


void FHeroRoster::Hire(EUnitType Type, FUnitId Unit)
{
    std::optional<FHero> Hero = Take(Candidates, Type);
    assert(Hero && "only a candidate can be hired");
    if(Hero)
    {
        Hero->Unit = Unit;
        Add(Heroes, std::move(*Hero));
    }
}


void FHeroRoster::Resurrect(EUnitType Type, FUnitId Unit)
{
    std::optional<FHero> Hero = Take(Dead, Type);
    assert(Hero && "he is not dead");
    if(Hero)
    {
        Hero->Unit = Unit;
        Add(Heroes, std::move(*Hero));
    }
}


void FHeroRoster::Dismiss(EUnitType Type, const std::string & Name, int Level, int Experience)
{
    if(std::optional<FHero> Hero = Take(Heroes, Type))
    {
        Hero->Unit = FUnitId();
        Hero->Name = Name;
        Hero->Level = Level;
        Hero->Experience = Experience;
        Add(Candidates, std::move(*Hero));
    }
}


void FHeroRoster::Kill(EUnitType Type, const std::string & Name, int Level, int Experience)
{
    if(std::optional<FHero> Hero = Take(Heroes, Type))
    {
        Hero->Unit = FUnitId();
        Hero->Name = Name;
        Hero->Level = Level;
        Hero->Experience = Experience;
        Add(Dead, std::move(*Hero));
    }
}


void FHeroRoster::Lose(EUnitType Type)
{
    Take(Heroes, Type);
    Take(Candidates, Type);
    Take(Dead, Type);
}


bool FHeroRoster::IsValid() const
{
    std::vector<EUnitType> Types;
    for(const std::vector<FHero> * List : {&Heroes, &Candidates, &Dead})
    {
        for(const FHero & Hero : *List)
        {
            Types.push_back(Hero.Type);
        }
    }
    std::sort(Types.begin(), Types.end());
    const bool bIsInService = std::all_of(Heroes.begin(), Heroes.end(), [](const FHero & Hero) { return Hero.Unit.IsValid(); });
    return bIsInService && (Heroes.size() <= NUM_HERO_SLOTS) && (std::adjacent_find(Types.begin(), Types.end()) == Types.end());
}


void FHeroRoster::Serialize(FArchive & Archive)
{
    Archive << Heroes << Candidates << Dead;
    Archive.Require(IsValid());
}
