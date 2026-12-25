#include "ValueCalculation.h"

#include <algorithm>

#include "BattleHelpers.h"

namespace
{

struct FItemEnchantment
{
    uint32_t Power;                 // IP_
    uint32_t Enchantment;           // UE_
};

constexpr FItemEnchantment ItemEnchantments[] =
{
    {IP_CLOAK_OF_FEAR, UE_CLOAK_OF_FEAR},
    {IP_WRAITH_FORM, UE_WRAITH_FORM},
    {IP_REGENERATION, UE_REGENERATION},
    {IP_PATHFINDING, UE_PATH_FINDING},
    {IP_WATER_WALKING, UE_WATER_WALKING},
    {IP_RESIST_ELEMENTS, UE_RESIST_ELEMENTS},
    {IP_ELEMENTAL_ARMOUR, UE_ELEMENTAL_ARMOR},
    {IP_ENDURANCE, UE_ENDURANCE},
    {IP_INVISIBILITY, UE_INVISIBILITY},
    {IP_FLIGHT, UE_FLIGHT},
    {IP_RESIST_MAGIC, UE_RESIST_MAGIC},
    {IP_GUARDIAN_WIND, UE_GUARDIAN_WIND},
    {IP_MAGIC_IMMUNITY, UE_MAGIC_IMMUNITY},
    {IP_TRUE_SIGHT, UE_TRUE_SIGHT},
    {IP_BLESS, UE_BLESS},
    {IP_LION_HEART, UE_LION_HEART},
    {IP_PLANAR_TRAVEL, UE_PLANAR_TRAVEL},
    {IP_RIGHTEOUSNESS, UE_RIGHTEOUSNESS},
    {IP_INVULNERABILITY, UE_INVULNERABILITY},
    {IP_HOLY_AVENGER, UE_BLESS}
};

struct FItemAttribute
{
    uint32_t Power;                 // IP_
    uint32_t Attribute;             // Att_
};

constexpr FItemAttribute ItemAttributes[] =
{
    {IP_VAMPIRIC, Att_LifeSteal},
    {IP_LIGHTNING, Att_ArmorPrc},
    {IP_DESTRUCTION, Att_Destruct},
    {IP_CHAOS, Att_DoomDmg},
    {IP_DEATH, Att_DthTouch},
    {IP_POWER_DRAIN, Att_PwrDrain},
    {IP_HOLY_AVENGER, Att_DsplEvil},
    {IP_PHANTASMAL, Att_Illusion},
    {IP_STONING, Att_StnTouch}
};

constexpr int FlamingStrength = 3;
constexpr int BerserkDefense = -20;
constexpr int BreathStrength = 2;


uint32_t GetEnchantmentsOf(const FItem & Item)
{
    uint32_t Result = 0;
    for(const FItemEnchantment & Entry : ItemEnchantments)
    {
        Result |= Has(Item.Powers, Entry.Power) ? Entry.Enchantment : 0;
    }
    return Result;
}


uint32_t GetAttributesOf(const FItem & Item)
{
    uint32_t Result = 0;
    for(const FItemAttribute & Entry : ItemAttributes)
    {
        Result |= Has(Item.Powers, Entry.Power) ? Entry.Attribute : 0;
    }
    return Result;
}


void AddWithBonus(int & Value, int & Bonus, int Amount)
{
    Value = ToSignedByte(Value + Amount);
    Bonus = ToSignedByte(Bonus + Amount);
}


void TakeWithPenalty(int & Value, int & Penalty, int Amount)
{
    Value = ToSignedByte(Value - Amount);
    Penalty = ToSignedByte(Penalty + Amount);
}


void AddTo(int & Value, int Amount)
{
    Value = ToSignedByte(Value + Amount);
}


void AddToExisting(int & Value, int Amount)
{
    if(Value > 0)
    {
        AddTo(Value, Amount);
    }
}


int GetHitsForLevel(int Level, bool bIsHero)
{
    return bIsHero ? std::clamp(Level, 0, UNIT_LEVEL_MAX) : (((Level >= UL_ELITE) ? 1 : 0) + std::clamp(Level - 4, 0, 4));
}


ERace GetRaceOfNode(int Node)
{
    switch(Node)
    {
        case cnt_Sorcery: return ERace::Sorcery;
        case cnt_Nature: return ERace::Nature;
        case cnt_Chaos: return ERace::Chaos;
        default: return ERace::Count;
    }
}

} // namespace


