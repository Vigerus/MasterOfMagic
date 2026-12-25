#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <functional>
#include <utility>

#include "OldModules.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"

#include "CITYCALC.h"
#include "City_ovr55.h"
#include "Combat.h"
#include "MAPGEN.h"
#include "NEXTTURN.h"
#include "OldGameLairs.h"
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

using OldGameBridge::MakePosition;
using OldGameBridge::NotConnected;
using OldGameBridge::ShowMapBehindWindow;
using OldGameBridge::ToPlayerIndex;
using OldGameBridge::ToShortIndex;

// Bits of s_LAIR.Misc_Flags
constexpr int PrisonerFlag = 1;
constexpr int FoundFlag = 2;
constexpr int FoughtFlag = 4;

ISession * Session = nullptr;

const FWizardId Human(HUMAN_PLAYER_IDX + 1);

TOldWizardField<int8_t> * GetRetorts(s_WIZARD & Wizard)
{
    return &Wizard.alchemy;
}

bool Contains(const std::vector<FWizardId> & Wizards, FWizardId Wizard)
{
    return std::find(Wizards.begin(), Wizards.end(), Wizard) != Wizards.end();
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
        Wizard.Spells[Index] = static_cast<ESpellState>(static_cast<uint8_t>(Old.spells_list[Index]));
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


// Writes what the module knows into the window.
void RefreshWindow()
{
    std::vector<FWizard> Wizards;
    for(const FWizardId Id : Session->GetWizards().GetAll())
    {
        Wizards.push_back(Session->GetWizards().Get(Id));
    }
    OldGameBridge::WriteWizards(Wizards);
}


// The module of the session, and after every change the window onto it is refreshed.
class FLinkedWizards final : public IWizards
{
    static IWizards & Module() { return OldGameBridge::GetSession().GetWizards(); }

    template<typename TChange>
    static auto Change(TChange && DoIt)
    {
        struct FRefreshAfterwards
        {
            ~FRefreshAfterwards() { RefreshWindow(); }
        };
        const FRefreshAfterwards Refresh;
        return DoIt(Module());
    }

public:
    FWizardId Add(const FWizard &) override { return NotConnected(FWizardId()); }

    std::vector<FWizardId> GetAll() const override { return Module().GetAll(); }
    const FWizard & Get(FWizardId Wizard) const override { return Module().Get(Wizard); }

    void AddGold(FWizardId Wizard, int Amount) override { Change([&](IWizards & It) { It.AddGold(Wizard, Amount); }); }
    void AddMana(FWizardId Wizard, int Amount) override { Change([&](IWizards & It) { It.AddMana(Wizard, Amount); }); }
    void AddFame(FWizardId Wizard, int Amount) override { Change([&](IWizards & It) { It.AddFame(Wizard, Amount); }); }
    void AddSkillPoints(FWizardId Wizard, int Amount) override { Change([&](IWizards & It) { It.AddSkillPoints(Wizard, Amount); }); }
    void AddVolcanoes(FWizardId Wizard, int Amount) override { Change([&](IWizards & It) { It.AddVolcanoes(Wizard, Amount); }); }
    void AddBook(FWizardId Wizard, int Realm) override { Change([&](IWizards & It) { It.AddBook(Wizard, Realm); }); }
    void AddRetort(FWizardId Wizard, ERetort Retort) override { Change([&](IWizards & It) { It.AddRetort(Wizard, Retort); }); }
    void SetSpellState(FWizardId Wizard, ESpell Spell, ESpellState State) override { Change([&](IWizards & It) { It.SetSpellState(Wizard, Spell, State); }); }
    void SetSkillLeft(FWizardId Wizard, int Skill) override { Change([&](IWizards & It) { It.SetSkillLeft(Wizard, Skill); }); }

    EActionResult SetPowerShares(FWizardId Wizard, const FPowerShares & Shares) override
    {
        return Change([&](IWizards & It) { return It.SetPowerShares(Wizard, Shares); });
    }
    EActionResult SetTaxRate(FWizardId Wizard, int Rate) override { return Change([&](IWizards & It) { return It.SetTaxRate(Wizard, Rate); }); }
    EActionResult ExchangeGoldForMana(FWizardId Wizard, int Gold) override
    {
        return Change([&](IWizards & It) { return It.ExchangeGoldForMana(Wizard, Gold); });
    }
    EActionResult ExchangeManaForGold(FWizardId Wizard, int Mana) override
    {
        return Change([&](IWizards & It) { return It.ExchangeManaForGold(Wizard, Mana); });
    }

    int GetCastingSkill(FWizardId Wizard) const override { return Module().GetCastingSkill(Wizard); }
    int GetResearchBonus(FWizardId Wizard, ESpell Spell) const override { return Module().GetResearchBonus(Wizard, Spell); }
    int GetCastingCostReduction(FWizardId Wizard, ESpell Spell) const override { return Module().GetCastingCostReduction(Wizard, Spell); }
    int GetGoldIncome(const FGoldIncomeInput & Input) const override { return Module().GetGoldIncome(Input); }
    int GetResearchPoints(FWizardId Wizard, const FMagicIncomeInput & Input) const override { return Module().GetResearchPoints(Wizard, Input); }
    FMagicIncome GetMagicIncome(FWizardId Wizard, const FMagicIncomeInput & Input) const override { return Module().GetMagicIncome(Wizard, Input); }

    void UpdatePower(const FPowerInput & Input) override { Change([&](IWizards & It) { It.UpdatePower(Input); }); }
    void UpdateNominalSkill(FWizardId Wizard) override { Change([&](IWizards & It) { It.UpdateNominalSkill(Wizard); }); }
    void ApplyGoldIncome(FWizardId Wizard, int Gold) override { Change([&](IWizards & It) { It.ApplyGoldIncome(Wizard, Gold); }); }
    void ApplyMagicIncome(FWizardId Wizard, const FMagicIncome & Income) override { Change([&](IWizards & It) { It.ApplyMagicIncome(Wizard, Income); }); }
    void PayUpkeep(FWizardId Wizard, int Gold, int Mana) override { Change([&](IWizards & It) { It.PayUpkeep(Wizard, Gold, Mana); }); }
    void LimitReserves() override { Change([](IWizards & It) { It.LimitReserves(); }); }

    void TakeOver(const std::vector<FWizard> &) override { NotConnected(0); }
    void Overwrite(const FWizard & Wizard) override { Change([&](IWizards & It) { It.Overwrite(Wizard); }); }
    void Serialize(FArchive & Archive) override { Change([&](IWizards & It) { It.Serialize(Archive); }); }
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
        const int16_t Slot = OldGameBridge::FindLairSlot(Position.Square.X, Position.Square.Y, static_cast<int>(Position.Plane));
        assert(Slot != ST_UNDEFINED);
        const s_LAIR & Lair = _LAIRS[Slot];
        assert(!Monsters.empty() && (Monsters[0].Type == static_cast<EUnitType>(Lair.guard1_unit_type)) && (Monsters[0].Count == (Lair.guard1_count & 0x0F)));

        // As Eval_Move_Path() does
        _combat_environ = cnv_Lair;
        _combat_environ_idx = Slot;
        _combat_wx = Lair.wx;
        _combat_wy = Lair.wy;
        _combat_wp = Lair.wp;

        FMonsterBattleResult Result;
        Result.bWizardWon = (Lair_Combat_Do(Slot, ToShortIndex(Wizard)) == ST_TRUE);
        if(Result.bWizardWon)
        {
            if(ToPlayerIndex(Wizard) == _current_player_idx)
            {
                ShowMapBehindWindow();
            }
        }
        else
        {
            // End_Of_Combat() has already put them back into the lair
            Result.Survivors.insert(Result.Survivors.end(), Lair.guard1_count & 0x0F, static_cast<EUnitType>(Lair.guard1_unit_type));
            Result.Survivors.insert(Result.Survivors.end(), Lair.guard2_count & 0x0F, static_cast<EUnitType>(Lair.guard2_unit_type));
        }
        return Result;
    }
};

} // namespace


