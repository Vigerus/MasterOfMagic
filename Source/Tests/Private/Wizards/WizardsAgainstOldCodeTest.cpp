#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iterator>
#include <memory>
#include <random>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"
#include "City_ovr55.h"
#include "MagicScr.h"
#include "NEXTTURN.h"

#include "Platform.h"
#include "Platform_Keys.h"

#include "Support/OldGame.h"

// Without a header in the old code.
extern int16_t m_alchemy_conversion_direction;
extern int16_t m_alchemy_arrowbar_pos;
extern int16_t m_alchemy_amount;

namespace
{

// The new module with the wizards of the old game. The IDs are the same as in the bridge.
class FNewWizards
{
public:
    FNewWizards()
    {
        for(const FWizard & Wizard : OldGameBridge::ReadWizards())
        {
            EXPECT_EQ(Module->Add(Wizard), Wizard.Id);
        }
    }

    IWizards & operator*() const { return *Module; }
    IWizards * operator->() const { return Module.get(); }

    void WriteBack() const
    {
        std::vector<FWizard> Wizards;
        for(const FWizardId Id : Module->GetAll())
        {
            Wizards.push_back(Module->Get(Id));
        }
        OldGameBridge::WriteWizards(Wizards);
    }

private:
    const FSpellTable Spells = OldGameBridge::MakeSpellTable();
    FIdGenerator Ids;
    std::unique_ptr<IWizards> Module = CreateWizards(Spells, Ids);
};


using FPlayers = std::vector<s_WIZARD>;

FPlayers CopyPlayers()
{
    return FPlayers(std::begin(_players), std::begin(_players) + _num_players);
}

void SetPlayers(const FPlayers & Players)
{
    std::copy(Players.begin(), Players.end(), std::begin(_players));
}


// Everything the compared functions read or write. Puts it back at the end.
class FKeepWorld
{
public:
    FKeepWorld() = default;
    FKeepWorld(const FKeepWorld &) = delete;
    FKeepWorld & operator=(const FKeepWorld &) = delete;

    ~FKeepWorld()
    {
        SetPlayers(Players);
        std::copy(Nodes.begin(), Nodes.end(), _NODES);
        std::copy(Cities.begin(), Cities.end(), _CITIES);
        *events_table = Events;
        _magic = MagicStrength;
        _difficulty = Difficulty;
    }

private:
    const FPlayers Players = CopyPlayers();
    const std::vector<s_NODE> Nodes = std::vector<s_NODE>(_NODES, _NODES + NUM_NODES);
    const std::vector<s_CITY> Cities = std::vector<s_CITY>(_CITIES, _CITIES + _cities);
    const s_EVENT_DATA Events = *events_table;
    const int16_t MagicStrength = _magic;
    const int16_t Difficulty = _difficulty;
};


// Makes what is rare in a game common: events, warped nodes, retorts, many books, full and empty reserves, banished wizards.
class FWorldVariation
{
public:
    explicit FWorldVariation(uint32_t Seed) : Generator(Seed) {}

    int Pick(int Min, int Max) { return Min + static_cast<int>(Generator() % static_cast<uint32_t>(Max - Min + 1)); }

    void Apply()
    {
        _difficulty = static_cast<int16_t>(Pick(0, 4));
        _magic = static_cast<int16_t>(Pick(0, 2));
        events_table->Mana_Short_Status = static_cast<int16_t>(OneIn(8) ? 2 : Pick(0, 1));
        events_table->Conjunction_Chaos_Status = static_cast<int16_t>(Pick(0, 2));
        events_table->Conjunction_Nature_Status = static_cast<int16_t>(Pick(0, 2));
        events_table->Conjunction_Sorcery_Status = static_cast<int16_t>(Pick(0, 2));

        for(int Index = 0; Index < NUM_NODES; Index++)
        {
            ChangeNode(_NODES[Index]);
        }
        for(int Index = 0; Index < _num_players; Index++)
        {
            ChangeWizard(_players[Index]);
        }
        if(OneIn(10))
        {
            GiveAllNodesTo(Pick(0, _num_players - 1));
        }
    }

private:
    bool OneIn(int Count) { return Pick(1, Count) == 1; }

    int PickReserve() { return OneIn(3) ? Pick(0, 50) : (OneIn(3) ? Pick(29000, 32700) : Pick(0, 32000)); }

