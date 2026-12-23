#include "OldGameBridge.h"

#include <algorithm>
#include <cassert>
#include <cstring>

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"

#include "CITYCALC.h"
#include "City_ovr55.h"
#include "Combat.h"
#include "ItemMake.h"
#include "Lair.h"
#include "MAPGEN.h"
#include "NEXTTURN.h"
#include "Spellbook.h"
#include "Spells128.h"
#include "Terrain.h"
#include "UNITTYPE.h"
#include "WZD_o059.h"

static_assert(ToIndex(ELairType::FallenTemple) == lt_Fallen_Temple);
static_assert(ToIndex(ENodeType::Chaos) == nt_Chaos);
static_assert(ToIndex(ESpellState::Researchable) == sls_Researchable);

namespace
{

// Bits of s_LAIR.Misc_Flags
constexpr int PrisonerFlag = 1;
constexpr int FoundFlag = 2;
constexpr int FoughtFlag = 4;

const FWizardId Human(HUMAN_PLAYER_IDX + 1);

int8_t * GetRetorts(s_WIZARD & Wizard)
{
    return &Wizard.alchemy;
}

int16_t ToShortIndex(FWizardId Wizard)
{
    return static_cast<int16_t>(OldGameBridge::ToPlayerIndex(Wizard));
}

bool Contains(const std::vector<FWizardId> & Wizards, FWizardId Wizard)
{
    return std::find(Wizards.begin(), Wizards.end(), Wizard) != Wizards.end();
}

FMapPosition MakePosition(int X, int Y, int Plane)
{
    return FMapPosition{{static_cast<int16_t>(X), static_cast<int16_t>(Y)}, static_cast<EPlane>(Plane)};
}

FLairGuards ReadGuards(uint8_t Type, uint8_t Counts)
{
    return FLairGuards{static_cast<EUnitType>(Type), Counts & 0x0F, Counts >> 4};
}

uint8_t PackCounts(const FLairGuards & Guards)
{
    return static_cast<uint8_t>((Guards.InitialCount << 4) | Guards.Count);
}

FWizard ReadWizard(int PlayerIndex)
{
    s_WIZARD & Old = _players[PlayerIndex];
    FWizard Wizard;
    Wizard.Id = OldGameBridge::ToWizardId(PlayerIndex);
    Wizard.Name = Old.name;
    Wizard.Portrait = Old.wizard_id;
    Wizard.Banner = Old.banner_id;
    std::copy(std::begin(Old.spellranks), std::end(Old.spellranks), Wizard.Books.begin());
    for(size_t Index = 0; Index < Wizard.Retorts.size(); Index++)
    {
        Wizard.Retorts[Index] = (GetRetorts(Old)[Index] > 0);
    }
    for(size_t Index = 0; Index < Wizard.Spells.size(); Index++)
    {
        Wizard.Spells[Index] = static_cast<ESpellState>(Old.spells_list[Index]);
    }
    Wizard.Gold = Old.gold_reserve;
    Wizard.Mana = Old.mana_reserve;
    Wizard.Fame = static_cast<int16_t>(Old.fame);
    Wizard.TaxRate = Old.tax_rate;
    Wizard.Power = Old.Power_Base;
    Wizard.Shares = FPowerShares{Old.mana_ratio, Old.research_ratio, Old.skill_ratio};
    Wizard.Volcanoes = Old.volcanoes;
    Wizard.SkillPoints = Old.spell_casting_skill;
    Wizard.NominalSkill = Old.Nominal_Skill;
    Wizard.SkillLeft = static_cast<int16_t>(Old.Skill_Left);
    return Wizard;
}


class FOldRandom final : public IRandom
{
public:
    int Roll(int Sides) override { return Random(static_cast<int16_t>(Sides)); }
};


class FOldWizards final : public IWizards
{
public:
    FWizardId Add(const FWizard &) override { return NotConnected(FWizardId()); }

    std::vector<FWizardId> GetAll() const override
    {
        std::vector<FWizardId> Result;
        for(int Index = 0; Index < _num_players; Index++)
        {
            Result.push_back(OldGameBridge::ToWizardId(Index));
        }
        return Result;
    }

    const FWizard & Get(FWizardId Wizard) const override
    {
        FWizard & Copy = Copies[static_cast<size_t>(OldGameBridge::ToPlayerIndex(Wizard))];
        Copy = ReadWizard(OldGameBridge::ToPlayerIndex(Wizard));
        return Copy;
    }

