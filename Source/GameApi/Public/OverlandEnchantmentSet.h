#ifndef GAMEAPI_OVERLAND_ENCHANTMENT_SET_H
#define GAMEAPI_OVERLAND_ENCHANTMENT_SET_H

#include <algorithm>
#include <utility>
#include <vector>

#include "GameIds.h"
#include "OverlandEnchantments.h"

// Which wizard keeps which overland enchantment. It belongs to Spells; the modules that Spells depends on get it passed in.
class FOverlandEnchantmentSet
{
public:
    // Always false for monsters (no wizard).
    bool Has(FWizardId Wizard, EOverlandEnchantment Enchantment) const
    {
        return std::find(Active.begin(), Active.end(), std::pair(Wizard, Enchantment)) != Active.end();
    }

    // How many wizards keep it
    int Count(EOverlandEnchantment Enchantment) const
    {
        return static_cast<int>(std::count_if(Active.begin(), Active.end(), [Enchantment](const auto & Entry) { return Entry.second == Enchantment; }));
    }

    void Add(FWizardId Wizard, EOverlandEnchantment Enchantment)
    {
        if(Wizard.IsValid() && !Has(Wizard, Enchantment))
        {
            Active.emplace_back(Wizard, Enchantment);
        }
    }

    void Remove(FWizardId Wizard, EOverlandEnchantment Enchantment)
    {
        Active.erase(std::remove(Active.begin(), Active.end(), std::pair(Wizard, Enchantment)), Active.end());
    }

private:
    std::vector<std::pair<FWizardId, EOverlandEnchantment>> Active;
};

#endif // GAMEAPI_OVERLAND_ENCHANTMENT_SET_H