    // More power than 16 bits can hold
    void GiveAllNodesTo(int Owner)
    {
        _magic = 2;
        events_table->Mana_Short_Status = 0;
        events_table->Conjunction_Chaos_Status = 2;
        events_table->Conjunction_Nature_Status = 0;
        events_table->Conjunction_Sorcery_Status = 0;
        _players[Owner].chaos_mastery = 1;
        _players[Owner].node_mastery = 1;
        for(int Index = 0; Index < NUM_NODES; Index++)
        {
            _NODES[Index].owner_idx = static_cast<int8_t>(Owner);
            _NODES[Index].type = nt_Chaos;
            _NODES[Index].power = 127;
        }
    }

    void ChangeNode(s_NODE & Node)
    {
        Node.owner_idx = static_cast<int8_t>(OneIn(4) ? ST_UNDEFINED : Pick(0, _num_players - 1));
        Node.power = static_cast<int8_t>(Pick(0, 30));
        Node.flags = static_cast<int8_t>(OneIn(5) ? (Node.flags | NF_WARPED) : (Node.flags & ~NF_WARPED));
    }

    void ChangeWizard(s_WIZARD & Wizard)
    {
        Wizard.Power_Base = static_cast<int16_t>(OneIn(3) ? Pick(0, 500) : (OneIn(2) ? Pick(0, 32767) : 32767));
        Wizard.gold_reserve = static_cast<int16_t>(PickReserve());
        Wizard.mana_reserve = static_cast<int16_t>(PickReserve());
        Wizard.spell_casting_skill = Pick(0, 30000);
        Wizard.volcanoes = static_cast<uint16_t>(Pick(0, 20));
        Wizard.casting_spell_idx = static_cast<uint16_t>(OneIn(6) ? ToIndex(ESpell::SpellOfReturn) : 0);
        Wizard.researching_spell_idx = static_cast<int16_t>(Pick(0, ToIndex(ESpell::Count) - 1));
        Wizard.research_cost_remaining = static_cast<uint16_t>(OneIn(2) ? Pick(0, 500) : Pick(0, 60000));

        const int ManaShare = OneIn(3) ? 0 : (Pick(0, 20) * 5);
        const int SkillShare = OneIn(3) ? 0 : Pick(0, 100 - ManaShare);
        Wizard.mana_ratio = static_cast<uint8_t>(ManaShare);
        Wizard.skill_ratio = static_cast<uint8_t>(SkillShare);
        Wizard.research_ratio = static_cast<uint8_t>(OneIn(3) ? 0 : (100 - ManaShare - SkillShare));

        for(int Index = 0; Index < NUM_RETORTS; Index++)
        {
            (&Wizard.alchemy)[Index] = static_cast<int8_t>(OneIn(3) ? 1 : 0);
        }
        for(int Realm = 0; Realm < NUM_MAGIC_TYPES; Realm++)
        {
            Wizard.spellranks[Realm] = static_cast<int16_t>(Pick(0, 13));
        }
    }