void OnOldWizardChanged(const void * Field)
{
    const std::less<const void *> IsBefore;
    if((Session == nullptr) || IsBefore(Field, _players) || !IsBefore(Field, _players + _num_players))
    {
        return;     // a copy, or not a wizard
    }
    const auto Offset = static_cast<const char *>(Field) - reinterpret_cast<const char *>(_players);
    const int Index = static_cast<int>(Offset / static_cast<std::ptrdiff_t>(sizeof(s_WIZARD)));
    if(static_cast<size_t>(Index) < Session->GetWizards().GetAll().size())
    {
        Session->GetWizards().Overwrite(ReadWizard(Index));
    }
}


void OldGameBridge::Connect(ISession * InSession)
{
    Session = InSession;
}


bool OldGameBridge::HasSession()
{
    return Session != nullptr;
}


ISession & OldGameBridge::GetSession()
{
    assert((Session != nullptr) && "FGameInstance connects the session before the old code plays");
    return *Session;
}


void OldGameBridge::TakeOverGame()
{
    if(Session != nullptr)
    {
        Session->SetSettings(ReadSettings());
        Session->GetWizards().TakeOver(ReadWizards());
        TakeOverItems();
        Session->GetHeroes().Clear();
        for(const FWizardId Wizard : Session->GetWizards().GetAll())
        {
            for(int Index = 0; Index < NUM_HERO_TYPES; Index++)
            {
                const EUnitType Type = static_cast<EUnitType>(Index);
                Session->GetHeroes().Set(Wizard, Type, ReadHero(Wizard, Type));
            }
        }
        TakeOverUnits();
        TakeOverTowns();
        Session->GetLairs().TakeOver(ReadLairs());
    }
}