UValueCalculation::UValueCalculation(FBattleUnit & InUnit, const FUnitTypeInfo & InInfo, const FBattleWorld & InWorld)
    : Unit(InUnit)
    , Values(InUnit.Values)
    , Info(InInfo)
    , World(InWorld)
{
}


void UValueCalculation::CalculateBase()
{
    Reset();
    AddLevel();
    if(Has(Values.Immunities, USA_LUCKY))
    {
        AddLuck();
    }
    if(Unit.Source.Hero)
    {
        MakeWeaponMagic();
        AddHeroAbilities();
        AddItems();
    }
    const uint32_t Enchantments = Values.ItemEnchantments | Unit.Source.Enchantments;
    AddWeapons();
    AddChaosSurge();
    AddHolyWeapon(Enchantments);
    AddMagicOfBody();
    AddEnchantments(Enchantments);
}


void UValueCalculation::Reset()
{
    Values.Melee = Info.Melee;
    Values.Ranged = Info.Ranged;
    Values.Defense = Info.Defense;
    Values.Resistance = Info.Resistance;
    Values.ToHit = Info.ToHit;
    Values.MeleeToHit = 0;
    Values.RangedToHit = 0;
    Values.ToBlock = 0;
    Values.Bonus = {};
    Values.Penalty = {};
    if(Has(Values.Immunities, USA_CASTER_40))
    {
        Values.MaxMana = 40;
    }
    if(Has(Values.Immunities, USA_CASTER_20))
    {
        Values.MaxMana = 20;
    }
}


void UValueCalculation::AddLevel()
{
    const bool bHasHeroism = Has(Unit.Source.Enchantments | Unit.Enchantments, UE_HEROISM);
    const int Level = bHasHeroism ? std::max(Unit.Source.Level, UL_ELITE) : Unit.Source.Level;
    if(Unit.Source.Hero)
    {
        AddHeroLevel(std::clamp(Level, 0, UNIT_LEVEL_MAX));
    }
    else
    {
        AddNormalLevel(std::clamp(Level, 0, UL_CHAMPION));
    }
}


void UValueCalculation::AddHeroLevel(int Level)
{
    AddToExisting(Values.Melee, Level);
    AddToExisting(Values.Ranged, Level);
    AddTo(Values.Resistance, Level);
    AddTo(Values.Defense, (Level + 1) / 2);
    AddTo(Values.ToHit, (Level + 1) / 3);
}


void UValueCalculation::AddNormalLevel(int Level)
{
    AddToExisting(Values.Melee, (Level + 1) / 2);
    AddToExisting(Values.Ranged, (Level + 1) / 2);
    AddTo(Values.Resistance, Level);
    AddTo(Values.Defense, Level / 2);
    AddTo(Values.ToHit, std::max(Level - 2, 0));
}


void UValueCalculation::AddLuck()
{
    AddTo(Values.ToHit, 1);
    AddTo(Values.ToBlock, 1);
    AddToResistance(1);
}


// Original bug: Heroism raises the level, but not these.
void UValueCalculation::AddHeroAbilities()
{
    const FBattleHero & Hero = *Unit.Source.Hero;
    const int Normal = Unit.Source.Level + 1;
    const int Super = (Normal * 3) / 2;
    const auto GetStrength = [&](uint32_t Ability, uint32_t SuperAbility)
    {
        return (Has(Hero.Abilities, Ability) ? Normal : 0) + (Has(Hero.Abilities, SuperAbility) ? Super : 0);
    };

    AddTo(Values.Defense, GetStrength(HSA_AGILITY, HSA_AGILITY2));
    AddTo(Values.ToHit, Has(Hero.Abilities, HSA_BLADEMASTER) ? (Normal / 2) : 0);
    AddTo(Values.ToHit, Has(Hero.Abilities, HSA_BLADEMASTER2) ? ((Normal * 3) / 4) : 0);
    AddTo(Values.Melee, GetStrength(HSA_MIGHT, HSA_MIGHT2));
    if(IsMagicShooter(Unit))
    {
        AddTo(Values.Ranged, GetStrength(HSA_ARCANE_POWER, HSA_ARCANE_POWER2));
    }
    // Original bug: a strong hero gets more than 255 and starts again at 0.
    Values.MaxMana = (Hero.CastingSkill > 0) ? ToUnsignedByte(((Hero.CastingSkill + 1) * Normal * 5) / 2) : 0;
    if(Has(Hero.Abilities, HSA_LUCKY))
    {
        AddLuck();
    }
}


