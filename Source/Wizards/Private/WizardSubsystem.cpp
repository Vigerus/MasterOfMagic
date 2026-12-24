#include "WizardSubsystem.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>

#include "GameDefs.h"

namespace
{

constexpr int MaxTaxRate = 6;
constexpr int WarpedNodePower = -5;

// The books of a realm help from this many on, each with the same bonus.
constexpr int BooksWithoutBonus = 7;
constexpr int BonusPerBook = 10;

struct FRealmBonus
{
    ERetort Retort;
    int Realm;
    int Percent;
};

constexpr std::array RealmBonuses =
{
    FRealmBonus{ERetort::NatureMastery, sbr_Nature, 15},
    FRealmBonus{ERetort::SorceryMastery, sbr_Sorcery, 15},
    FRealmBonus{ERetort::ChaosMastery, sbr_Chaos, 15},
    FRealmBonus{ERetort::Runemaster, sbr_Arcane, 25}
};

struct FNodeRules
{
    ENodeType Type;
    ERetort Mastery;
};

// In the order in which their conjunctions are applied, which matters because each one rounds.
constexpr std::array NodeRules =
{
    FNodeRules{ENodeType::Chaos, ERetort::ChaosMastery},
    FNodeRules{ENodeType::Sorcery, ERetort::SorceryMastery},
    FNodeRules{ENodeType::Nature, ERetort::NatureMastery}
};


// The original calculates with 16 bits, and a result that does not fit wraps around.
int Wrap16(int Value)
{
    return static_cast<int16_t>(Value);
}


template<typename TWizards>
auto FindWizard(TWizards & Wizards, FWizardId Id)
{
    return std::find_if(Wizards.begin(), Wizards.end(), [Id](const FWizard & Wizard) { return Wizard.Id == Id; });
}


// Only a gain stops at the limit. A loss can go below 0, and leaves a reserve above the limit there.
int AddToReserve(int Reserve, int Amount, int Limit)
{
    const int Sum = Reserve + Amount;
    return (Amount > 0) ? std::min(Sum, Limit) : Sum;
}


int GetAlchemyDivisor(const FWizard & Wizard)
{
    return Wizard.HasRetort(ERetort::Alchemy) ? 1 : 2;
}


// What research and casting have in common, in percent.
int GetSpellBonus(const FWizard & Wizard, const FSpellInfo & Spell)
{
    int Bonus = 0;
    if((Spell.Realm >= 0) && (Spell.Realm < NUM_MAGIC_TYPES))
    {
        const int Books = Wizard.Books[static_cast<size_t>(Spell.Realm)];
        Bonus += std::max(Books - BooksWithoutBonus, 0) * BonusPerBook;
    }
    for(const FRealmBonus & RealmBonus : RealmBonuses)
    {
        if((RealmBonus.Realm == Spell.Realm) && Wizard.HasRetort(RealmBonus.Retort))
        {
            Bonus += RealmBonus.Percent;
        }
    }
    if((Spell.Category == scc_Summoning) && Wizard.HasRetort(ERetort::Conjurer))
    {
        Bonus += 25;
    }
    return Bonus;
}


int GetNodePower(const FNodePower & Node, const FWizard & Owner, const FPowerInput & Input)
{
    if(Node.bIsWarped)
    {
        return WarpedNodePower;
    }

    int Power = (Node.Power * (Input.MagicStrength + 1)) / 2;
    for(const FNodeRules & Rules : NodeRules)
    {
        if(Input.Conjunctions[static_cast<size_t>(Rules.Type)])
        {
            Power = (Node.Type == Rules.Type) ? (Power * 2) : (Power / 2);
        }
    }
    for(const FNodeRules & Rules : NodeRules)
    {
        if((Node.Type == Rules.Type) && Owner.HasRetort(Rules.Mastery))
        {
            Power *= 2;
        }
    }
    if(Owner.HasRetort(ERetort::NodeMastery))
    {
        Power *= 2;
    }
    return Power;
}


int GetPower(const FWizard & Wizard, const FWizardPowerInput & WizardInput, const FPowerInput & Input)
{
    if(WizardInput.bIsBanished)
    {
        return 0;
    }

    int NodePower = 0;
    for(const FNodePower & Node : Input.Nodes)
    {
        if(Node.Owner == Wizard.Id)
        {
            NodePower += GetNodePower(Node, Wizard, Input);
        }
    }

    // Deprecated: the bonus of the original AI. Goes away together with it.
    NodePower = (Wrap16(NodePower) * WizardInput.NodePercent) / 100;

    return std::max(Wrap16(NodePower + WizardInput.TownPower + Wizard.Volcanoes), 0);
}

} // namespace