    std::mt19937 Generator;
};


// Runs the old and the new code on the same wizards and compares every byte of them. Continues with the result.
void CompareChange(const char * What, const std::function<void()> & RunOld, const std::function<void(IWizards &)> & RunNew)
{
    const FPlayers Before = CopyPlayers();
    RunOld();
    const FPlayers Expected = CopyPlayers();

    SetPlayers(Before);
    const FNewWizards New;
    RunNew(*New);
    New.WriteBack();

    for(size_t Index = 0; Index < Expected.size(); Index++)
    {
        const s_WIZARD & Actual = _players[Index];
        const s_WIZARD & Wanted = Expected[Index];
        EXPECT_EQ(std::memcmp(&Actual, &Wanted, sizeof(s_WIZARD)), 0) << What << ", wizard " << Index
            << ": gold " << Actual.gold_reserve << " (old code " << Wanted.gold_reserve << "), mana " << Actual.mana_reserve << " (" << Wanted.mana_reserve
            << "), power " << Actual.Power_Base << " (" << Wanted.Power_Base << "), skill " << Actual.spell_casting_skill << " (" << Wanted.spell_casting_skill
            << "), research left " << Actual.research_cost_remaining << " (" << Wanted.research_cost_remaining << ")";
    }
    SetPlayers(Expected);
}


void CompareSpellBonuses(const IWizards & New)
{
    for(int16_t Player = 0; Player < _num_players; Player++)
    {
        const FWizardId Id = OldGameBridge::ToWizardId(Player);
        for(int16_t Index = 0; Index < ToIndex(ESpell::Count); Index++)
        {
            const ESpell Spell = static_cast<ESpell>(Index);
            ASSERT_EQ(New.GetResearchBonus(Id, Spell), Player_Spell_Research_Bonus(Player, Index)) << "wizard " << Player << " spell " << Index;
            ASSERT_EQ(New.GetCastingCostReduction(Id, Spell), Casting_Cost_Reduction(Player, Index)) << "wizard " << Player << " spell " << Index;
        }
    }
}


void CompareCastingSkillAndMagicIncome(const IWizards & New)
{
    for(int16_t Player = 0; Player < _num_players; Player++)
    {
        const FWizardId Id = OldGameBridge::ToWizardId(Player);
        EXPECT_EQ(New.GetCastingSkill(Id), Player_Base_Casting_Skill(Player));

        int16_t Mana = 0;
        int16_t Research = 0;
        int16_t Skill = 0;
        Player_Magic_Power_Income_Total(&Mana, &Research, &Skill, Player);
        const FMagicIncome Income = New.GetMagicIncome(Id, OldGameBridge::ReadMagicIncomeInput(Id));
        EXPECT_EQ(Income.Mana, Mana) << "wizard " << Player;
        EXPECT_EQ(Income.Research, Research) << "wizard " << Player;
        EXPECT_EQ(Income.Skill, Skill) << "wizard " << Player;
    }
}


void ApplyMagicPowerAsTheOldCode(IWizards & New)
{
    FMagicIncome Income;
    for(const FWizardId Id : New.GetAll())
    {
        // Original bug: a banished wizard gets the income of the wizard before
        const FMagicIncomeInput Input = OldGameBridge::ReadMagicIncomeInput(Id);
        if(!Input.bIsBanished)
        {
            Income = New.GetMagicIncome(Id, Input);
        }
        New.ApplyMagicIncome(Id, Income);

        // The research is not part of the module.
        s_WIZARD & Old = _players[OldGameBridge::ToPlayerIndex(Id)];
        Old.research_cost_remaining = static_cast<uint16_t>(std::max(Old.research_cost_remaining - Income.Research, 0));
    }
}


void CompareIncome()
{
    CompareChange("magic power", Players_Update_Magic_Power, [](IWizards & New) { New.UpdatePower(OldGameBridge::ReadPowerInput()); });

    CompareChange("gold income", Update_Players_Gold_Reserve, [](IWizards & New)
    {
        for(const FWizardId Id : New.GetAll())
        {
            New.ApplyGoldIncome(Id, New.GetGoldIncome(OldGameBridge::ReadGoldIncomeInput(Id)));
        }
    });

    CompareChange("magic income", Players_Apply_Magic_Power, ApplyMagicPowerAsTheOldCode);

    CompareChange("nominal skill", []
    {
        // As All_Players_Apply_Spell_Casting()
        for(int16_t Player = 0; Player < _num_players; Player++)
        {
            _players[Player].Nominal_Skill = static_cast<uint16_t>(Player_Base_Casting_Skill(Player));
        }
    }, [](IWizards & New)
    {
        for(const FWizardId Id : New.GetAll())
        {
            New.UpdateNominalSkill(Id);
        }
    });
}


// The old code disbands the units of a person who can not pay, which is not part of the module. So the person is given enough of everything.
void LetThePersonPay()
{
    for(int Index = 0; Index < _cities; Index++)
    {
        if(_CITIES[Index].owner_idx == HUMAN_PLAYER_IDX)
        {
            _CITIES[Index].food_units = 255;
        }
    }
    s_WIZARD & Person = _players[HUMAN_PLAYER_IDX];
    Person.gold_reserve = std::max<int16_t>(Person.gold_reserve, Player_Armies_Gold_Upkeep(HUMAN_PLAYER_IDX));
    Person.mana_reserve = std::max<int16_t>(Person.mana_reserve, Player_Armies_And_Enchantments_Mana_Upkeep(HUMAN_PLAYER_IDX));
}


void CompareUpkeep()
{
    LetThePersonPay();
    CompareChange("upkeep", Players_Apply_Upkeeps, [](IWizards & New)
    {
        for(const FWizardId Id : New.GetAll())
        {
            const int16_t Player = static_cast<int16_t>(OldGameBridge::ToPlayerIndex(Id));
            New.PayUpkeep(Id, Player_Armies_Gold_Upkeep(Player), Player_Armies_And_Enchantments_Mana_Upkeep(Player));
        }
    });
}


void CompareAdding(FWorldVariation & Variation)
{
    std::vector<int16_t> Amounts;
    for(int Index = 0; Index < (2 * _num_players); Index++)
    {
        Amounts.push_back(static_cast<int16_t>((Variation.Pick(0, 1) == 0) ? Variation.Pick(-500, 500) : Variation.Pick(-32768, 32767)));
    }

    CompareChange("adding gold and mana", [&Amounts]
    {
        for(int16_t Player = 0; Player < _num_players; Player++)
        {
            Player_Add_Gold(Player, Amounts[static_cast<size_t>(2 * Player)]);
            Player_Add_Mana(Player, Amounts[static_cast<size_t>((2 * Player) + 1)]);
        }
    }, [&Amounts](IWizards & New)
    {
        auto Amount = Amounts.begin();
        for(const FWizardId Id : New.GetAll())
        {
            New.AddGold(Id, *Amount++);
            New.AddMana(Id, *Amount++);
        }
    });
}


void CompareEverything(FWorldVariation & Variation)
{
    // While a new spell has to be chosen the index is negative, and the old code reads in front of the spell table.
    for(int Player = 0; Player < _num_players; Player++)
    {
        _players[Player].researching_spell_idx = std::max<int16_t>(_players[Player].researching_spell_idx, 0);
    }

    const FNewWizards New;
    CompareSpellBonuses(*New);
    CompareCastingSkillAndMagicIncome(*New);
    CompareIncome();
    CompareUpkeep();
    CompareAdding(Variation);
}


// Moves the slider of the alchemy window and clicks on OK.
constexpr int FramesBeforeOk = 4;
int16_t AlchemySlider = 0;
int AlchemyFrames = 0;

void UseAlchemyWindow()
{
    if(++AlchemyFrames <= FramesBeforeOk)
    {
        m_alchemy_arrowbar_pos = AlchemySlider;
        return;
    }
    Platform_Keyboard_Buffer_Add_Key_Press(MOX_KEY_UNKNOWN, 0, 'O');
}

} // namespace


