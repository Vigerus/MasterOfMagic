#include "BattleText.h"

#include <cstddef>
#include <sstream>

namespace
{

class FDifference
{
public:
    void Add(const char * Name, int64_t New, int64_t Old)
    {
        if(New != Old)
        {
            Text << Name << ": new " << New << ", old " << Old << "\n";
        }
    }

    void Add(const char * Name, const FDamage & New, const FDamage & Old)
    {
        Text << ((New == Old) ? "" : Name) << ((New == Old) ? "" : ": the damage differs\n");
        Add("  Normal", New.Normal, Old.Normal);
        Add("  Drained", New.Drained, Old.Drained);
        Add("  Irreversible", New.Irreversible, Old.Irreversible);
    }

    void Add(const char * Name, const FValueChange & New, const FValueChange & Old)
    {
        Text << ((New == Old) ? "" : Name) << ((New == Old) ? "" : " differs\n");
        Add("  Melee", New.Melee, Old.Melee);
        Add("  Ranged", New.Ranged, Old.Ranged);
        Add("  Defense", New.Defense, Old.Defense);
        Add("  Resistance", New.Resistance, Old.Resistance);
        Add("  Hits", New.Hits, Old.Hits);
    }

    void Add(const FBattleValues & New, const FBattleValues & Old)
    {
        Add("Melee", New.Melee, Old.Melee);
        Add("Ranged", New.Ranged, Old.Ranged);
        Add("RangedType", New.RangedType, Old.RangedType);
        Add("Defense", New.Defense, Old.Defense);
        Add("Resistance", New.Resistance, Old.Resistance);
        Add("Hits", New.Hits, Old.Hits);
        Add("ToHit", New.ToHit, Old.ToHit);
        Add("MeleeToHit", New.MeleeToHit, Old.MeleeToHit);
        Add("RangedToHit", New.RangedToHit, Old.RangedToHit);
        Add("ToBlock", New.ToBlock, Old.ToBlock);
        Add("Race", ToIndex(New.Race), ToIndex(Old.Race));
        Add("WeaponBonus", New.WeaponBonus, Old.WeaponBonus);
        Add("SpecialStrength", New.SpecialStrength, Old.SpecialStrength);
        Add("PoisonStrength", New.PoisonStrength, Old.PoisonStrength);
        Add("MaxMana", New.MaxMana, Old.MaxMana);
        Add("MoveFlags", New.MoveFlags, Old.MoveFlags);
        Add("Abilities", New.Abilities, Old.Abilities);
        Add("Immunities", New.Immunities, Old.Immunities);
        Add("SpellAbilities", New.SpellAbilities, Old.SpellAbilities);
        Add("Attributes", New.Attributes, Old.Attributes);
        Add("MeleeAttributes", New.MeleeAttributes, Old.MeleeAttributes);
        Add("RangedAttributes", New.RangedAttributes, Old.RangedAttributes);
        Add("ItemEnchantments", New.ItemEnchantments, Old.ItemEnchantments);
        Add("Bonus", New.Bonus, Old.Bonus);
        Add("Penalty", New.Penalty, Old.Penalty);
    }

    std::string Get() const { return Text.str(); }

private:
    std::ostringstream Text;
};

} // namespace


std::string BattleFakes::DescribeDifference(const FBattleUnit & Unit, const FBattleUnit & Old)
{
    FBattleUnit New = Unit;
    if(!Old.Source.Id.IsValid() && (Old.State != EBattleUnitState::Active))
    {
        New.Source.Id = FUnitId();      // the old code takes the dead off the map at once
    }
    if(New == Old)
    {
        return {};
    }
    FDifference Difference;
    Difference.Add("Source differs", (New.Source == Old.Source) ? 0 : 1, 0);
    Difference.Add("Controller", New.Controller.GetValue(), Old.Controller.GetValue());
    Difference.Add("State", static_cast<int>(New.State), static_cast<int>(Old.State));
    Difference.Add("Square", static_cast<int64_t>(New.Square.ToIndex()), static_cast<int64_t>(Old.Square.ToIndex()));
    Difference.Add("Target", static_cast<int64_t>(New.Target.ToIndex()), static_cast<int64_t>(Old.Target.ToIndex()));
    Difference.Add("Figures", New.Figures, Old.Figures);
    Difference.Add("FrontDamage", New.FrontDamage, Old.FrontDamage);
    Difference.Add("Damage", New.Damage, Old.Damage);
    Difference.Add("ExtraHits", New.ExtraHits, Old.ExtraHits);
    Difference.Add("MovesLeft", New.MovesLeft, Old.MovesLeft);
    Difference.Add("Ammo", New.Ammo, Old.Ammo);
    Difference.Add("Mana", New.Mana, Old.Mana);
    Difference.Add("ItemCharges", New.ItemCharges, Old.ItemCharges);
    Difference.Add("WebHits", New.WebHits, Old.WebHits);
    Difference.Add("AttackCount", New.AttackCount, Old.AttackCount);
    Difference.Add("Confusion", New.Confusion, Old.Confusion);
    Difference.Add("Enchantments", New.Enchantments, Old.Enchantments);
    Difference.Add("Effects", New.Effects, Old.Effects);
    Difference.Add(New.Values, Old.Values);
    return "type " + std::to_string(ToIndex(New.Source.Type)) + "\n" + Difference.Get();
}


std::string BattleFakes::DescribeDifference(const FBattleState & New, const FBattleState & Old)
{
    std::string Text;
    if(New.Units.size() != Old.Units.size())
    {
        return "not the same number of units";
    }
    for(size_t Index = 0; Index < New.Units.size(); Index++)
    {
        const std::string Unit = DescribeDifference(New.Units[Index], Old.Units[Index]);
        Text += Unit.empty() ? "" : ("unit " + std::to_string(Index) + ", " + Unit);
    }
    for(size_t Side = 0; Side < New.Sides.size(); Side++)
    {
        FDifference Difference;
        for(size_t Enchantment = 0; Enchantment < New.Sides[Side].Enchantments.size(); Enchantment++)
        {
            Difference.Add(("enchantment " + std::to_string(Enchantment)).c_str(), New.Sides[Side].Enchantments[Enchantment], Old.Sides[Side].Enchantments[Enchantment]);
        }
        Difference.Add("Leadership", New.Sides[Side].Leadership, Old.Sides[Side].Leadership);
        Difference.Add("HolyBonus", New.Sides[Side].HolyBonus, Old.Sides[Side].HolyBonus);
        Difference.Add("ResistanceToAll", New.Sides[Side].ResistanceToAll, Old.Sides[Side].ResistanceToAll);
        Text += Difference.Get().empty() ? "" : ("side " + std::to_string(Side) + "\n" + Difference.Get());
    }
    return Text + ((New.Field == Old.Field) ? "" : "the field differs\n");
}
