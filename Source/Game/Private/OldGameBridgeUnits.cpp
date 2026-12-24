// The bridge for units, heroes and items

#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameHeroes.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include "LBX_Load.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "stu_compat.h"

#include "CITYCALC.h"
#include "ItemMake.h"
#include "Items.h"
#include "MainScr.h"
#include "NewGame.h"
#include "NEXTTURN.h"
#include "Spells129.h"
#include "Spells130.h"
#include "Spells132.h"
#include "UnitMove.h"
#include "COMBINIT.h"
#include "UNITTYPE.h"
#include "WZD_o059.h"

using namespace OldGameBridge;

extern struct S_HERO_TEMPLATE _hero_premade_table[NUM_HERO_TYPES];

static_assert(static_cast<int>(FHeroTypeInfo::EPicks::Any) == 2);
static_assert(static_cast<int>(IHeroes::EClass::Champion) == 2);
static_assert(static_cast<int>(EUnitLoss::Destroyed) == kt_Disappeared);

namespace
{

constexpr int GoneLevel = -20;
constexpr size_t HeroNameLength = 13;       // in NAMES.LBX
constexpr uint8_t WeaponMask = 0x03;

constexpr size_t SlotOf(FUnitId Unit) { return Unit.GetValue() - 1; }
constexpr size_t SlotOf(FItemId Item) { return Item.GetValue() - 1; }

int16_t ToShortSlot(FUnitId Unit)
{
    assert(Unit.IsValid() && (SlotOf(Unit) < static_cast<size_t>(_units)));
    return static_cast<int16_t>(SlotOf(Unit));
}

FItemId ToItemId(int Slot)
{
    return (Slot >= 0) ? FItemId(static_cast<uint32_t>(Slot + 1)) : FItemId();
}

s_HERO & OldHero(FWizardId Wizard, EUnitType Type)
{
    return _HEROES2_writable[ToPlayerIndex(Wizard)]->heroes[ToIndex(Type)];
}

template<size_t TSize>
std::string ToString(const char (&Text)[TSize])
{
    return std::string(Text, strnlen(Text, TSize));
}

std::vector<int16_t> ToSlots(const std::vector<FUnitId> & Units)
{
    std::vector<int16_t> Slots;
    std::transform(Units.begin(), Units.end(), std::back_inserter(Slots), ToShortSlot);
    return Slots;
}

FItem ReadItem(const s_ITEM & Old)
{
    FItem Item;
    Item.Name = ToString(Old.name);
    Item.Icon = Old.icon_idx;
    Item.Type = Old.type;
    Item.Cost = Old.cost;
    Item.Attack = Old.attack;
    Item.ToHit = Old.tohit;
    Item.Defense = Old.defense;
    Item.Moves = Old.moves2;
    Item.Resistance = Old.resistance;
    Item.SpellSkill = Old.spell_skill;
    Item.SpellSave = Old.spell_save;
    Item.Powers = Old.powers;
    Item.Spell = static_cast<ESpell>(static_cast<uint8_t>(Old.embed_spell_idx));
    Item.SpellCharges = Old.embed_spell_cnt;
    return Item;
}

// As Create_Item_Record() does
int GetSlotType(int ItemType)
{
    switch(ItemType)
    {
        case it_Bow:
            return ist_Bow_Slot;
        case it_Staff:
        case it_Wand:
            return ist_Staff_Slot;
        case it_Misc:
            return ist_Misc_Slot;
        case it_Shield:
        case it_Chainmail:
        case it_Platemail:
            return ist_Armor_Slot;
        default:
            return ist_Sword_Slot;
    }
}

void WriteItem(const FItem & Item, s_ITEM & Old)
{
    std::memset(&Old, 0, sizeof(Old));
    stu_strncpy(Old.name, Item.Name.c_str(), sizeof(Old.name) - 1);
    Old.icon_idx = static_cast<int16_t>(Item.Icon);
    Old.Slot_Type = static_cast<int8_t>(GetSlotType(Item.Type));
    Old.type = static_cast<int8_t>(Item.Type);
    Old.cost = static_cast<int16_t>(Item.Cost);
    Old.attack = static_cast<int8_t>(Item.Attack);
    Old.tohit = static_cast<int8_t>(Item.ToHit);
    Old.defense = static_cast<int8_t>(Item.Defense);
    Old.moves2 = static_cast<int8_t>(Item.Moves);
    Old.resistance = static_cast<int8_t>(Item.Resistance);
    Old.spell_skill = static_cast<int8_t>(Item.SpellSkill);
    Old.spell_save = static_cast<int8_t>(Item.SpellSave);
    Old.powers = Item.Powers;
    Old.embed_spell_idx = static_cast<int8_t>(ToIndex(Item.Spell));
    Old.embed_spell_cnt = static_cast<int16_t>(Item.SpellCharges);
}


class FOldUnits final : public IUnits
{
public:
    std::optional<FUnitId> Create(const FNewUnit &, const FOverlandEnchantmentSet &) override { return NotConnected(std::optional<FUnitId>()); }
    void Remove(FUnitId, EUnitLoss) override { NotConnected(0); }