    void AddGold(FWizardId Wizard, int Amount) override { Player_Add_Gold(ToShortIndex(Wizard), static_cast<int16_t>(Amount)); }
    void AddMana(FWizardId Wizard, int Amount) override { Player_Add_Mana(ToShortIndex(Wizard), static_cast<int16_t>(Amount)); }
    void AddFame(FWizardId Wizard, int Amount) override { Old(Wizard).fame = static_cast<uint16_t>(Old(Wizard).fame + Amount); }
    void AddSkillPoints(FWizardId Wizard, int Amount) override { Old(Wizard).spell_casting_skill += Amount; }
    void AddVolcanoes(FWizardId Wizard, int Amount) override { Old(Wizard).volcanoes = static_cast<uint16_t>(Old(Wizard).volcanoes + Amount); }
    void AddBook(FWizardId Wizard, int Realm) override { Old(Wizard).spellranks[Realm]++; }
    void AddRetort(FWizardId Wizard, ERetort Retort) override { GetRetorts(Old(Wizard))[ToIndex(Retort)] = 1; }
    void SetSpellState(FWizardId Wizard, ESpell Spell, ESpellState State) override
    {
        Old(Wizard).spells_list[ToIndex(Spell) - 1] = static_cast<uint8_t>(State);
    }
    void SetSkillLeft(FWizardId Wizard, int Skill) override { Old(Wizard).Skill_Left = static_cast<uint16_t>(Skill); }

    EActionResult SetPowerShares(FWizardId, const FPowerShares &) override { return NotConnected(EActionResult::NotPossible); }
    EActionResult SetTaxRate(FWizardId, int) override { return NotConnected(EActionResult::NotPossible); }
    EActionResult ExchangeGoldForMana(FWizardId, int) override { return NotConnected(EActionResult::NotPossible); }
    EActionResult ExchangeManaForGold(FWizardId, int) override { return NotConnected(EActionResult::NotPossible); }

    int GetCastingSkill(FWizardId Wizard) const override { return Player_Base_Casting_Skill(ToShortIndex(Wizard)); }
    int GetResearchBonus(FWizardId, ESpell) const override { return NotConnected(0); }
    int GetCastingCostReduction(FWizardId, ESpell) const override { return NotConnected(0); }
    int GetGoldIncome(const FGoldIncomeInput &) const override { return NotConnected(0); }
    FMagicIncome GetMagicIncome(FWizardId, const FMagicIncomeInput &) const override { return NotConnected(FMagicIncome()); }

    void UpdatePower(const FPowerInput &) override { NotConnected(0); }
    void UpdateNominalSkill(FWizardId) override { NotConnected(0); }
    void ApplyGoldIncome(FWizardId, int) override { NotConnected(0); }
    void ApplyMagicIncome(FWizardId, const FMagicIncome &) override { NotConnected(0); }
    void PayUpkeep(FWizardId, int, int) override { NotConnected(0); }
    void LimitReserves() override { NotConnected(0); }
    void Serialize(FArchive &) override { NotConnected(0); }

private:
    static s_WIZARD & Old(FWizardId Wizard) { return _players[OldGameBridge::ToPlayerIndex(Wizard)]; }

    template<typename T>
    static T NotConnected(T Value)
    {
        assert(false && "use the new Wizards module for this");
        return Value;
    }

    mutable std::array<FWizard, NUM_PLAYERS> Copies;
};


class FOldUnits final : public IUnits
{
public:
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

    int CountAt(FMapPosition Position, FWizardId Wizard) const override
    {
        int16_t Count = 0;
        int16_t Troops[MAX_STACK] = {};
        Player_Army_At_Square(Position.Square.X, Position.Square.Y, static_cast<int16_t>(Position.Plane), ToShortIndex(Wizard), &Count, Troops);
        return Count;
    }

    bool HasFreeHeroSlot(FWizardId Wizard) const override { return Hero_Slot_Open(ToShortIndex(Wizard)) != ST_UNDEFINED; }

    std::optional<EUnitType> PickPrisoner(FWizardId Wizard) override
    {
        const int16_t Hero = Pick_Random_Hero(ToShortIndex(Wizard), 1, 1);
        return (Hero > ST_UNDEFINED) ? std::optional(static_cast<EUnitType>(Hero)) : std::nullopt;
    }

