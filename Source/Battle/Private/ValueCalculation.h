#ifndef BATTLE_VALUE_CALCULATION_H
#define BATTLE_VALUE_CALCULATION_H

#include <cstdint>

#include "BattleState.h"
#include "StaticData.h"

// Calculates the values of one unit.
//
// Race, abilities, immunities, move flags, attributes, the type of the ranged attack and the bonus of the weapons are only added to.
// Original bug: they stay for the rest of the battle, also when the enchantment they came from is gone.
class UValueCalculation
{
public:
    UValueCalculation(FBattleUnit & InUnit, const FUnitTypeInfo & InInfo, const FBattleWorld & InWorld);

    // What the unit has without a battle: level, abilities, items, and enchantments of the map
    void CalculateBase();
    void CalculateBaseHits();

    // What the battle adds, after CalculateBase()
    void AddBattle(const FBattleState & State);

private:
    void Reset();
    void AddLevel();
    void AddHeroLevel(int Level);
    void AddNormalLevel(int Level);
    void AddLuck();
    void AddHeroAbilities();
    void AddItems();
    void AddItem(const FItem & Item);
    void AddItemAttack(const FItem & Item, int & Strength, int & Bonus, int & ToHit, uint32_t & Attributes, bool bAddsGiantStrength);
    void AddWeapons();
    void AddChaosSurge();
    void AddHolyWeapon(uint32_t Enchantments);
    void AddMagicOfBody();

    void AddEnchantments(uint32_t Enchantments);
    void AddAbilitiesOf(uint32_t Enchantments);
    void AddBlackChannels();
    void AddFlameBlade();
    void AddGiantStrength();
    void AddEldritchWeapon();
    void AddLionHeart();
    void AddUndead();
    void AddChaosChannels();
    void AddBerserk();

    void AddNode(int Node);
    void AddLeaders(const FBattleSide & Side);
    void AddItemHaste();
    void AddPrayer(const FBattleSide & Side);
    void AddLightAndDarkness(const FBattleState & State);
    void AddMetalFires();
    void AddWarpReality();
    void AddBlackPrayer();
    void AddEffects();
    void AddWarps();
    void AddShatter();
    void AddBattleHits(FWizardId Controller);
    int CalculateHits(uint32_t Enchantments, int Level) const;

    // Those with "Existing" do nothing for a unit without that attack.
    void AddToMelee(int Amount);
    void AddToRanged(int Amount);
    void AddToExistingMelee(int Amount);
    void AddToExistingRanged(int Amount);
    void AddToDefense(int Amount);
    void AddToResistance(int Amount);
    void Weaken(int Melee, int Ranged, int Defense, int Resistance);
    void MakeWeaponMagic();

    bool IsThrower() const { return Values.RangedType == srat_Thrown; }
    bool HasMissilesOrThrows() const;
    bool HasBouldersMissilesOrThrows() const;
    bool HasEffect(uint32_t Effect) const { return (Unit.Effects & Effect) != 0; }

    FBattleUnit & Unit;
    FBattleValues & Values;
    const FUnitTypeInfo & Info;
    const FBattleWorld & World;
};

#endif // BATTLE_VALUE_CALCULATION_H