void UValueCalculation::AddItems()
{
    Values.ItemEnchantments = 0;
    Values.MeleeAttributes = 0;
    Values.RangedAttributes = 0;
    for(const std::optional<FItem> & Item : Unit.Source.Hero->Items)
    {
        if(Item)
        {
            AddItem(*Item);
        }
    }
}


void UValueCalculation::AddItem(const FItem & Item)
{
    Values.ItemEnchantments |= GetEnchantmentsOf(Item);
    if(Item.Type == it_Shield)
    {
        Values.Abilities |= UA_LARGESHIELD;
    }
    if(Values.MaxMana > 0)
    {
        Values.MaxMana = ToUnsignedByte(Values.MaxMana + Item.SpellSkill);
    }
    AddToDefense(Item.Defense);
    AddToResistance(Item.Resistance);

    const bool bIsMisc = (Item.Type == it_Misc);
    if((Item.Type <= it_Axe) || bIsMisc)
    {
        AddItemAttack(Item, Values.Melee, Values.Bonus.Melee, Values.MeleeToHit, Values.MeleeAttributes, true);
    }
    const bool bIsForMissiles = (Item.Type == it_Bow) && (GetRangedGroup(Unit) == rag_Missile);
    const bool bIsForMagic = ((Item.Type == it_Staff) || (Item.Type == it_Wand)) && IsMagicShooter(Unit);
    const bool bIsThrown = (Item.Type == it_Axe) && IsThrower();
    if(bIsForMissiles || bIsForMagic || bIsThrown || bIsMisc)
    {
        AddItemAttack(Item, Values.Ranged, Values.Bonus.Ranged, Values.RangedToHit, Values.RangedAttributes, bIsThrown);
    }
}


void UValueCalculation::AddItemAttack(const FItem & Item, int & Strength, int & Bonus, int & ToHit, uint32_t & Attributes, bool bAddsGiantStrength)
{
    AddWithBonus(Strength, Bonus, Item.Attack);
    AddTo(ToHit, Item.ToHit);
    AddWithBonus(Strength, Bonus, Has(Item.Powers, IP_FLAMING) ? FlamingStrength : 0);
    AddWithBonus(Strength, Bonus, (bAddsGiantStrength && Has(Item.Powers, IP_GIANT_STRENGTH)) ? 1 : 0);
    Attributes |= GetAttributesOf(Item);
}


void UValueCalculation::AddWeapons()
{
    const int Weapons = Unit.Source.Weapons;
    if(Weapons == wq_Normal)
    {
        return;
    }
    const int Quality = Weapons - wq_Magic;
    if(Values.Melee > 0)
    {
        AddToMelee(Quality);
        AddTo(Values.MeleeToHit, 1);
    }
    if(HasBouldersMissilesOrThrows())
    {
        AddToRanged(Quality);
        AddTo(Values.RangedToHit, 1);
    }
    AddToDefense(Quality);
    Values.WeaponBonus = Weapons + 1;
}


void UValueCalculation::AddChaosSurge()
{
    if(World.bHasChaosSurge && (Values.Race == ERace::Chaos))
    {
        AddToExistingRanged(2);
        AddToExistingMelee(2);
    }
}


// Original bug: does nothing when it is cast in the battle.
void UValueCalculation::AddHolyWeapon(uint32_t Enchantments)
{
    const bool bHasHolyArms = World.Enchantments.Has(Unit.Source.Owner, EOverlandEnchantment::HolyArms)
        && !Has(Values.Abilities, UA_FANTASTIC) && !Has(Unit.Source.Mutations, UM_UNDEAD);
    if(!bHasHolyArms && !Has(Enchantments, UE_HOLY_WEAPON))
    {
        return;
    }
    Unit.Enchantments |= UE_HOLY_WEAPON;
    AddTo(Values.MeleeToHit, 1);
    if(HasBouldersMissilesOrThrows())
    {
        AddTo(Values.RangedToHit, 1);
    }
    MakeWeaponMagic();
}