    void AddPrisoner(FWizardId, EUnitType, FMapPosition) override { assert(false && "Hire_Hero_Popup() needs a person"); }

    void Serialize(FArchive &) override { assert(false); }
};


class FOldItems final : public IItems
{
public:
    FItemId CreateRandom(int Power, FWizardId Wizard, int CostLimit) override
    {
        const int16_t Item = Make_Item(static_cast<int16_t>(Power), _players[OldGameBridge::ToPlayerIndex(Wizard)].spellranks, static_cast<int16_t>(CostLimit));
        return FItemId(static_cast<uint32_t>(Item + 1));
    }

    void Serialize(FArchive &) override { assert(false); }
};


class FOldSpells final : public ISpells
{
public:
    ESpell GetResearch(FWizardId Wizard) const override
    {
        return static_cast<ESpell>(_players[OldGameBridge::ToPlayerIndex(Wizard)].researching_spell_idx);
    }

    bool IsBanished(FWizardId Wizard) const override
    {
        return _players[OldGameBridge::ToPlayerIndex(Wizard)].casting_spell_idx == ToIndex(ESpell::SpellOfReturn);
    }

    std::optional<ESpell> RollReward(FWizardId Wizard, int Rarity) override
    {
        const int16_t Spell = WIZ_RollSpellReward(ToShortIndex(Wizard), static_cast<int16_t>(Rarity));
        return (Spell > ToIndex(ESpell::None)) ? std::optional(static_cast<ESpell>(Spell)) : std::nullopt;
    }

    void Learn(FWizardId Wizard, ESpell Spell) override { Player_Gets_Spell(ToShortIndex(Wizard), static_cast<int16_t>(ToIndex(Spell)), 1); }

    void GiveBook(FWizardId Wizard, int Realm) override { WIZ_AddSpellRank(ToShortIndex(Wizard), static_cast<int16_t>(Realm)); }

    void Serialize(FArchive &) override { assert(false); }
};


class FOldBattles final : public IBattles
{
public:
    FMonsterBattleResult FightMonsters(FWizardId Wizard, FMapPosition Position, const std::vector<FMonsterGroup> & Monsters) override
    {
        const int16_t Slot = Square_Has_Lair(Position.Square.X, Position.Square.Y, static_cast<int16_t>(Position.Plane));
        assert(Slot != ST_UNDEFINED);
        s_LAIR & Lair = _LAIRS[Slot];
        assert(!Monsters.empty() && (Monsters[0].Type == static_cast<EUnitType>(Lair.guard1_unit_type)) && (Monsters[0].Count == (Lair.guard1_count & 0x0F)));

        // As Eval_Move_Path() and Lair_Combat() do
        _combat_environ = cnv_Lair;
        _combat_environ_idx = Slot;
        _combat_wx = Lair.wx;
        _combat_wy = Lair.wy;
        _combat_wp = Lair.wp;

        FMonsterBattleResult Result;
        Result.bWizardWon = (Lair_Combat_Do(Slot, ToShortIndex(Wizard)) == ST_TRUE);
        if(!Result.bWizardWon)
        {
            // End_Of_Combat() has already put them back into the lair
            Result.Survivors.insert(Result.Survivors.end(), Lair.guard1_count & 0x0F, static_cast<EUnitType>(Lair.guard1_unit_type));
            Result.Survivors.insert(Result.Survivors.end(), Lair.guard2_count & 0x0F, static_cast<EUnitType>(Lair.guard2_unit_type));
        }
        return Result;
    }
};

} // namespace


FWizardId OldGameBridge::ToWizardId(int PlayerIndex)
{
    const bool bIsWizard = (PlayerIndex >= 0) && (PlayerIndex < NEUTRAL_PLAYER_IDX);
    return bIsWizard ? FWizardId(static_cast<uint32_t>(PlayerIndex + 1)) : FWizardId();
}


int OldGameBridge::ToPlayerIndex(FWizardId Wizard)
{
    assert(Wizard.GetValue() <= NEUTRAL_PLAYER_IDX);
    return Wizard.IsValid() ? (static_cast<int>(Wizard.GetValue()) - 1) : NEUTRAL_PLAYER_IDX;
}


