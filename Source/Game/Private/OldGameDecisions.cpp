#include "OldGameDecisions.h"

#include "Fields.h"
#include "Fonts.h"
#include "GENDRAW.h"
#include "Graphics.h"
#include "LBX_Load.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_SET.h"
#include "SOUND.h"
#include "CITYCALC.h"
#include "Combat.h"
#include "HIRE.h"
#include "ItemMake.h"
#include "Lair.h"
#include "MainScr.h"
#include "MainScr_Maps.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameHeroes.h"
#include "Spellbook.h"
#include "AIDUDES.h"
#include "Mouse.h"

namespace OldGameBridge
{

namespace
{

// The old windows ask a person.
class FPersonAtTheScreen final : public IDecisionMaker
{
public:
    bool EnterLair(const FLairQuestion & Question) override
    {
        if(magic_set.event_music == ST_TRUE)
        {
            const SAMB_ptr Music = LBX_Reload(music_lbx_file__ovr083, MUSIC_Site_Discovery, SND_Music_Segment);
            Play_Sound(Music, lbxload_entry_length);
        }
        const bool bEnters = Do_Lair_Confirm(Question);
        Play_Background_Music();
        if(!Question.Guard)
        {
            ShowMapBehindWindow();      // after a battle FightGuards() does it
        }
        return bEnters;
    }

    bool AcceptPrisoner(const FPrisonerQuestion & Question) override
    {
        Set_Draw_Active_Stack_Always();
        const bool bAccepts = (Hire_Hero_Popup(static_cast<int16_t>(ToIndex(Question.Hero)), 2, 0) == ST_TRUE);
        Reset_Draw_Active_Stack();
        return bAccepts;
    }

    bool BuyItem(const FItemOffer & Offer) override
    {
        return AskWithWindow([&Offer] { return Merchant_Popup(ToItemSlot(Offer.Item.Id), static_cast<int16_t>(Offer.Cost)); });
    }

    bool HireMercenaries(const FMercenaryOffer & Offer) override
    {
        return AskWithWindow([&Offer]
        {
            return Hire_Merc_Popup(static_cast<int16_t>(ToIndex(Offer.Type)), static_cast<int16_t>(Offer.Count), static_cast<int16_t>(Offer.Level),
                static_cast<int16_t>(Offer.Cost));
        });
    }

    bool HireHero(const FHeroOffer & Offer) override
    {
        return AskWithWindow([&Offer] { return Hire_Hero_Popup(static_cast<int16_t>(ToIndex(Offer.Hero)), 0, static_cast<int16_t>(Offer.Cost)); });
    }

    std::string NameHero(const FHeroNameQuestion & Question) override
    {
        char Name[LEN_HERO_NAME] = "";
        stu_strcpy(Name, Question.Name.c_str());
        Name_Hero_Popup(Name);
        return Name;
    }

private:
    // At the end of a turn the mouse is an hourglass.
    template<typename FWindow>
    static bool AskWithWindow(const FWindow & Window)
    {
        Set_Mouse_List(1, mouse_list_default);
        const bool bAccepts = (Window() == ST_TRUE);
        Set_Mouse_List(1, mouse_list_hourglass);
        return bAccepts;
    }
};


// Computer players look at the guards before they move, so they always enter. They never take a prisoner.
class FOldComputerPlayer final : public IDecisionMaker
{
public:
    explicit FOldComputerPlayer(int InPlayer) : Player(InPlayer) {}

    bool EnterLair(const FLairQuestion &) override { return true; }
    bool AcceptPrisoner(const FPrisonerQuestion &) override { return false; }
    bool BuyItem(const FItemOffer &) override { return false; }
    bool HireMercenaries(const FMercenaryOffer & Offer) override
    {
        return AI_Accept_Mercenaries(static_cast<int16_t>(Player), static_cast<int16_t>(Offer.Cost)) == ST_TRUE;
    }
    bool HireHero(const FHeroOffer & Offer) override
    {
        return AI_Accept_Hero(static_cast<int16_t>(Player), static_cast<int16_t>(Offer.Cost)) == ST_TRUE;
    }
    std::string NameHero(const FHeroNameQuestion & Question) override { return Question.Name; }

private:
    int Player;
};

} // namespace


std::unique_ptr<IDecisionMaker> MakeDecisionMaker(int Player)
{
    if(Player == HUMAN_PLAYER_IDX)
    {
        return std::make_unique<FPersonAtTheScreen>();
    }
    return std::make_unique<FOldComputerPlayer>(Player);
}

} // namespace OldGameBridge