void UValueCalculation::AddMagicOfBody()
{
    // Original bug: units of races above Troll, like settlers of any race, have magic weapons, too.
    if(Has(Values.Abilities, UA_FANTASTIC) || (Values.Race > ERace::Troll))
    {
        MakeWeaponMagic();
    }
    if(Has(Values.Abilities, UA_NONCORPOREAL))
    {
        Values.MoveFlags |= MV_SWIMMING;
    }
}


// The order matters: some of it depends on the race or the attack that something before has changed.
void UValueCalculation::AddEnchantments(uint32_t Enchantments)
{
    AddAbilitiesOf(Enchantments);
    AddUndead();
    if(Has(Enchantments, UE_BLACK_CHANNELS))
    {
        AddBlackChannels();
    }
    if(Has(Enchantments, UE_IRON_SKIN))
    {
        AddToDefense(5);
    }
    else if(Has(Enchantments, UE_STONE_SKIN))
    {
        AddToDefense(1);
    }
    if(Has(Enchantments, UE_FLAME_BLADE))
    {
        AddFlameBlade();
    }
    if(Has(Enchantments, UE_GIANT_STRENGTH))
    {
        AddGiantStrength();
    }
    if(Has(Enchantments, UE_ELDRITCH_WEAPON))
    {
        AddEldritchWeapon();
    }
    AddChaosChannels();
    if(Has(Enchantments, UE_LION_HEART))
    {
        AddLionHeart();
    }
    if(Has(Enchantments, UE_HOLY_ARMOR))
    {
        AddToDefense(2);
    }
    if(Values.Race == ERace::Death)
    {
        Values.Immunities |= USA_IMMUNITY_DEATH;
    }
    if(Has(Enchantments, UE_BERSERK))
    {
        AddBerserk();
    }
}


void UValueCalculation::AddAbilitiesOf(uint32_t Enchantments)
{
    if(Has(Enchantments, UE_WATER_WALKING))
    {
        Values.MoveFlags |= MV_SWIMMING;
    }
    if(Has(Enchantments, UE_FLIGHT))
    {
        Values.MoveFlags |= MV_FLYING;
    }
    if(Has(Enchantments, UE_TRUE_SIGHT))
    {
        Values.Immunities |= USA_IMMUNITY_ILLUSION;
    }
    if(Has(Enchantments, UE_INVULNERABILITY))
    {
        Values.Immunities |= USA_IMMUNITY_WEAPON;
    }
    if(Has(Enchantments, UE_GUARDIAN_WIND))
    {
        Values.Immunities |= USA_IMMUNITY_MISSILES;
    }
    if(Has(Enchantments, UE_MAGIC_IMMUNITY))
    {
        Values.Immunities |= USA_IMMUNITY_MAGIC;
    }
    if(Has(Enchantments, UE_IMMOLATION))
    {
        Values.SpellAbilities |= USA_IMMOLATION;
    }
    if(Has(Enchantments, UE_WRAITH_FORM))
    {
        Values.Abilities |= UA_NONCORPOREAL;
        Values.Immunities |= USA_IMMUNITY_WEAPON;
        Values.MoveFlags |= MV_SWIMMING;
    }
}


// Original bug: undead should also be immune to cold, poison and illusions.
void UValueCalculation::AddUndead()
{
    if(Has(Unit.Source.Mutations, UM_UNDEAD))
    {
        Values.Race = ERace::Death;
        Values.Abilities |= UA_FANTASTIC;
    }
}


void UValueCalculation::AddBlackChannels()
{
    AddToExistingMelee(2);
    if(Values.RangedType != rat_UNDEF)
    {
        AddToRanged(1);
    }
    AddToDefense(1);
    AddToResistance(1);
    Values.Race = ERace::Death;
    Values.Abilities |= UA_FANTASTIC;
    Values.Immunities |= USA_IMMUNITY_ILLUSION | USA_IMMUNITY_COLD | USA_IMMUNITY_POISON;
}