FUnitTypeTable OldGameBridge::MakeUnitTypeTable()
{
    FUnitTypeTable Table;
    for(const s_UNIT_TYPE & Old : _unit_type_table)
    {
        FUnitTypeInfo Info;
        Info.Race = static_cast<ERace>(Old.race_type);
        Info.Cost = Old.cost;
        Info.TransportCapacity = Old.Transport;
        Table.push_back(Info);
    }
    return Table;
}


FSpellTable OldGameBridge::MakeSpellTable()
{
    FSpellTable Table;
    for(int Index = 0; Index < ToIndex(ESpell::Count); Index++)
    {
        FSpellInfo Info;
        Info.Realm = spell_data_table[Index].magic_realm;
        Info.Category = spell_data_table[Index].type;
        Table.push_back(Info);
    }
    return Table;
}


FGameSettings OldGameBridge::ReadSettings()
{
    return FGameSettings{_difficulty, _magic, _landsize};
}


std::vector<FLair> OldGameBridge::ReadLairs()
{
    std::vector<FLair> Lairs;
    for(int Slot = 0; Slot < NUM_LAIRS; Slot++)
    {
        const s_LAIR & Old = _LAIRS[Slot];
        FLair Lair;
        Lair.Id = FLairId(static_cast<uint32_t>(Slot + 1));

        const bool bIsUsed = (Old.type >= lt_Tower) && (Old.type <= lt_Fallen_Temple) && (Old.wx >= 0) && (Old.wx < WORLD_WIDTH)
            && (Old.wy >= 0) && (Old.wy < WORLD_HEIGHT) && (Old.wp >= 0) && (Old.wp < NUM_PLANES) && (Old.Item_Count >= 0) && (Old.Item_Count <= 3);
        if(bIsUsed)
        {
            Lair.Type = static_cast<ELairType>(Old.type);
            Lair.Position = MakePosition(Old.wx, Old.wy, Old.wp);
            Lair.bIsIntact = (Old.intact == ST_TRUE);
            Lair.Guards = {ReadGuards(Old.guard1_unit_type, Old.guard1_count), ReadGuards(Old.guard2_unit_type, Old.guard2_count)};
            Lair.Gold = Old.Loot_Gold;
            Lair.Mana = Old.Loot_Mana;
            Lair.SpellRarity = (Old.Spell_n_Special <= 4) ? Old.Spell_n_Special : 0;
            Lair.SpecialCount = (Old.Spell_n_Special > 4) ? (Old.Spell_n_Special - 4) : 0;
            Lair.bHasPrisoner = ((Old.Misc_Flags & PrisonerFlag) != 0);
            Lair.ItemValues.assign(std::begin(Old.Item_Values), std::begin(Old.Item_Values) + Old.Item_Count);
            if((Old.Misc_Flags & FoundFlag) != 0) { Lair.FoundBy.push_back(Human); }
            if((Old.Misc_Flags & FoughtFlag) != 0) { Lair.FoughtBy.push_back(Human); }
        }
        Lairs.push_back(std::move(Lair));
    }
    return Lairs;
}


void OldGameBridge::WriteLairs(const std::vector<FLair> & Lairs)
{
    assert(Lairs.size() <= NUM_LAIRS);
    for(size_t Slot = 0; Slot < std::min<size_t>(Lairs.size(), NUM_LAIRS); Slot++)
    {
        const FLair & Lair = Lairs[Slot];
        s_LAIR & Old = _LAIRS[Slot];
        std::memset(&Old, 0, sizeof(Old));
        Old.type = static_cast<int8_t>(Lair.Type);
        Old.wx = static_cast<int8_t>(Lair.Position.Square.X);
        Old.wy = static_cast<int8_t>(Lair.Position.Square.Y);
        Old.wp = static_cast<int8_t>(Lair.Position.Plane);
        Old.intact = Lair.bIsIntact ? ST_TRUE : ST_FALSE;
        Old.guard1_unit_type = static_cast<uint8_t>(Lair.Guards[0].Type);
        Old.guard1_count = PackCounts(Lair.Guards[0]);
        Old.guard2_unit_type = static_cast<uint8_t>(Lair.Guards[1].Type);
        Old.guard2_count = PackCounts(Lair.Guards[1]);
        Old.Loot_Gold = static_cast<int16_t>(Lair.Gold);
        Old.Loot_Mana = static_cast<int16_t>(Lair.Mana);
        Old.Spell_n_Special = static_cast<int8_t>((Lair.SpecialCount > 0) ? (Lair.SpecialCount + 4) : Lair.SpellRarity);
        Old.Misc_Flags = static_cast<uint8_t>((Lair.bHasPrisoner ? PrisonerFlag : 0) | (Contains(Lair.FoundBy, Human) ? FoundFlag : 0)
            | (Contains(Lair.FoughtBy, Human) ? FoughtFlag : 0));
        Old.Item_Count = static_cast<int8_t>(Lair.ItemValues.size());
        std::transform(Lair.ItemValues.begin(), Lair.ItemValues.end(), std::begin(Old.Item_Values), [](int Value) { return static_cast<int16_t>(Value); });
    }
}