IWizards & OldGameBridge::GetWizards()
{
    static FLinkedWizards Wizards;      // has no data
    return Wizards;
}


bool OldGameBridge::AreWizardsInStep()
{
    const std::vector<FWizard> Window = ReadWizards();
    const std::vector<FWizardId> Ids = GetWizards().GetAll();
    return (Ids.size() == Window.size())
        && std::all_of(Window.begin(), Window.end(), [](const FWizard & Wizard) { return GetWizards().Get(Wizard.Id) == Wizard; });
}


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


FSpellTable OldGameBridge::MakeSpellTable()
{
    FSpellTable Table;
    for(int Index = 0; Index < ToIndex(ESpell::Count); Index++)
    {
        FSpellInfo Info;
        Info.Realm = spell_data_table[Index].magic_realm;
        Info.Category = spell_data_table[Index].type;
        Info.CastingCost = spell_data_table[Index].casting_cost;
        Info.Name = spell_data_table[Index].name;
        Info.Strength = spell_data_table[Index].strength;
        Info.Immunities = spell_data_table[Index].immunities;
        Info.AttackAttributes = spell_data_table[Index].attributes;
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
    // Other bytes are left as they are, so a save keeps what the old code has left there.
    assert(Lairs.size() <= NUM_LAIRS);
    for(size_t Slot = 0; Slot < std::min<size_t>(Lairs.size(), NUM_LAIRS); Slot++)
    {
        const FLair & Lair = Lairs[Slot];
        s_LAIR & Old = _LAIRS_writable[Slot];
        Old.intact = Lair.bIsIntact ? ST_TRUE : ST_FALSE;
        if(Lair.Type == ELairType::None)
        {
            continue;       // never used
        }
        Old.type = static_cast<int8_t>(Lair.Type);
        Old.wx = static_cast<int8_t>(Lair.Position.Square.X);
        Old.wy = static_cast<int8_t>(Lair.Position.Square.Y);
        Old.wp = static_cast<int8_t>(Lair.Position.Plane);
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
        for(size_t Index = 0; Index < Wizard.Books.size(); Index++)
        {
            Old.spellranks[Index].Refresh(static_cast<int16_t>(Wizard.Books[Index]));
        }
        for(size_t Index = 0; Index < Wizard.Retorts.size(); Index++)
        {
            GetRetorts(Old)[Index].Refresh(Wizard.Retorts[Index] ? 1 : 0);
        }
        for(size_t Index = 0; Index < Wizard.Spells.size(); Index++)
        {
            Old.spells_list[Index].Refresh(static_cast<uint8_t>(Wizard.Spells[Index]));
        }
        Old.gold_reserve.Refresh(static_cast<int16_t>(Wizard.Gold));
        Old.mana_reserve.Refresh(static_cast<int16_t>(Wizard.Mana));
        Old.fame.Refresh(static_cast<uint16_t>(Wizard.Fame));
        Old.tax_rate.Refresh(static_cast<uint16_t>(Wizard.TaxRate));
        Old.Power_Base.Refresh(static_cast<int16_t>(Wizard.Power));
        Old.mana_ratio.Refresh(static_cast<uint8_t>(Wizard.Shares.Mana));
        Old.research_ratio.Refresh(static_cast<uint8_t>(Wizard.Shares.Research));
        Old.skill_ratio.Refresh(static_cast<uint8_t>(Wizard.Shares.Skill));
        Old.volcanoes.Refresh(static_cast<uint16_t>(Wizard.Volcanoes));
        Old.spell_casting_skill.Refresh(Wizard.SkillPoints);
        Old.Nominal_Skill.Refresh(static_cast<uint16_t>(Wizard.NominalSkill));
        Old.Skill_Left.Refresh(static_cast<uint16_t>(Wizard.SkillLeft));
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
            Wizard.TownPower += (_CITIES[City].owner_idx == Player) ? static_cast<int>(_CITIES[City].mana_units) : 0;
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
    const FArmyTotals Army = CreateUnits()->GetTotals(Wizard);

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
    Input.ExtraResearch = CreateUnits()->GetTotals(Wizard).SageResearch;
    for(int Index = 0; Index < _cities; Index++)
    {
        Input.ExtraResearch += (_CITIES[Index].owner_idx == Player) ? static_cast<int>(_CITIES[Index].research_units) : 0;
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


FStaticData OldGameBridge::MakeStaticData()
{
    FStaticData Data;
    Data.UnitTypes = MakeUnitTypeTable();
    Data.HeroTypes = MakeHeroTypeTable();
    Data.Spells = MakeSpellTable();
    Data.Items = MakeItemTables();
    Data.Towns = MakeTownTables();
    return Data;
}


std::unique_ptr<ISession> OldGameBridge::CreateSession(const FStaticData & Data, const FGameSettings & Settings, uint32_t Seed)
{
    FOldModules OldModules;
    OldModules.Random = CreateRandom();
    OldModules.Wizards = CreateWizards();
    OldModules.Units = CreateUnits();
    OldModules.Heroes = CreateHeroes();
    OldModules.Items = CreateItems();
    OldModules.RollFourPowers = RollFourPowers;
    OldModules.Spells = CreateSpells();
    OldModules.Battles = CreateBattles();
    return ::CreateSession(Data, Settings, Seed, std::move(OldModules));
}


std::unique_ptr<IRandom> OldGameBridge::CreateRandom()
{
    return std::make_unique<FOldRandom>();
}


std::unique_ptr<IWizards> OldGameBridge::CreateWizards()
{
    return std::make_unique<FLinkedWizards>();
}


std::unique_ptr<ISpells> OldGameBridge::CreateSpells()
{
    return std::make_unique<FOldSpells>();
}


std::unique_ptr<IBattles> OldGameBridge::CreateBattles()
{
    return std::make_unique<FOldBattles>();
}