void UValueCalculation::AddFlameBlade()
{
    AddToExistingMelee(2);
    if(HasMissilesOrThrows())
    {
        AddToRanged(2);
    }
    MakeWeaponMagic();
}


void UValueCalculation::AddGiantStrength()
{
    AddToExistingMelee(1);
    if(IsThrower())
    {
        AddToRanged(1);
    }
}


void UValueCalculation::AddEldritchWeapon()
{
    Values.MeleeAttributes |= Att_EldrWeap;
    if(HasMissilesOrThrows())
    {
        Values.RangedAttributes |= Att_EldrWeap;
    }
    MakeWeaponMagic();
}


void UValueCalculation::AddChaosChannels()
{
    const uint8_t Mutations = Unit.Source.Mutations;
    if(Has(Mutations, CC_ARMOR))
    {
        AddToDefense(3);
    }
    if(Has(Mutations, CC_FLIGHT))
    {
        Values.MoveFlags |= MV_FLYING;
    }
    if(Has(Mutations, CC_BREATH))
    {
        Values.Ranged = BreathStrength;
        Values.RangedType = srat_FireBreath;
    }
    if(Has(Mutations, CC_ARMOR | CC_FLIGHT | CC_BREATH))
    {
        Values.Race = ERace::Chaos;
    }
}


void UValueCalculation::AddLionHeart()
{
    AddToExistingMelee(3);
    if(HasBouldersMissilesOrThrows())
    {
        AddToRanged(3);
    }
    AddToResistance(3);
}


void UValueCalculation::AddBerserk()
{
    AddToExistingMelee(Values.Melee);
    Values.Penalty.Defense = Values.Defense;
    Values.Defense = BerserkDefense;
}


void UValueCalculation::AddBattle(const FBattleState & State)
{
    const EBattleSide OwnSide = State.GetSideOf(Unit);
    const FBattleSide & Side = State.GetSide(OwnSide);
    const FBattleSide & Enemy = State.GetSide((OwnSide == EBattleSide::Attacker) ? EBattleSide::Defender : EBattleSide::Attacker);

    AddNode(State.Field.Node);
    AddLeaders(Side);
    AddItemHaste();
    AddPrayer(Side);
    AddLightAndDarkness(State);
    if(Side.Get(EBattleEnchantment::MetalFires) != 0)
    {
        AddMetalFires();
    }
    if(Side.Get(EBattleEnchantment::MassInvisibility) != 0)
    {
        Unit.Enchantments |= UE_INVISIBILITY;
    }
    if((Side.Get(EBattleEnchantment::WarpReality) != 0) || (Enemy.Get(EBattleEnchantment::WarpReality) != 0))
    {
        AddWarpReality();
    }
    if(Enemy.Get(EBattleEnchantment::BlackPrayer) != 0)
    {
        AddBlackPrayer();
    }
    AddEffects();
    // Original bug: mutations are applied a second time, so Demon Skin gives 6, and Fiery Breath loses everything that was added to it.
    AddEnchantments(Unit.Enchantments & ~Unit.Source.Enchantments);
    AddWarps();
    // Original bug: resistance can stay negative.
    Values.Melee = std::max(Values.Melee, 0);
    Values.Ranged = std::max(Values.Ranged, 0);
    Values.Defense = std::max(Values.Defense, 0);
    if(HasEffect(bue_Web))
    {
        Values.MoveFlags &= ~static_cast<uint32_t>(MV_FLYING);
    }
    AddBattleHits(Unit.Controller);
}


void UValueCalculation::AddNode(int Node)
{
    if(Values.Race == GetRaceOfNode(Node))
    {
        AddToMelee(2);
        AddToExistingRanged(2);
        AddToResistance(2);
        AddToDefense(2);
    }
}


void UValueCalculation::AddLeaders(const FBattleSide & Side)
{
    if(Values.Race < ERace::Arcane)
    {
        AddToExistingMelee(Side.Leadership);
        if(!IsMagicShooter(Unit))
        {
            AddToExistingRanged(Side.Leadership / 2);
        }
    }
    AddToExistingMelee(Side.HolyBonus);
    AddToResistance(Side.ResistanceToAll);
    AddToDefense(Side.HolyBonus);
}