FLairSites OldGameBridge::ReadLairSites()
{
    FLairSites Sites;
    for(int Index = 0; Index < NUM_TOWERS; Index++)
    {
        Sites.Towers.push_back(FMapSquare{_TOWERS[Index].wx, _TOWERS[Index].wy});
    }
    for(int Index = 0; Index < NUM_NODES; Index++)
    {
        const s_NODE & Node = _NODES[Index];
        Sites.Nodes.push_back({MakePosition(Node.wx, Node.wy, Node.wp), static_cast<ENodeType>(Node.type), Node.power});
    }
    Sites.IsOcean = [](FMapPosition Position)
    {
        return Square_Is_Ocean_NewGame(Position.Square.X, Position.Square.Y, static_cast<int16_t>(Position.Plane)) == ST_TRUE;
    };
    return Sites;
}


std::vector<FWizard> OldGameBridge::ReadWizards()
{
    std::vector<FWizard> Wizards;
    for(int Index = 0; Index < _num_players; Index++)
    {
        Wizards.push_back(ReadWizard(Index));
    }
    return Wizards;
}


void OldGameBridge::WriteWizards(const std::vector<FWizard> & Wizards)
{
    for(const FWizard & Wizard : Wizards)
    {
        s_WIZARD & Old = _players[ToPlayerIndex(Wizard.Id)];
        std::transform(Wizard.Books.begin(), Wizard.Books.end(), std::begin(Old.spellranks), [](int Value) { return static_cast<int16_t>(Value); });
        for(size_t Index = 0; Index < Wizard.Retorts.size(); Index++)
        {
            GetRetorts(Old)[Index] = Wizard.Retorts[Index] ? 1 : 0;
        }
        for(size_t Index = 0; Index < Wizard.Spells.size(); Index++)
        {
            Old.spells_list[Index] = static_cast<uint8_t>(Wizard.Spells[Index]);
        }
        Old.gold_reserve = static_cast<int16_t>(Wizard.Gold);
        Old.mana_reserve = static_cast<int16_t>(Wizard.Mana);
        Old.fame = static_cast<uint16_t>(Wizard.Fame);
        Old.tax_rate = static_cast<uint16_t>(Wizard.TaxRate);
        Old.Power_Base = static_cast<int16_t>(Wizard.Power);
        Old.mana_ratio = static_cast<uint8_t>(Wizard.Shares.Mana);
        Old.research_ratio = static_cast<uint8_t>(Wizard.Shares.Research);
        Old.skill_ratio = static_cast<uint8_t>(Wizard.Shares.Skill);
        Old.volcanoes = static_cast<uint16_t>(Wizard.Volcanoes);
        Old.spell_casting_skill = Wizard.SkillPoints;
        Old.Nominal_Skill = static_cast<uint16_t>(Wizard.NominalSkill);
        Old.Skill_Left = static_cast<uint16_t>(Wizard.SkillLeft);
    }
}