void FWizard::Serialize(FArchive & Archive)
{
    Archive << Id << Name << Portrait << Banner;
    Archive << Books << Retorts << Spells;
    Archive << Gold << Mana << Fame << TaxRate;
    Archive << Power << Shares << Volcanoes;
    Archive << SkillPoints << NominalSkill << SkillLeft;
    Archive.Require(Id.IsValid());
    Archive.Require((TaxRate >= 0) && (TaxRate <= MaxTaxRate));
}


FWizardId FWizardSubsystem::Add(const FWizard & Wizard)
{
    Wizards.push_back(Wizard);
    Wizards.back().Id = Ids.Create<FWizardId>();
    return Wizards.back().Id;
}


std::vector<FWizardId> FWizardSubsystem::GetAll() const
{
    std::vector<FWizardId> Result;
    for(const FWizard & Wizard : Wizards)
    {
        Result.push_back(Wizard.Id);
    }
    return Result;
}


const FWizard & FWizardSubsystem::Get(FWizardId Wizard) const
{
    const auto Found = FindWizard(Wizards, Wizard);
    assert((Found != Wizards.end()) && "no wizard with this ID");
    return (Found != Wizards.end()) ? *Found : Nobody;
}


FWizard & FWizardSubsystem::Change(FWizardId Wizard)
{
    const auto Found = FindWizard(Wizards, Wizard);
    assert((Found != Wizards.end()) && "no wizard with this ID");
    if(Found == Wizards.end())
    {
        Nobody = FWizard();
        return Nobody;
    }
    return *Found;
}


bool FWizardSubsystem::Exists(FWizardId Wizard) const
{
    return FindWizard(Wizards, Wizard) != Wizards.end();
}


void FWizardSubsystem::AddGold(FWizardId Wizard, int Amount)
{
    FWizard & Changed = Change(Wizard);
    Changed.Gold = AddToReserve(Changed.Gold, Amount, MAX_GOLD_RESERVE);
}


void FWizardSubsystem::AddMana(FWizardId Wizard, int Amount)
{
    FWizard & Changed = Change(Wizard);
    Changed.Mana = AddToReserve(Changed.Mana, Amount, MAX_MANA_RESERVE);
}


void FWizardSubsystem::AddFame(FWizardId Wizard, int Amount)
{
    Change(Wizard).Fame += Amount;
}


void FWizardSubsystem::AddSkillPoints(FWizardId Wizard, int Amount)
{
    Change(Wizard).SkillPoints += Amount;
}


void FWizardSubsystem::AddVolcanoes(FWizardId Wizard, int Amount)
{
    Change(Wizard).Volcanoes += Amount;
}


void FWizardSubsystem::AddBook(FWizardId Wizard, int Realm)
{
    const bool bHasBooks = (Realm >= 0) && (Realm < NUM_MAGIC_TYPES);
    assert(bHasBooks);
    if(bHasBooks)
    {
        Change(Wizard).Books[static_cast<size_t>(Realm)]++;
    }
}


void FWizardSubsystem::AddRetort(FWizardId Wizard, ERetort Retort)
{
    const bool bIsRetort = (Retort > ERetort::None) && (Retort < ERetort::Count);
    assert(bIsRetort);
    if(bIsRetort)
    {
        Change(Wizard).Retorts[static_cast<size_t>(ToIndex(Retort))] = true;
    }
}


void FWizardSubsystem::SetSpellState(FWizardId Wizard, ESpell Spell, ESpellState State)
{
    const bool bIsSpell = (Spell > ESpell::None) && (ToIndex(Spell) <= NUM_SPELLS);
    assert(bIsSpell);
    if(bIsSpell)
    {
        Change(Wizard).Spells[static_cast<size_t>(ToIndex(Spell) - 1)] = State;
    }
}


void FWizardSubsystem::SetSkillLeft(FWizardId Wizard, int Skill)
{
    Change(Wizard).SkillLeft = Skill;
}