void UValueCalculation::AddItemHaste()
{
    if(!Unit.Source.Hero)
    {
        return;
    }
    const FHeroItems & Items = Unit.Source.Hero->Items;
    if(std::any_of(Items.begin(), Items.end(), [](const std::optional<FItem> & Item) { return Item && Has(Item->Powers, IP_HASTE); }))
    {
        Unit.Effects |= bue_Haste;
    }
}


void UValueCalculation::AddPrayer(const FBattleSide & Side)
{
    const bool bHasHighPrayer = (Side.Get(EBattleEnchantment::HighPrayer) == 1);
    if(!bHasHighPrayer && (Side.Get(EBattleEnchantment::Prayer) != 1))
    {
        return;
    }
    AddLuck();
    if(bHasHighPrayer)
    {
        AddToExistingMelee(2);
        AddToResistance(2);
        AddToDefense(2);
    }
}


void UValueCalculation::AddLightAndDarkness(const FBattleState & State)
{
    if((Values.Race != ERace::Life) && (Values.Race != ERace::Death))
    {
        return;
    }
    const auto IsActive = [&State](EBattleEnchantment Enchantment) { return (State.Sides[0].Get(Enchantment) != 0) || (State.Sides[1].Get(Enchantment) != 0); };
    const bool bIsOfLife = (Values.Race == ERace::Life);
    if(IsActive(bIsOfLife ? EBattleEnchantment::TrueLight : EBattleEnchantment::Darkness))
    {
        AddToExistingMelee(1);
        AddToExistingRanged(1);
        AddToResistance(1);
        AddToDefense(1);
    }
    if(IsActive(bIsOfLife ? EBattleEnchantment::Darkness : EBattleEnchantment::TrueLight))
    {
        Weaken(1, 1, 1, 1);
    }
}


void UValueCalculation::AddMetalFires()
{
    if(Has(Values.Abilities, UA_FANTASTIC) || Has(Unit.Source.Enchantments | Unit.Enchantments, UE_FLAME_BLADE))
    {
        return;
    }
    AddToExistingMelee(1);
    if(HasMissilesOrThrows())
    {
        AddToRanged(1);
    }
    MakeWeaponMagic();
}


void UValueCalculation::AddWarpReality()
{
    if(Values.Race != ERace::Chaos)
    {
        AddTo(Values.ToHit, -2);
    }
}


void UValueCalculation::AddBlackPrayer()
{
    Weaken(1, 1, 1, 2);
}


void UValueCalculation::AddEffects()
{
    if(HasEffect(bue_Mind_Twist))
    {
        AddTo(Values.ToHit, -1);
        AddTo(Values.Resistance, -1);
        // Original bug: the penalty is shown as a bonus.
        AddTo(Values.Bonus.Resistance, 1);
    }
    if(HasEffect(bue_Vertigo))
    {
        AddTo(Values.ToHit, -2);
        Weaken(0, 0, 1, 0);
    }
    if(HasEffect(bue_Weakness))
    {
        // Original bug: thrown weapons are not weakened.
        Weaken(2, (GetRangedGroup(Unit) == rag_Missile) ? 2 : 0, 0, 0);
    }
    if(HasEffect(bue_Mind_Storm))
    {
        Weaken(5, 5, 5, 5);
    }
}


void UValueCalculation::AddWarps()
{
    if(HasEffect(bue_Warped_Attack))
    {
        Weaken((Values.Melee + 1) / 2, 0, 0, 0);
    }
    if(HasEffect(bue_Warped_Defense))
    {
        Weaken(0, 0, (Values.Defense + 1) / 2, 0);
    }
    if(HasEffect(bue_Warped_Resist))
    {
        Weaken(0, 0, 0, Values.Resistance);
    }
    if(HasEffect(bue_Shatter))
    {
        AddShatter();
    }
}


// Original bug: the penalty is calculated from the new value, so it is always 0.
void UValueCalculation::AddShatter()
{
    if(Values.Melee > 1)
    {
        Values.Melee = 1;
        Values.Penalty.Melee = 0;
    }
    if(Values.Ranged > 1)
    {
        Values.Ranged = 1;
        Values.Penalty.Ranged = 0;
    }
}


