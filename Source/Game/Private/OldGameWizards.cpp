#include "OldGameWizards.h"

#include <algorithm>
#include <cstdint>

#include "OldGameBridge.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"

using namespace OldGameBridge;

namespace
{

FOldMagicIncome ToOld(const FMagicIncome & Income)
{
    return FOldMagicIncome{Income.Mana, Income.Research, Income.Skill};
}

} // namespace


void OldGameBridge::AddGold(int Player, int Amount)
{
    if(ToWizardId(Player).IsValid())
    {
        GetWizards().AddGold(ToWizardId(Player), static_cast<int16_t>(Amount));
    }
}


void OldGameBridge::AddMana(int Player, int Amount)
{
    if(ToWizardId(Player).IsValid())
    {
        GetWizards().AddMana(ToWizardId(Player), static_cast<int16_t>(Amount));
    }
}


void OldGameBridge::ExchangeGoldForMana(int Player, int Gold)
{
    GetWizards().ExchangeGoldForMana(ToWizardId(Player), Gold);
}


void OldGameBridge::ExchangeManaForGold(int Player, int Mana)
{
    GetWizards().ExchangeManaForGold(ToWizardId(Player), Mana);
}


int OldGameBridge::GetCastingSkill(int Player)
{
    return ToWizardId(Player).IsValid() ? GetWizards().GetCastingSkill(ToWizardId(Player)) : 0;
}


int OldGameBridge::GetCastingCostReduction(int Player, int Spell)
{
    return ToWizardId(Player).IsValid() ? GetWizards().GetCastingCostReduction(ToWizardId(Player), static_cast<ESpell>(Spell)) : 0;
}


int OldGameBridge::GetResearchBonus(int Player, int Spell)
{
    return GetWizards().GetResearchBonus(ToWizardId(Player), static_cast<ESpell>(Spell));
}


FOldMagicIncome OldGameBridge::GetMagicIncome(int Player)
{
    return ToOld(GetWizards().GetMagicIncome(ToWizardId(Player), ReadMagicIncomeInput(ToWizardId(Player))));
}


int OldGameBridge::GetResearchPoints(int Player)
{
    // Those who ask show or compare spells, and the original does that for a banished wizard as well.
    FMagicIncomeInput Input = ReadMagicIncomeInput(ToWizardId(Player));
    Input.bIsBanished = false;
    return GetWizards().GetResearchPoints(ToWizardId(Player), Input);
}


void OldGameBridge::UpdateMagicPower()
{
    GetWizards().UpdatePower(ReadPowerInput());
}


void OldGameBridge::ApplyGoldIncome()
{
    for(const FWizardId Wizard : GetWizards().GetAll())
    {
        GetWizards().ApplyGoldIncome(Wizard, GetWizards().GetGoldIncome(ReadGoldIncomeInput(Wizard)));
    }
}


void OldGameBridge::ApplyMagicIncome()
{
    FMagicIncome Income;
    for(const FWizardId Wizard : GetWizards().GetAll())
    {
        // Original bug: a banished wizard gets the income of the wizard before.
        const FMagicIncomeInput Input = ReadMagicIncomeInput(Wizard);
        if(!Input.bIsBanished)
        {
            Income = GetWizards().GetMagicIncome(Wizard, Input);
        }
        GetWizards().ApplyMagicIncome(Wizard, Income);

        // The research belongs to Spells later.
        s_WIZARD & Old = _players[ToPlayerIndex(Wizard)];
        Old.research_cost_remaining = static_cast<uint16_t>(std::max(Old.research_cost_remaining - Income.Research, 0));
    }
}


void OldGameBridge::PayUpkeep(int Player, int Gold, int Mana)
{
    GetWizards().PayUpkeep(ToWizardId(Player), Gold, Mana);
}


void OldGameBridge::LimitReserves()
{
    GetWizards().LimitReserves();
}