    const FUnit * Find(FUnitId) const override { return NotConnected<const FUnit *>(nullptr); }
    std::vector<FUnitId> GetAll() const override { return NotConnected(std::vector<FUnitId>()); }

    std::vector<FUnitId> GetAt(FMapPosition Position) const override
    {
        int16_t Count = 0;
        std::vector<int16_t> Troops(static_cast<size_t>(MAX_UNIT_COUNT));
        Army_At_Square_2(Position.Square.X, Position.Square.Y, static_cast<int16_t>(Position.Plane), &Count, Troops.data());
        std::vector<FUnitId> Result;
        for(int Index = 0; Index < Count; Index++)
        {
            Result.push_back(FUnitId(static_cast<uint32_t>(Troops[static_cast<size_t>(Index)] + 1)));
        }
        return Result;
    }

    int CountAt(FMapPosition Position, FWizardId Wizard) const override
    {
        int16_t Count = 0;
        int16_t Troops[MAX_STACK] = {};
        Player_Army_At_Square(Position.Square.X, Position.Square.Y, static_cast<int16_t>(Position.Plane), ToShortIndex(Wizard), &Count, Troops);
        return Count;
    }

    void SetPosition(FUnitId, FMapPosition, bool) override { NotConnected(0); }
    void SetOrder(FUnitId, EUnitOrder, FMapSquare) override { NotConnected(0); }
    void SetMovesLeft(FUnitId, int) override { NotConnected(0); }
    void SetFinished(FUnitId, bool) override { NotConnected(0); }
    void SetRoad(FUnitId, int, FMapSquare) override { NotConnected(0); }
    void SetDamage(FUnitId, int) override { NotConnected(0); }
    void SetEnchantments(FUnitId, uint32_t) override { NotConnected(0); }
    void SetMutations(FUnitId, uint8_t) override { NotConnected(0); }
    void ApplyChaosChannels(FUnitId Unit) override { Apply_Chaos_Channels(ToShortSlot(Unit)); }
    void AddExperience(FUnitId, int) override { NotConnected(0); }
    void UpdateLevel(FUnitId, const FOverlandEnchantmentSet &) override { NotConnected(0); }
    void SetOwner(FUnitId, FWizardId) override { NotConnected(0); }
    void SetMoveFailed(FUnitId, bool) override { NotConnected(0); }
    void SetDrawPriority(FUnitId, int) override { NotConnected(0); }
    void TakeOver(std::vector<FUnit>) override { NotConnected(0); }
    void Overwrite(const FUnit &) override { NotConnected(0); }

    FArmyTotals GetTotals(FWizardId Wizard) const override
    {
        const int16_t Player = ToShortIndex(Wizard);
        FArmyTotals Totals;
        for(int16_t Index = 0; Index < _units; Index++)
        {
            if(_UNITS[Index].owner_idx == Player)
            {
                Totals.GoldUpkeep += Unit_Gold_Upkeep(Index);
                Totals.ManaUpkeep += Unit_Mana_Upkeep(Index);
            }
        }
        int16_t NormalUnits[NUM_PLAYERS] = {};
        Players_Normal_Units(NormalUnits);
        Totals.NormalUnits = NormalUnits[Player];

        for(const s_OWNED_HERO & Hero : _players[Player].Heroes)
        {
            if(Hero.unit_idx > -1)
            {
                const s_UNIT & Unit = _UNITS[Hero.unit_idx];
                const uint32_t Abilities = _HEROES2[Player]->heroes[Unit.type].abilities;
                Totals.NobleHeroes += ((Abilities & HSA_NOBLE) != 0) ? 1 : 0;
                Totals.SageResearch += ((Abilities & HSA_SAGE) != 0) ? (Unit.Level * 3) : 0;
                Totals.SageResearch += ((Abilities & HSA_SAGE2) != 0) ? (Unit.Level * 9) : 0;
            }
        }
        const int JustCause = (_players[Player].Globals[ToIndex(EOverlandEnchantment::JustCause)] > 0) ? 10 : 0;
        Totals.HeroFame = Player_Fame(Player) - static_cast<int16_t>(_players[Player].fame) - JustCause;
        return Totals;
    }