EActionResult FWizardSubsystem::SetPowerShares(FWizardId Wizard, const FPowerShares & Shares)
{
    const auto IsPercent = [](int Share) { return (Share >= 0) && (Share <= 100); };
    if(!Exists(Wizard) || !IsPercent(Shares.Mana) || !IsPercent(Shares.Research) || !IsPercent(Shares.Skill)
        || (Shares.Mana + Shares.Research + Shares.Skill > 100))
    {
        return EActionResult::NotPossible;
    }
    Change(Wizard).Shares = Shares;
    return EActionResult::Done;
}


EActionResult FWizardSubsystem::SetTaxRate(FWizardId Wizard, int Rate)
{
    if(!Exists(Wizard) || (Rate < 0) || (Rate > MaxTaxRate))
    {
        return EActionResult::NotPossible;
    }
    Change(Wizard).TaxRate = Rate;
    return EActionResult::Done;
}


EActionResult FWizardSubsystem::ExchangeGoldForMana(FWizardId Wizard, int Gold)
{
    if(!Exists(Wizard) || (Gold < 0))
    {
        return EActionResult::NotPossible;
    }
    if(Gold > Get(Wizard).Gold)
    {
        return EActionResult::NotEnoughGold;
    }
    AddGold(Wizard, -Gold);
    AddMana(Wizard, Gold / GetAlchemyDivisor(Get(Wizard)));
    return EActionResult::Done;
}


EActionResult FWizardSubsystem::ExchangeManaForGold(FWizardId Wizard, int Mana)
{
    if(!Exists(Wizard) || (Mana < 0))
    {
        return EActionResult::NotPossible;
    }
    if(Mana > Get(Wizard).Mana)
    {
        return EActionResult::NotEnoughMana;
    }
    AddMana(Wizard, -Mana);
    AddGold(Wizard, Mana / GetAlchemyDivisor(Get(Wizard)));
    return EActionResult::Done;
}


FSpellInfo FWizardSubsystem::GetSpellInfo(ESpell Spell) const
{
    const int Index = ToIndex(Spell);
    if((Index < 0) || (static_cast<size_t>(Index) >= Spells.size()))
    {
        return FSpellInfo{sbr_NONE, -1};
    }
    return Spells[static_cast<size_t>(Index)];
}


int FWizardSubsystem::GetCastingSkill(FWizardId Wizard) const
{
    const FWizard & Caster = Get(Wizard);

    // The first point of skill costs 2 skill points, the next 4, then 6, 8 and so on. One that is begun counts in full.
    int Skill = 0;
    for(int64_t TotalCost = 0; TotalCost < Caster.SkillPoints; TotalCost += 2 * Skill)
    {
        Skill++;
    }
    return Skill + (Caster.HasRetort(ERetort::Archmage) ? 10 : 0);
}


int FWizardSubsystem::GetResearchBonus(FWizardId Wizard, ESpell Spell) const
{
    const FWizard & Researcher = Get(Wizard);
    return GetSpellBonus(Researcher, GetSpellInfo(Spell)) + (Researcher.HasRetort(ERetort::SageMaster) ? 25 : 0);
}


int FWizardSubsystem::GetCastingCostReduction(FWizardId Wizard, ESpell Spell) const
{
    const FWizard & Caster = Get(Wizard);
    const FSpellInfo Info = GetSpellInfo(Spell);
    const bool bIsArtificer = (Info.Category == scc_Crafting_Spell) && Caster.HasRetort(ERetort::Artificer);
    return GetSpellBonus(Caster, Info) + (bIsArtificer ? 50 : 0);
}


int FWizardSubsystem::GetGoldIncome(const FGoldIncomeInput & Input) const
{
    const int SoldFood = std::max(Input.TownFood - (Input.NormalUnits / 2), 0);
    return Input.TownGold + (Input.NobleHeroes * 10) + SoldFood;
}


