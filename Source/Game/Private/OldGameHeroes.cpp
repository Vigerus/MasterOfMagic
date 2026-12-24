#include "OldGameHeroes.h"

#include <optional>
#include <string>

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "stu_compat.h"

#include "CITYCALC.h"
#include "NEXTTURN.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"

namespace OldGameBridge
{

bool AreHeroesInStep()
{
    // The window knows name and experience only for dead heroes of the person.
    const auto IsSame = [](FWizardId Wizard, EUnitType Type)
    {
        FHero Hero = GetSession().GetHeroes().Get(Wizard, Type);
        if((ToPlayerIndex(Wizard) != HUMAN_PLAYER_IDX) || (Hero.State != EHeroState::Dead))
        {
            Hero.Name.clear();
            Hero.Experience = 0;
        }
        return Hero == ReadHero(Wizard, Type);
    };
    for(const FWizardId Wizard : GetWizards().GetAll())
    {
        for(int Type = 0; Type < NUM_HERO_TYPES; Type++)
        {
            if(!IsSame(Wizard, static_cast<EUnitType>(Type)))
            {
                return false;
            }
        }
    }
    return true;
}


int16_t PickRandomHero(int Player, bool bIsFree, int Class)
{
    if((_units + 1) >= MAX_UNIT_COUNT)
    {
        return ST_UNDEFINED;
    }
    const std::optional<EUnitType> Hero = GetSession().GetHeroes().PickRandom(ToWizardId(Player), static_cast<IHeroes::EClass>(Class), bIsFree,
        Player_Fame(static_cast<int16_t>(Player)));
    return Hero ? static_cast<int16_t>(ToIndex(*Hero)) : static_cast<int16_t>(ST_UNDEFINED);
}


int CountDeadHeroes(int Player)
{
    return static_cast<int>(GetSession().GetHeroes().GetDead(ToWizardId(Player)).size());
}


void SetHeroGone(int Player, int UnitType)
{
    const FWizardId Wizard = ToWizardId(Player);
    const EUnitType Type = static_cast<EUnitType>(UnitType);
    FHero Hero = GetSession().GetHeroes().Get(Wizard, Type);
    Hero.State = EHeroState::Gone;
    Hero.Level = 0;
    ChangeHero(Wizard, Type, Hero);
}


void SetHeroLost(int Player, int UnitType, int Level, int Experience, const char * Name)
{
    const FWizardId Wizard = ToWizardId(Player);
    const EUnitType Type = static_cast<EUnitType>(UnitType);
    FHero Hero = GetSession().GetHeroes().Get(Wizard, Type);
    // Original bug: the level is never negative, so nobody is dead. He offers himself again, and Resurrection finds nobody.
    Hero.State = (Level < 0) ? EHeroState::Dead : EHeroState::Free;
    Hero.Level = (Level < 0) ? (-Level - 1) : Level;
    Hero.Name = Name;
    Hero.Experience = Experience;
    ChangeHero(Wizard, Type, Hero);
    if(Player == HUMAN_PLAYER_IDX)
    {
        hero_names_table[UnitType].experience_points = static_cast<int16_t>(Experience);
        stu_strcpy(hero_names_table[UnitType].name, Name);
    }
}


void LimitHeroLevel(int Player, int UnitType, int Limit)
{
    const FWizardId Wizard = ToWizardId(Player);
    const EUnitType Type = static_cast<EUnitType>(UnitType);
    FHero Hero = GetSession().GetHeroes().Get(Wizard, Type);
    if((Hero.State == EHeroState::Free) && (Hero.Level > Limit))
    {
        Hero.Level = Limit;
        ChangeHero(Wizard, Type, Hero);
    }
}


void SetHeroName(int UnitType, const char * Name)
{
    const FWizardId Wizard = ToWizardId(HUMAN_PLAYER_IDX);
    const EUnitType Type = static_cast<EUnitType>(UnitType);
    FHero Hero = GetSession().GetHeroes().Get(Wizard, Type);
    Hero.Name = Name;
    ChangeHero(Wizard, Type, Hero);
    stu_strcpy(hero_names_table[UnitType].name, Name);
}

} // namespace OldGameBridge