    int GetGoldUpkeep(FUnitId Unit) const override { return Unit_Gold_Upkeep(ToShortSlot(Unit)); }
    int GetManaUpkeep(FUnitId Unit) const override { return Unit_Mana_Upkeep(ToShortSlot(Unit)); }
    int GetMoves(FUnitId Unit, const FOverlandEnchantmentSet &) const override { return Unit_Moves2(ToShortSlot(Unit)); }
    int GetMaxHits(FUnitId Unit, const FOverlandEnchantmentSet &) const override { return Unit_Hit_Points(ToShortSlot(Unit)); }
    int GetFame(FWizardId Wizard, const FOverlandEnchantmentSet &) const override { return Player_Fame(ToShortIndex(Wizard)); }

    FStackMoves GetStackMoves(const std::vector<FUnitId> & Stack) const override
    {
        std::vector<int16_t> Troops = ToSlots(Stack);
        int16_t Flags[6] = {};
        Army_Movement_Modes(Flags, Troops.data(), static_cast<int16_t>(Troops.size()));

        FStackMoves Moves;
        Moves.Abilities.bForester = (Flags[MM_FORESTER] != 0);
        Moves.Abilities.bMountaineer = (Flags[MM_MOUNTAINEER] != 0);
        Moves.Abilities.bSwimming = (Flags[MM_SWIMMING] != 0);
        Moves.Abilities.bSailing = (Flags[MM_SAILING] != 0);
        Moves.Abilities.bFlying = (Flags[MM_FLYING] != 0);
        Moves.MovesLeft = Army_Moves2(Troops.data(), static_cast<int16_t>(Troops.size()));
        return Moves;
    }

    std::vector<FUnitId> GetBoatRiders(const std::vector<FUnitId> & Stack) const override
    {
        std::vector<int16_t> Troops = ToSlots(Stack);
        std::vector<int16_t> Riders(Troops.size());
        const int16_t Count = Army_Boatriders(static_cast<int16_t>(Troops.size()), Troops.data(), Riders.data());
        std::vector<FUnitId> Result;
        for(int Index = 0; Index < Count; Index++)
        {
            Result.push_back(FUnitId(static_cast<uint32_t>(Riders[static_cast<size_t>(Index)] + 1)));
        }
        return Result;
    }

    std::optional<FUnitId> FindWeakestOfTooMany(FMapPosition) const override { return NotConnected(std::optional<FUnitId>()); }

    bool HasFreeHeroSlot(FWizardId Wizard) const override { return Hero_Slot_Open(ToShortIndex(Wizard)) != ST_UNDEFINED; }

    std::optional<EUnitType> PickPrisoner(FWizardId Wizard) override
    {
        const int16_t Hero = PickRandomHero(ToPlayerIndex(Wizard), true, 1);
        return (Hero > ST_UNDEFINED) ? std::optional(static_cast<EUnitType>(Hero)) : std::nullopt;
    }

    // The window for a person has already hired the hero, as the last unit. The town may have been too full, then the hero is gone again.
    void AddPrisoner(FWizardId Wizard, EUnitType Hero, FMapPosition Position) override
    {
        const int16_t Player = ToShortIndex(Wizard);
        if((_units == 0) || (_UNITS[_units - 1].type != ToIndex(Hero)) || (_UNITS[_units - 1].Hero_Slot == ST_UNDEFINED))
        {
            Hire_Hero(Player, static_cast<int16_t>(ToIndex(Hero)), Hero_Slot_Open(Player), ST_FALSE);
            SetHeroGone(Player, ToIndex(Hero));
            Evict_Weakest_Unit(static_cast<int16_t>(_units - 1));
        }
        s_UNIT & Unit = _UNITS[_units - 1];
        Unit.wx = static_cast<int8_t>(Position.Square.X);
        Unit.wy = static_cast<int8_t>(Position.Square.Y);
        Unit.wp = static_cast<int8_t>(Position.Plane);
    }