class FWizardsAgainstOldCode : public testing::TestWithParam<int>
{
};


TEST_P(FWizardsAgainstOldCode, SameTurns)
{
    SKIP_WITHOUT_OLD_GAME();

    constexpr int TurnCount = 60;
    constexpr int VariationCount = 10;
    FOldGame::StartNewWorld(static_cast<uint32_t>(GetParam()));
    FWorldVariation Variation(static_cast<uint32_t>(GetParam()));

    const int FirstTurn = _turn;
    for(int Turn = 0; (Turn < TurnCount) && !HasFailure(); Turn++)
    {
        SCOPED_TRACE(testing::Message() << "turn " << Turn);
        {
            const FKeepWorld Keep;
            CompareEverything(Variation);
        }
        for(int Count = 0; Count < VariationCount; Count++)
        {
            SCOPED_TRACE(testing::Message() << "variation " << Count);
            const FKeepWorld Keep;
            Variation.Apply();
            CompareEverything(Variation);
        }
        FOldGame::PlayTurn();
    }
    EXPECT_EQ(_turn, FirstTurn + TurnCount);
}

INSTANTIATE_TEST_SUITE_P(Seeds, FWizardsAgainstOldCode, testing::Values(12345, 777, 42));


TEST(FWizardsAlchemyAgainstOldCode, SameExchange)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(777);
    Platform_Register_Frame_Callback(UseAlchemyWindow);

    s_WIZARD & Person = _players[HUMAN_PLAYER_IDX];
    const FWizardId Id = OldGameBridge::ToWizardId(HUMAN_PLAYER_IDX);
    int MaxAmount = 0;
    for(const bool bGoldForMana : {true, false})
    {
        for(const bool bHasAlchemy : {false, true})
        {
            for(const int16_t Reserve : std::array<int16_t, 3>{101, 850, 29900})
            {
                for(const int16_t Slider : std::array<int16_t, 3>{3, 20, 53})
                {
                    Person.gold_reserve = bGoldForMana ? Reserve : 29800;
                    Person.mana_reserve = bGoldForMana ? 29800 : Reserve;
                    Person.alchemy = bHasAlchemy ? 1 : 0;
                    const FNewWizards New;

                    m_alchemy_conversion_direction = bGoldForMana ? 1 : 0;
                    AlchemySlider = Slider;
                    AlchemyFrames = 0;
                    Alchemy_Popup(60, 60);

                    const EActionResult Result = bGoldForMana ? New->ExchangeGoldForMana(Id, m_alchemy_amount) : New->ExchangeManaForGold(Id, m_alchemy_amount);
                    EXPECT_EQ(Result, EActionResult::Done);
                    EXPECT_EQ(New->Get(Id).Gold, Person.gold_reserve) << "amount " << m_alchemy_amount;
                    EXPECT_EQ(New->Get(Id).Mana, Person.mana_reserve) << "amount " << m_alchemy_amount;
                    MaxAmount = std::max<int>(MaxAmount, m_alchemy_amount);
                }
            }
        }
    }
    EXPECT_EQ(MaxAmount, 999);
}