// Original bug: Lion Heart from an item does not count here, only in a battle.
void UValueCalculation::CalculateBaseHits()
{
    const uint32_t Enchantments = Unit.Source.Enchantments;
    const int Level = Has(Enchantments, UE_HEROISM) ? std::max(Unit.Source.Level, UL_ELITE) : Unit.Source.Level;
    Values.Hits = ToSignedByte(CalculateHits(Enchantments, Level));
}


void UValueCalculation::AddBattleHits(FWizardId Controller)
{
    const uint32_t Enchantments = Unit.GetAllEnchantments();
    int Level = Has(Enchantments, UE_HEROISM) ? std::max(Unit.Source.Level, UL_ELITE) : Unit.Source.Level;
    // Original bug: the level already has the bonus of Crusade.
    if(World.Enchantments.Has(Controller, EOverlandEnchantment::Crusade) && !Has(Info.Abilities, UA_FANTASTIC))
    {
        Level++;
    }
    Values.Hits = ToSignedByte(CalculateHits(Enchantments, Level) + Unit.ExtraHits);
    AddTo(Values.Bonus.Hits, Has(Enchantments, UE_BLACK_CHANNELS) ? 1 : 0);
    AddTo(Values.Bonus.Hits, Has(Enchantments, UE_LION_HEART) ? 3 : 0);
    AddTo(Values.Bonus.Hits, Unit.ExtraHits);
}


int UValueCalculation::CalculateHits(uint32_t Enchantments, int Level) const
{
    const std::optional<FBattleHero> & Hero = Unit.Source.Hero;
    int Hits = Info.Hits + GetHitsForLevel(Level, Hero.has_value());
    Hits += Has(Enchantments, UE_BLACK_CHANNELS) ? 1 : 0;
    Hits += Has(Enchantments, UE_LION_HEART) ? 3 : 0;
    if(Hero)
    {
        Hits += Has(Hero->Abilities, HSA_CONSTITUTION) ? (Level + 1) : 0;
        Hits += Has(Hero->Abilities, HSA_CONSTITUTION2) ? (((Level + 1) * 3) / 2) : 0;
    }
    if(World.Enchantments.Has(Unit.Source.Owner, EOverlandEnchantment::CharmOfLife))
    {
        Hits += std::max(Hits / 4, 1);
    }
    return Hits;
}


void UValueCalculation::AddToMelee(int Amount)
{
    AddWithBonus(Values.Melee, Values.Bonus.Melee, Amount);
}


void UValueCalculation::AddToRanged(int Amount)
{
    AddWithBonus(Values.Ranged, Values.Bonus.Ranged, Amount);
}


void UValueCalculation::AddToExistingMelee(int Amount)
{
    if(Values.Melee > 0)
    {
        AddToMelee(Amount);
    }
}


void UValueCalculation::AddToExistingRanged(int Amount)
{
    if(Values.Ranged > 0)
    {
        AddToRanged(Amount);
    }
}


void UValueCalculation::AddToDefense(int Amount)
{
    AddWithBonus(Values.Defense, Values.Bonus.Defense, Amount);
}


void UValueCalculation::AddToResistance(int Amount)
{
    AddWithBonus(Values.Resistance, Values.Bonus.Resistance, Amount);
}


void UValueCalculation::Weaken(int Melee, int Ranged, int Defense, int Resistance)
{
    TakeWithPenalty(Values.Melee, Values.Penalty.Melee, Melee);
    TakeWithPenalty(Values.Ranged, Values.Penalty.Ranged, Ranged);
    TakeWithPenalty(Values.Defense, Values.Penalty.Defense, Defense);
    TakeWithPenalty(Values.Resistance, Values.Penalty.Resistance, Resistance);
}


void UValueCalculation::MakeWeaponMagic()
{
    if(Values.WeaponBonus == 0)
    {
        Values.WeaponBonus = 1;
    }
}


bool UValueCalculation::HasMissilesOrThrows() const
{
    return (GetRangedGroup(Unit) == rag_Missile) || IsThrower();
}


bool UValueCalculation::HasBouldersMissilesOrThrows() const
{
    return HasMissilesOrThrows() || (GetRangedGroup(Unit) == rag_Boulder);
}