    std::optional<FUnitId> Hire(FWizardId, EUnitType, FMapPosition) override { return NotConnected(std::optional<FUnitId>()); }
    std::optional<FUnitId> Resurrect(FWizardId, EUnitType, FMapPosition, const FOverlandEnchantmentSet &) override
    {
        return NotConnected(std::optional<FUnitId>());
    }
    void SetHeroName(FUnitId, const std::string &) override { NotConnected(0); }
    void SetHeroItem(FUnitId, int, FItemId) override { NotConnected(0); }

    std::optional<FMercenaryOffer> RollMercenaries(const FMercenaryInput &) override { return NotConnected(std::optional<FMercenaryOffer>()); }

    void RefreshMoves(const FOverlandEnchantmentSet &) override { NotConnected(0); }
    void Train(const FOverlandEnchantmentSet &, FWizardId, const std::function<bool(FUnitId)> &) override { NotConnected(0); }
    void Heal(const FOverlandEnchantmentSet &, FWizardId, const std::vector<FGarrisonedTown> &) override { NotConnected(0); }

    void SetUpkeepPercent(FWizardId, int) override { NotConnected(0); }

    void Serialize(FArchive &) override { NotConnected(0); }
};


// The heroes of the connected session. _HEROES2 follows.
class FLinkedHeroes final : public IHeroes
{
    static IHeroes & Module() { return OldGameBridge::GetSession().GetHeroes(); }

public:
    void Clear() override { NotConnected(0); }
    void Roll() override { NotConnected(0); }

    const FHero & Get(FWizardId Wizard, EUnitType Type) const override { return Module().Get(Wizard, Type); }
    void Set(FWizardId Wizard, EUnitType Type, const FHero & Hero) override { ChangeHero(Wizard, Type, Hero); }
    std::vector<EUnitType> GetDead(FWizardId Wizard) const override { return Module().GetDead(Wizard); }
    std::optional<EUnitType> PickRandom(FWizardId Wizard, EClass Class, bool bIsFree, int Fame) override
    {
        return Module().PickRandom(Wizard, Class, bIsFree, Fame);
    }

    void Serialize(FArchive &) override { NotConnected(0); }
};


class FOldItems final : public IItems
{
public:
    FItemId CreateRandom(int Power, FWizardId Wizard, int CostLimit) override
    {
        return ToItemId(Make_Item(static_cast<int16_t>(Power), _players[ToPlayerIndex(Wizard)].spellranks->AsArray(), static_cast<int16_t>(CostLimit)));
    }

    FItemId CreateRandomForBooks(int Power, const std::array<int, NUM_MAGIC_TYPES> & Books, int CostLimit) override
    {
        std::array<int16_t, NUM_MAGIC_TYPES> OldBooks;
        std::transform(Books.begin(), Books.end(), OldBooks.begin(), [](int Count) { return static_cast<int16_t>(Count); });
        return ToItemId(Make_Item(static_cast<int16_t>(Power), OldBooks.data(), static_cast<int16_t>(CostLimit)));
    }

    void TakeOver(std::vector<FItem>, const std::vector<size_t> &) override { NotConnected(0); }

    FItemId Add(const FItem & Item) override
    {
        WriteItem(Item, _ITEMS[RANDOM_ITEM_IDX]);
        return ToItemId(Activate_Item(RANDOM_ITEM_IDX));
    }

    void Remove(FItemId Item) override { Remove_Item(ToItemSlot(Item)); }

    const FItem * Find(FItemId Item) const override
    {
        if(!Item.IsValid() || (SlotOf(Item) >= Copies.size()) || (_ITEMS[SlotOf(Item)].cost <= 0))
        {
            return nullptr;
        }
        FItem & Copy = Copies[SlotOf(Item)];
        Copy = ReadItem(_ITEMS[SlotOf(Item)]);
        Copy.Id = Item;
        return &Copy;
    }

