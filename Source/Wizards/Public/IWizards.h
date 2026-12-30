#ifndef WIZARDS_I_WIZARDS_H
#define WIZARDS_I_WIZARDS_H

#include <array>
#include <bitset>
#include <memory>
#include <string>
#include <vector>

#include "GameActions.h"
#include "GameIds.h"
#include "NodeTypes.h"
#include "SpellStates.h"
#include "StaticData.h"
#include "SpellDefs.h"

struct FWizard
{
    FWizardId Id;
    std::string Name;
    int Portrait = 0;
    int Banner = 0;

    std::array<int, NUM_MAGIC_TYPES> Books = {};            // index: sbr_, without Arcane
    std::bitset<NUM_MAGE_PERKS> Perks;                      // index: ToIndex(EMagePerk)
    std::array<ESpellState, NUM_SPELLS> Spells = {};        // index: ToIndex(ESpell) - 1

    int Gold = 0;
    int Mana = 0;
    int Fame = 0;               // without heroes and Just Cause
    int TaxRate = 0;            // 0 to 6, in half gold per citizen

    int Power = 0;              // magic power per turn
    FPowerShares Shares;
    int Volcanoes = 0;          // raised by this wizard, 1 power each

    int SkillPoints = 0;        // spent on casting skill so far
    int NominalSkill = 0;       // casting skill at the start of the turn
    int SkillLeft = 0;          // for casting on the map in this turn

    bool HasPerk(EMagePerk Perk) const { return Perks[static_cast<size_t>(ToIndex(Perk))]; }
    ESpellState GetSpellState(ESpell Spell) const { return Spells[static_cast<size_t>(ToIndex(Spell) - 1)]; }

    bool operator==(const FWizard &) const = default;

    void Serialize(FArchive & Archive);
};

// For UpdatePower()
struct FNodePower
{
    FWizardId Owner;            // none: the node gives nothing
    ENodeType Type = ENodeType::Sorcery;
    int Power = 0;
    bool bIsWarped = false;
};

struct FWizardPowerInput
{
    FWizardId Wizard;
    int TownPower = 0;
    bool bIsBanished = false;
    int NodePercent = 100;      // bonus of the original AI, see difficulty_modifiers_table
};

struct FPowerInput
{
    std::vector<FNodePower> Nodes;
    std::vector<FWizardPowerInput> Wizards;
    int MagicStrength = 0;                                                      // FGameSettings::MagicPower
    bool bManaShort = false;                                                    // event
    std::array<bool, static_cast<size_t>(ENodeType::Count)> Conjunctions = {};  // events
};

// What a wizard gets from towns and heroes, see Update_Players_Gold_Reserve()
struct FGoldIncomeInput
{
    int TownGold = 0;           // after the upkeep of buildings
    int TownFood = 0;           // sum over the towns of half their spare food, rounded down per town
    int NormalUnits = 0;        // that eat
    int NobleHeroes = 0;
};

struct FMagicIncome
{
    int Mana = 0;
    int Research = 0;
    int Skill = 0;

    bool operator==(const FMagicIncome &) const = default;
};

struct FMagicIncomeInput
{
    int ExtraResearch = 0;              // from towns and sages
    ESpell Research = ESpell::None;     // the spell being researched
    bool bIsBanished = false;
};

// Everything that belongs to a wizard. Depends on no other rules module, so that all others can depend on it:
// what it needs from them it gets as numbers.
class IWizards
{
public:
    virtual ~IWizards() = default;

    // For a new game. The wizard gets an ID, which is returned.
    virtual FWizardId Add(const FWizard & Wizard) = 0;

    // In the order they were added. A defeated wizard stays.
    virtual std::vector<FWizardId> GetAll() const = 0;
    // The ID must be one of GetAll(). Do not keep the reference.
    virtual const FWizard & Get(FWizardId Wizard) const = 0;

    // Amounts may be negative.
    virtual void AddGold(FWizardId Wizard, int Amount) = 0;
    virtual void AddMana(FWizardId Wizard, int Amount) = 0;
    virtual void AddFame(FWizardId Wizard, int Amount) = 0;
    virtual void AddSkillPoints(FWizardId Wizard, int Amount) = 0;
    virtual void AddVolcanoes(FWizardId Wizard, int Amount) = 0;
    virtual void AddBook(FWizardId Wizard, int Realm) = 0;
    virtual void AddPerk(FWizardId Wizard, EMagePerk Perk) = 0;
    virtual void SetSpellState(FWizardId Wizard, ESpell Spell, ESpellState State) = 0;
    virtual void SetSkillLeft(FWizardId Wizard, int Skill) = 0;

    // What a player does
    virtual EActionResult SetPowerShares(FWizardId Wizard, const FPowerShares & Shares) = 0;
    virtual EActionResult SetTaxRate(FWizardId Wizard, int Rate) = 0;
    virtual EActionResult ExchangeGoldForMana(FWizardId Wizard, int Gold) = 0;
    virtual EActionResult ExchangeManaForGold(FWizardId Wizard, int Mana) = 0;

    // Values that follow from the data
    virtual int GetCastingSkill(FWizardId Wizard) const = 0;
    virtual int GetResearchBonus(FWizardId Wizard, ESpell Spell) const = 0;             // percent
    virtual int GetCastingCostReduction(FWizardId Wizard, ESpell Spell) const = 0;      // percent, can be over 100
    virtual int GetGoldIncome(const FGoldIncomeInput & Input) const = 0;
    virtual int GetResearchPoints(FWizardId Wizard, const FMagicIncomeInput & Input) const = 0;     // before the bonus for the spell
    virtual FMagicIncome GetMagicIncome(FWizardId Wizard, const FMagicIncomeInput & Input) const = 0;

    // The parts of a turn
    virtual void UpdatePower(const FPowerInput & Input) = 0;
    virtual void UpdateNominalSkill(FWizardId Wizard) = 0;
    virtual void ApplyGoldIncome(FWizardId Wizard, int Gold) = 0;
    virtual void ApplyMagicIncome(FWizardId Wizard, const FMagicIncome & Income) = 0;   // without the research, that is for Spells
    virtual void PayUpkeep(FWizardId Wizard, int Gold, int Mana) = 0;
    virtual void LimitReserves() = 0;

    // Deprecated, only for OldGameBridge as long as old code changes wizards directly.
    // Replaces all wizards by these, who already have IDs.
    virtual void TakeOver(const std::vector<FWizard> & Wizards) = 0;
    // Replaces one wizard, found by the ID.
    virtual void Overwrite(const FWizard & Wizard) = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

// The references must live as long as the result.
std::unique_ptr<IWizards> CreateWizards(const FSpellTable & Spells, FIdGenerator & Ids);

#endif // WIZARDS_I_WIZARDS_H
