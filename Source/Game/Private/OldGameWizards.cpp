#include "OldGameWizards.h"

#include <algorithm>
#include <cstdint>

#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameUnits.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"

using namespace OldGameBridge;

namespace
{

FOldMagicIncome ToOld(const FMagicIncome & Income)
{
    return FOldMagicIncome{Income.Mana, Income.Research, Income.Skill};
}


// Computer players pay less, and each kind of upkeep is rounded down alone.
int16_t ApplyDifficulty(int Player, int Upkeep)
{
    const int Percent = (Player == HUMAN_PLAYER_IDX) ? 100 : static_cast<int>(difficulty_modifiers_table[_difficulty].maintenance);
    return static_cast<int16_t>((Percent * Upkeep) / 100);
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


FOldIncome OldGameBridge::GetIncome(int Player)
{
    const FWizardId Wizard = ToWizardId(Player);
    if(!Wizard.IsValid())
    {
        return {};
    }
    if((g_timestop_player_num - 1) == Player)
    {
        return {0, 0, -200};
    }
    constexpr int GoldPerNoble = 10;
    const FTownTotals Towns = GetSession().GetTowns().GetTotals(Wizard);
    const FArmyTotals Army = CreateUnits()->GetTotals(Wizard);

    // The original has 16 bits for each sum, also on the way.
    FOldIncome Income;
    Income.Food = static_cast<int16_t>(Towns.SpareFood - ApplyDifficulty(Player, Army.NormalUnits));
    const int Gold = Towns.Gold + (Army.NobleHeroes * GoldPerNoble) + (std::max<int>(Income.Food, 0) / 2);
    Income.Gold = static_cast<int16_t>(Gold - ApplyDifficulty(Player, GetArmyGoldUpkeep(Player)));
    Income.Mana = static_cast<int16_t>(GetMagicIncome(Player).Mana - ApplyDifficulty(Player, GetManaUpkeep(Player)));
    return Income;
}


int16_t OldGameBridge::GetManaUpkeep(int Player)
{
    const FWizardId Wizard = ToWizardId(Player);
    if(!Wizard.IsValid())
    {
        return 0;
    }
    const int Mana = GetArmyManaUpkeep(Player) + GetSession().GetTowns().GetEnchantmentUpkeep(Wizard)
        + Player_Overland_Enchantments_Upkeep(static_cast<int16_t>(Player));
    const bool bIsChanneler = (_players[Player].channeler > 0);
    return static_cast<int16_t>(static_cast<int16_t>(Mana) / (bIsChanneler ? 2 : 1));
}


int16_t OldGameBridge::GetTownEnchantmentUpkeep(int Slot, int Player)
{
    return static_cast<int16_t>(GetSession().GetTowns().GetEnchantmentUpkeep(ToTownId(Slot), ToWizardId(Player)));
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