    FItem Calculate(const FItemDesign & Design) const override
    {
        assert(Design.Powers.size() <= NUM_ITEM_POWERS);
        s_ITEM & Old = _ITEMS[RANDOM_ITEM_IDX];
        std::memset(&Old, 0, sizeof(Old));
        Old.embed_spell_idx = static_cast<int8_t>(ToIndex(Design.Spell));
        Old.embed_spell_cnt = static_cast<int16_t>(Design.SpellCharges);

        std::array<int16_t, NUM_ITEM_POWERS> Powers;
        Powers.fill(-2);
        std::transform(Design.Powers.begin(), Design.Powers.end(), Powers.begin(), [](int Power) { return static_cast<int16_t>(Power); });
        Make_Item_From_Powers(RANDOM_ITEM_IDX, static_cast<int16_t>(Design.Type), static_cast<int16_t>(Design.Icon), Powers.data());
        return ReadItem(Old);
    }

    FVault GetVault(FWizardId Wizard) const override
    {
        FVault Vault;
        std::transform(std::begin(Old(Wizard).Vault_Items), std::end(Old(Wizard).Vault_Items), Vault.begin(), ToItemId);
        return Vault;
    }

    void SetVaultItem(FWizardId Wizard, int Slot, FItemId Item) override { Old(Wizard).Vault_Items[Slot] = ToItemSlot(Item); }

    void Serialize(FArchive &) override { NotConnected(0); }

private:
    static s_WIZARD & Old(FWizardId Wizard) { return _players[ToPlayerIndex(Wizard)]; }

    mutable std::array<FItem, LAST_ACTIVE_ITEM_IDX> Copies;
};

} // namespace


FUnitTypeTable OldGameBridge::MakeUnitTypeTable()
{
    FUnitTypeTable Table;
    for(const s_UNIT_TYPE & Old : _unit_type_table)
    {
        FUnitTypeInfo Info;
        Info.Race = static_cast<ERace>(Old.race_type);
        Info.Cost = Old.cost;
        Info.Upkeep = Old.Upkeep;
        Info.Figures = Old.Figures;
        Info.Hits = Old.Hits;
        Info.Moves = Old.moves2_base;
        Info.Sight = Old.Sight;
        Info.TransportCapacity = Old.Transport;
        Info.RoadBuilding = Old.Construction;
        Info.RangedType = Old.Ranged_Type;
        Info.MoveFlags = Old.Move_Flags;
        Info.Abilities = Old.Abilities;
        Info.Immunities = Old.Attribs_1;
        Info.SpellAbilities = static_cast<uint8_t>(Old.Attribs_2);
        Info.Melee = Old.Melee;
        Info.Ranged = Old.Ranged;
        Info.Ammo = Old.Ammo;
        Info.ToHit = Old.To_Hit;
        Info.Defense = Old.Defense;
        Info.Resistance = Old.Resist;
        Info.AttackAttributes = Old.attack_attributes;
        Info.SpecialStrength = Old.Spec_Att_Attr;
        if(Table.size() >= NUM_HERO_TYPES)
        {
            Info.Needs = {static_cast<EBuilding>(static_cast<uint8_t>(Old.reqd_bldg_1)), static_cast<EBuilding>(static_cast<uint8_t>(Old.reqd_bldg_2))};
        }
        Info.HeroType = (Table.size() < NUM_HERO_TYPES) ? Old.hero_type : 0;
        Table.push_back(Info);
    }
    return Table;
}


FHeroTypeTable OldGameBridge::MakeHeroTypeTable()
{
    constexpr size_t Wizards = NEUTRAL_PLAYER_IDX;
    std::vector<char> Names(Wizards * NUM_HERO_TYPES * HeroNameLength);
    static char NamesFile[] = "NAMES";
    LBX_Load_Data_Static(NamesFile, 0, reinterpret_cast<SAMB_ptr>(Names.data()), 0, static_cast<uint16_t>(Wizards * NUM_HERO_TYPES),
        static_cast<uint16_t>(HeroNameLength));

    FHeroTypeTable Table;
    for(size_t Type = 0; Type < NUM_HERO_TYPES; Type++)
    {
        const S_HERO_TEMPLATE & Old = _hero_premade_table[Type];
        FHeroTypeInfo Info;
        Info.Picks = static_cast<FHeroTypeInfo::EPicks>(Old.pick_type);
        Info.PickCount = Old.pick_count;
        Info.Abilities = static_cast<uint32_t>(Old.abilities);
        Info.CastingSkill = Old.casting_skill;
        Info.Spells = {static_cast<ESpell>(Old.spell_1), static_cast<ESpell>(Old.spell_2), static_cast<ESpell>(Old.spell_3), static_cast<ESpell>(Old.spell_4)};
        for(size_t Wizard = 0; Wizard < Wizards; Wizard++)
        {
            const char * Name = &Names[((Wizard * NUM_HERO_TYPES) + Type) * HeroNameLength];
            Info.Names.emplace_back(Name, strnlen(Name, HeroNameLength));
        }
        Table.push_back(Info);
    }
    return Table;
}