// Research is before the bonus for the spell.
FMagicIncome FWizardSubsystem::SplitPower(const FWizard & Owner, const FMagicIncomeInput & Input) const
{
    if(Input.bIsBanished)
    {
        return FMagicIncome();
    }

    const auto GetPart = [&Owner](int Share) { return ((Owner.Power * Share) + 50) / 100; };

    FMagicIncome Income;
    Income.Mana = GetPart(Owner.Shares.Mana);
    Income.Skill = GetPart(Owner.Shares.Skill);
    Income.Research = Owner.Power - Income.Mana - Income.Skill;

    if((Owner.Shares.Research == 0) && (Income.Research > 0))
    {
        int & Receiver = (Owner.Shares.Skill == 0) ? Income.Mana : Income.Skill;
        Receiver += Income.Research;
        Income.Research = 0;
    }
    if(Owner.HasRetort(ERetort::ManaFocusing))
    {
        Income.Mana = Wrap16(Income.Mana + (Income.Mana / 4));
    }

    Income.Mana = std::max(Income.Mana, 0);
    Income.Skill = std::max(Income.Skill, 0);
    Income.Research = std::max(Wrap16(Income.Research + Input.ExtraResearch), 0);
    return Income;
}


int FWizardSubsystem::GetResearchPoints(FWizardId Wizard, const FMagicIncomeInput & Input) const
{
    return SplitPower(Get(Wizard), Input).Research;
}


FMagicIncome FWizardSubsystem::GetMagicIncome(FWizardId Wizard, const FMagicIncomeInput & Input) const
{
    FMagicIncome Income = SplitPower(Get(Wizard), Input);
    Income.Research = Wrap16(Income.Research + ((Income.Research * GetResearchBonus(Wizard, Input.Research)) / 100));
    return Income;
}


void FWizardSubsystem::UpdatePower(const FPowerInput & Input)
{
    for(FWizard & Wizard : Wizards)
    {
        Wizard.Power = 0;
    }
    if(Input.bManaShort)
    {
        return;
    }
    for(const FWizardPowerInput & WizardInput : Input.Wizards)
    {
        FWizard & Wizard = Change(WizardInput.Wizard);
        Wizard.Power = GetPower(Wizard, WizardInput, Input);
    }
}


void FWizardSubsystem::UpdateNominalSkill(FWizardId Wizard)
{
    Change(Wizard).NominalSkill = GetCastingSkill(Wizard);
}


void FWizardSubsystem::ApplyGoldIncome(FWizardId Wizard, int Gold)
{
    FWizard & Owner = Change(Wizard);
    Owner.Gold = std::clamp(Owner.Gold + Gold, 0, MAX_SINT2);
}


void FWizardSubsystem::ApplyMagicIncome(FWizardId Wizard, const FMagicIncome & Income)
{
    FWizard & Owner = Change(Wizard);
    Owner.Mana = std::min(Owner.Mana + Income.Mana, MAX_SINT2);
    Owner.SkillPoints += Owner.HasRetort(ERetort::Archmage) ? ((Income.Skill * 3) / 2) : Income.Skill;
}


void FWizardSubsystem::PayUpkeep(FWizardId Wizard, int Gold, int Mana)
{
    FWizard & Owner = Change(Wizard);
    Owner.Gold = std::max(Owner.Gold - Gold, 0);
    Owner.Mana = std::max(Owner.Mana - Mana, 0);
}


void FWizardSubsystem::LimitReserves()
{
    for(FWizard & Wizard : Wizards)
    {
        Wizard.Gold = std::min(Wizard.Gold, MAX_GOLD_RESERVE);
        Wizard.Mana = std::min(Wizard.Mana, MAX_MANA_RESERVE);
    }
}


void FWizardSubsystem::TakeOver(const std::vector<FWizard> & NewWizards)
{
    Wizards = NewWizards;
    for(const FWizard & Wizard : Wizards)
    {
        Ids.Reserve(Wizard.Id.GetValue());
    }
}


void FWizardSubsystem::Overwrite(const FWizard & Wizard)
{
    Change(Wizard.Id) = Wizard;
}


bool FWizardSubsystem::HasDuplicateIds() const
{
    std::vector<FWizardId> Sorted = GetAll();
    std::sort(Sorted.begin(), Sorted.end());
    return std::adjacent_find(Sorted.begin(), Sorted.end()) != Sorted.end();
}


void FWizardSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Wizards", 1, [&]
    {
        Archive << Wizards;
        Archive.Require(!HasDuplicateIds());
    });
}


std::unique_ptr<IWizards> CreateWizards(const FSpellTable & Spells, FIdGenerator & Ids)
{
    return std::make_unique<FWizardSubsystem>(Spells, Ids);
}