FPowerInput OldGameBridge::ReadPowerInput()
{
    // An event is active when its status is 2
    FPowerInput Input;
    Input.MagicStrength = _magic;
    Input.bManaShort = (events_table->Mana_Short_Status == 2);
    Input.Conjunctions[static_cast<size_t>(ENodeType::Sorcery)] = (events_table->Conjunction_Sorcery_Status == 2);
    Input.Conjunctions[static_cast<size_t>(ENodeType::Nature)] = (events_table->Conjunction_Nature_Status == 2);
    Input.Conjunctions[static_cast<size_t>(ENodeType::Chaos)] = (events_table->Conjunction_Chaos_Status == 2);

    for(int Index = 0; Index < NUM_NODES; Index++)
    {
        const s_NODE & Node = _NODES[Index];
        Input.Nodes.push_back({ToWizardId(Node.owner_idx), static_cast<ENodeType>(Node.type), Node.power, (Node.flags & NF_WARPED) != 0});
    }
    for(int Player = 0; Player < _num_players; Player++)
    {
        FWizardPowerInput Wizard;
        Wizard.Wizard = ToWizardId(Player);
        for(int City = 0; City < _cities; City++)
        {
            Wizard.TownPower += (_CITIES[City].owner_idx == Player) ? _CITIES[City].mana_units : 0;
        }
        Wizard.bIsBanished = (_players[Player].casting_spell_idx == ToIndex(ESpell::SpellOfReturn));
        Wizard.NodePercent = (Player == HUMAN_PLAYER_IDX) ? 100 : difficulty_modifiers_table[_difficulty].mana;
        Input.Wizards.push_back(Wizard);
    }
    return Input;
}


FGoldIncomeInput OldGameBridge::ReadGoldIncomeInput(FWizardId Wizard)
{
    const int Player = ToPlayerIndex(Wizard);
    const FArmyTotals Army = FOldUnits().GetTotals(Wizard);

    FGoldIncomeInput Input;
    Input.NormalUnits = Army.NormalUnits;
    Input.NobleHeroes = Army.NobleHeroes;
    for(int Index = 0; Index < _cities; Index++)
    {
        const s_CITY & City = _CITIES[Index];
        if(City.owner_idx == Player)
        {
            Input.TownGold += City.gold_units - City.building_maintenance;
            Input.TownFood += std::max(City.food_units - City.population, 0) / 2;
        }
    }
    return Input;
}


FMagicIncomeInput OldGameBridge::ReadMagicIncomeInput(FWizardId Wizard)
{
    const int Player = ToPlayerIndex(Wizard);

    FMagicIncomeInput Input;
    Input.ExtraResearch = FOldUnits().GetTotals(Wizard).SageResearch;
    for(int Index = 0; Index < _cities; Index++)
    {
        Input.ExtraResearch += (_CITIES[Index].owner_idx == Player) ? _CITIES[Index].research_units : 0;
    }
    Input.Research = FOldSpells().GetResearch(Wizard);
    Input.bIsBanished = FOldSpells().IsBanished(Wizard);
    return Input;
}


FTerrainMoveCosts OldGameBridge::ReadTerrainMoveCosts(EPlane Plane)
{
    const size_t PlaneIndex = static_cast<size_t>(Plane);
    const s_MOVE_MODE_COST_MAPS & Old = movement_mode_cost_maps[PlaneIndex];
    const uint8_t * Flags = _map_square_flags + (PlaneIndex * WORLD_SIZE);

    FTerrainMoveCosts Costs;
    std::memcpy(Costs.Walking.data(), Old.walking.moves2, WORLD_SIZE);
    std::memcpy(Costs.Forester.data(), Old.forester.moves2, WORLD_SIZE);
    std::memcpy(Costs.Mountaineer.data(), Old.mountaineer.moves2, WORLD_SIZE);
    std::memcpy(Costs.Swimming.data(), Old.swimming.moves2, WORLD_SIZE);
    std::memcpy(Costs.Sailing.data(), Old.sailing.moves2, WORLD_SIZE);
    std::transform(Flags, Flags + WORLD_SIZE, Costs.Roads.begin(), [](uint8_t Flag) { return (Flag & (MSF_ROAD | MSF_EROAD)) != 0; });
    return Costs;
}


std::unique_ptr<IRandom> OldGameBridge::CreateRandom()
{
    return std::make_unique<FOldRandom>();
}


std::unique_ptr<IWizards> OldGameBridge::CreateWizards()
{
    return std::make_unique<FOldWizards>();
}


std::unique_ptr<IUnits> OldGameBridge::CreateUnits()
{
    return std::make_unique<FOldUnits>();
}


std::unique_ptr<IItems> OldGameBridge::CreateItems()
{
    return std::make_unique<FOldItems>();
}


std::unique_ptr<ISpells> OldGameBridge::CreateSpells()
{
    return std::make_unique<FOldSpells>();
}


std::unique_ptr<IBattles> OldGameBridge::CreateBattles()
{
    return std::make_unique<FOldBattles>();
}