FItemTables OldGameBridge::MakeItemTables()
{
    FItemTables Tables;

    std::vector<s_ITEM_POWER> OldPowers(NUM_ITEM_POWER_RECORDS);
    static_assert(sizeof(s_ITEM_POWER) == SZ_ITEM_POWER_RECORD);
    static char PowersFile[] = "ITEMPOW";
    LBX_Load_Data_Static(PowersFile, 0, reinterpret_cast<SAMB_ptr>(OldPowers.data()), 0, NUM_ITEM_POWER_RECORDS, SZ_ITEM_POWER_RECORD);
    for(const s_ITEM_POWER & Old : OldPowers)
    {
        Tables.Powers.push_back({ToString(Old.name), static_cast<uint16_t>(Old.item_types), Old.cost, Old.type, Old.powers});
    }

    std::vector<s_ITEM_DATA> OldPrefabs(NUM_PREFAB_ITEMS);
    static_assert(sizeof(s_ITEM_DATA) == 56);
    static char PrefabsFile[] = "ITEMDATA";
    LBX_Load_Data_Static(PrefabsFile, 0, reinterpret_cast<SAMB_ptr>(OldPrefabs.data()), 0, NUM_PREFAB_ITEMS, sizeof(s_ITEM_DATA));
    for(s_ITEM_DATA & Old : OldPrefabs)
    {
        // As Add_Item() does
        Old.moves = static_cast<int8_t>(Old.moves * 2);
        s_ITEM OldItem;
        std::memcpy(&OldItem, &Old, sizeof(OldItem));

        FPrefabItem Prefab;
        Prefab.Item = ReadItem(OldItem);
        std::copy(std::begin(Old.spellranks), std::end(Old.spellranks), Prefab.Books.begin());
        Prefab.bHasSpecialPowers = (Old.flag != 0);
        Tables.Prefabs.push_back(Prefab);
    }
    return Tables;
}


std::vector<FUnit> OldGameBridge::ReadUnits()
{
    std::vector<FUnit> Units;
    for(int Slot = 0; Slot < _units; Slot++)
    {
        const s_UNIT & Old = _UNITS[Slot];
        if((Old.owner_idx < 0) || (Old.owner_idx > NEUTRAL_PLAYER_IDX))
        {
            continue;
        }
        FUnit Unit;
        Unit.Id = FUnitId(static_cast<uint32_t>(Slot + 1));
        Unit.Owner = ToWizardId(Old.owner_idx);
        Unit.Type = static_cast<EUnitType>(Old.type);
        Unit.Position = MakePosition(Old.wx, Old.wy, Old.wp);
        Unit.bIsInTower = (Old.in_tower == ST_TRUE);
        Unit.Order = static_cast<EUnitOrder>(Old.Status);
        Unit.Destination = FMapSquare{Old.dst_wx, Old.dst_wy};
        Unit.Moves = Old.moves2_max;
        Unit.MovesLeft = Old.moves2;
        Unit.bIsFinished = (Old.Finished == ST_TRUE);
        Unit.bMoveFailed = (Old.Move_Failed == ST_TRUE);
        Unit.Sight = Old.Sight_Range;
        Unit.DrawPriority = Old.Draw_Priority;
        Unit.Level = Old.Level;
        Unit.Experience = Old.XP;
        Unit.Damage = Old.Damage;
        Unit.Weapons = Old.mutations & WeaponMask;
        Unit.Mutations = static_cast<uint8_t>(Old.mutations & ~WeaponMask);
        Unit.Enchantments = Old.enchantments;
        Unit.RoadTurnsLeft = Old.Rd_Constr_Left;
        Unit.RoadStart = FMapSquare{Old.Rd_From_X, Old.Rd_From_Y};
        if(Old.Hero_Slot > ST_UNDEFINED)
        {
            const s_OWNED_HERO & OldGear = _players[Old.owner_idx].Heroes[Old.Hero_Slot];
            FHeroGear Hero;
            Hero.Slot = Old.Hero_Slot;
            Hero.Name = ToString(OldGear.name);
            std::transform(std::begin(OldGear.Items), std::end(OldGear.Items), Hero.Items.begin(), ToItemId);
            Unit.Hero = Hero;
        }
        Units.push_back(Unit);
    }
    return Units;
}


void OldGameBridge::WriteUnits(const std::vector<FUnit> & Units)
{
    assert(Units.size() <= MAX_UNIT_COUNT);
    for(int Player = 0; Player < NEUTRAL_PLAYER_IDX; Player++)
    {
        for(s_OWNED_HERO & OldGear : _players[Player].Heroes)
        {
            OldGear.unit_idx = ST_UNDEFINED;
        }
    }

    _units = static_cast<int16_t>(Units.size());
    for(size_t Slot = 0; Slot < Units.size(); Slot++)
    {
        const FUnit & Unit = Units[Slot];
        s_UNIT & Old = _UNITS[Slot];
        Old.owner_idx = static_cast<int8_t>(ToPlayerIndex(Unit.Owner));
        Old.type = static_cast<uint8_t>(Unit.Type);
        Old.wx = static_cast<int8_t>(Unit.Position.Square.X);
        Old.wy = static_cast<int8_t>(Unit.Position.Square.Y);
        Old.wp = static_cast<int8_t>(Unit.Position.Plane);
        Old.in_tower = Unit.bIsInTower ? ST_TRUE : ST_FALSE;
        Old.Status = static_cast<int8_t>(Unit.Order);
        Old.dst_wx = static_cast<int8_t>(Unit.Destination.X);
        Old.dst_wy = static_cast<int8_t>(Unit.Destination.Y);
        Old.moves2_max = static_cast<int8_t>(Unit.Moves);
        Old.moves2 = static_cast<int8_t>(Unit.MovesLeft);
        Old.Finished = Unit.bIsFinished ? ST_TRUE : ST_FALSE;
        Old.Move_Failed = Unit.bMoveFailed ? ST_TRUE : ST_FALSE;
        Old.Sight_Range = static_cast<int8_t>(Unit.Sight);
        Old.Draw_Priority = static_cast<int8_t>(Unit.DrawPriority);
        Old.Level = static_cast<int8_t>(Unit.Level);
        Old.XP = static_cast<int16_t>(Unit.Experience);
        Old.Damage = static_cast<int8_t>(Unit.Damage);
        Old.mutations = static_cast<int8_t>(Unit.Weapons | Unit.Mutations);
        Old.enchantments = Unit.Enchantments;
        Old.Rd_Constr_Left = static_cast<int8_t>(Unit.RoadTurnsLeft);
        Old.Rd_From_X = static_cast<int8_t>(Unit.RoadStart.X);
        Old.Rd_From_Y = static_cast<int8_t>(Unit.RoadStart.Y);
        Old.Hero_Slot = ST_UNDEFINED;
        if(Unit.Hero)
        {
            Old.Hero_Slot = static_cast<int8_t>(Unit.Hero->Slot);
            s_OWNED_HERO & OldGear = _players[Old.owner_idx].Heroes[Unit.Hero->Slot];
            OldGear.unit_idx = static_cast<int16_t>(Slot);
            stu_strncpy(OldGear.name, Unit.Hero->Name.c_str(), sizeof(OldGear.name) - 1);
            std::transform(Unit.Hero->Items.begin(), Unit.Hero->Items.end(), std::begin(OldGear.Items), ToItemSlot);
            Hero_Slot_Types(Old.type, OldGear.Item_Slots);
        }
    }
}


std::vector<FGarrisonedTown> OldGameBridge::ReadGarrisonedTowns()
{
    std::vector<FGarrisonedTown> Towns;
    for(int Index = 0; Index < _cities; Index++)
    {
        const s_CITY & City = _CITIES[Index];
        Towns.push_back({ToWizardId(City.owner_idx), MakePosition(City.wx, City.wy, City.wp),
            City.bldg_status[ToIndex(EBuilding::AnimistsGuild)] > bs_Replaced});
    }
    return Towns;
}


FOverlandEnchantmentSet OldGameBridge::ReadOverlandEnchantments()
{
    FOverlandEnchantmentSet Result;
    for(int Player = 0; Player < _num_players; Player++)
    {
        for(int Index = 0; Index < NUM_OVERLAND_ENCHANTMENTS; Index++)
        {
            if(_players[Player].Globals[Index] > 0)
            {
                Result.Add(ToWizardId(Player), static_cast<EOverlandEnchantment>(Index));
            }
        }
    }
    return Result;
}


FWizardId OldGameBridge::ReadTimeStop()
{
    return ToWizardId(g_timestop_player_num - 1);
}


FHero OldGameBridge::ReadHero(FWizardId Wizard, EUnitType Type)
{
    const s_HERO & Old = OldHero(Wizard, Type);
    FHero Hero;
    if(Old.Level >= 0)
    {
        Hero.State = EHeroState::Free;
        Hero.Level = Old.Level;
    }
    else if(Old.Level == GoneLevel)
    {
        Hero.State = EHeroState::Gone;
    }
    else
    {
        Hero.State = EHeroState::Dead;
        Hero.Level = -Old.Level - 1;
    }
    Hero.Abilities = Old.abilities;
    Hero.CastingSkill = Old.Casting_Skill;
    std::transform(std::begin(Old.Spells), std::end(Old.Spells), Hero.Spells.begin(), [](uint8_t Spell) { return static_cast<ESpell>(Spell); });
    if((ToPlayerIndex(Wizard) == HUMAN_PLAYER_IDX) && (Hero.State == EHeroState::Dead))
    {
        Hero.Name = ToString(hero_names_table[ToIndex(Type)].name);
        Hero.Experience = hero_names_table[ToIndex(Type)].experience_points;
    }
    return Hero;
}


void OldGameBridge::ChangeHero(FWizardId Wizard, EUnitType Type, const FHero & Hero)
{
    GetSession().GetHeroes().Set(Wizard, Type, Hero);
    WriteHero(Wizard, Type, Hero);
}


void OldGameBridge::WriteHero(FWizardId Wizard, EUnitType Type, const FHero & Hero)
{
    s_HERO & Old = OldHero(Wizard, Type);
    switch(Hero.State)
    {
        case EHeroState::Free:
            Old.Level = static_cast<int16_t>(Hero.Level);
            break;
        case EHeroState::Dead:
            Old.Level = static_cast<int16_t>(-Hero.Level - 1);
            break;
        default:
            Old.Level = GoneLevel;
            break;
    }
    Old.abilities = Hero.Abilities;
    Old.Casting_Skill = static_cast<int8_t>(Hero.CastingSkill);
    std::transform(Hero.Spells.begin(), Hero.Spells.end(), std::begin(Old.Spells), [](ESpell Spell) { return static_cast<uint8_t>(Spell); });
    if((ToPlayerIndex(Wizard) == HUMAN_PLAYER_IDX) && (Hero.State == EHeroState::Dead))
    {
        s_INACTV_HERO & OldLost = hero_names_table[ToIndex(Type)];
        stu_strncpy(OldLost.name, Hero.Name.c_str(), sizeof(OldLost.name) - 1);
        OldLost.experience_points = static_cast<int16_t>(Hero.Experience);
    }
}


FItem OldGameBridge::ReadItemAt(int Slot)
{
    FItem Item = ReadItem(_ITEMS[Slot]);
    Item.Id = ToItemId(Slot);
    return Item;
}


std::vector<FItem> OldGameBridge::ReadItems()
{
    std::vector<FItem> Items;
    for(int Slot = 0; Slot < LAST_ACTIVE_ITEM_IDX; Slot++)
    {
        if(_ITEMS[Slot].cost > 0)
        {
            Items.push_back(ReadItemAt(Slot));
        }
    }
    return Items;
}


void OldGameBridge::WriteItems(const std::vector<FItem> & Items)
{
    for(int Slot = 0; Slot < LAST_ACTIVE_ITEM_IDX; Slot++)
    {
        _ITEMS[Slot].cost = 0;
    }
    for(const FItem & Item : Items)
    {
        assert(Item.Id.IsValid() && (SlotOf(Item.Id) < LAST_ACTIVE_ITEM_IDX));
        WriteItem(Item, _ITEMS[SlotOf(Item.Id)]);
    }
}


std::unique_ptr<IUnits> OldGameBridge::CreateUnits()
{
    return std::make_unique<FOldUnits>();
}


std::unique_ptr<IHeroes> OldGameBridge::CreateHeroes()
{
    return std::make_unique<FLinkedHeroes>();
}


std::unique_ptr<IItems> OldGameBridge::CreateItems()
{
    return std::make_unique<FOldItems>();
}
