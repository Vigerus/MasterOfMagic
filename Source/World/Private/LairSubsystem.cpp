#include "LairSubsystem.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <utility>

#include "BattleSubsystem.h"
#include "ISpells.h"
#include "IUnits.h"
#include "IWizards.h"
#include "LairGenerator.h"
#include "IDecisionMaker.h"

namespace
{

bool IsFree(const FLair & Lair)
{
    return !Lair.bIsIntact;
}

void AddOnce(std::vector<FWizardId> & Wizards, FWizardId Wizard)
{
    if(std::find(Wizards.begin(), Wizards.end(), Wizard) == Wizards.end())
    {
        Wizards.push_back(Wizard);
    }
}

std::vector<FMonsterGroup> MakeMonsters(const std::array<FLairGuards, 2> & Guards)
{
    std::vector<FMonsterGroup> Monsters;
    for(const FLairGuards & Kind : Guards)
    {
        if(Kind.Count > 0)
        {
            Monsters.push_back(FMonsterGroup{Kind.Type, Kind.Count});
        }
    }
    return Monsters;
}

// A lair remembers two kinds only. What the guards raised or took over can become the second kind if there was none, otherwise it is lost.
void ReturnSurvivors(std::array<FLairGuards, 2> & Guards, const std::vector<EUnitType> & Survivors)
{
    auto & [First, Second] = Guards;
    bool bHasRoomForNewKind = (Second.Count == 0);
    First.Count = 0;
    Second.Count = 0;

    for(const EUnitType Survivor : Survivors)
    {
        if(Survivor == First.Type)
        {
            First.Count++;
        }
        else if(Survivor == Second.Type)
        {
            Second.Count++;
        }
        else if(bHasRoomForNewKind)
        {
            Second.Type = Survivor;
            Second.Count++;
            Second.InitialCount++;
            bHasRoomForNewKind = false;
        }
    }

    // Scouts and battles look at the first kind only, so it must not be empty.
    if((First.Count == 0) && (Second.Count > 0))
    {
        First = Second;
        Second = FLairGuards{EUnitType::Gargoyles, 0, 0};
    }
}

} // namespace


void FLair::Serialize(FArchive & Archive)
{
    Archive << Id << Type << Position << bIsIntact;
    Archive << Guards;
    Archive << Gold << Mana << SpellRarity << SpecialCount << bHasPrisoner << ItemValues;
    Archive << FoundBy << FoughtBy;

    Archive.Require(Id.IsValid());
    Archive.Require(!bIsIntact || (Type != ELairType::None));
    Archive.Require((SpellRarity >= 0) && (SpellRarity <= 4));
    Archive.Require((SpecialCount >= 0) && (SpecialCount <= 2));
    Archive.Require(ItemValues.size() <= 3);
    for(const FLairGuards & Kind : Guards)
    {
        Archive.Require((Kind.Count >= 0) && (Kind.InitialCount >= 0));
    }
}


FLairSubsystem::FLairSubsystem(const FUnitTypeTable & InUnitTypes, IWizards & InWizards, IUnits & InUnits, IItems & InItems, ISpells & InSpells,
    UBattleSubsystem & InBattles, IRandom & InRandom, FIdGenerator & InIds, FGameEvents & InEvents, std::vector<FLair> InLairs)
    : UnitTypes(InUnitTypes)
    , Wizards(InWizards)
    , Units(InUnits)
    , Spells(InSpells)
    , Battles(InBattles)
    , Random(InRandom)
    , Ids(InIds)
    , Events(InEvents)
    , Rewards(InWizards, InUnits, InItems, InSpells, InRandom)
    , Lairs(std::move(InLairs))
{
}


void FLairSubsystem::Generate(const FLairSites & Sites, const FGameSettings & Settings)
{
    Lairs = FLairGenerator(UnitTypes, Settings, Random).Generate(Sites);
    for(FLair & Lair : Lairs)
    {
        Lair.Id = Ids.Create<FLairId>();
    }
}


std::optional<FLairId> FLairSubsystem::FindAt(FMapPosition Position) const
{
    const auto IsHere = [&Position](const FLair & Lair) { return Lair.bIsIntact && (Lair.Position == Position); };
    const auto Found = std::find_if(Lairs.begin(), Lairs.end(), IsHere);
    return (Found != Lairs.end()) ? std::optional(Found->Id) : std::nullopt;
}


std::optional<FLair> FLairSubsystem::Find(FLairId Lair) const
{
    const auto Found = std::find_if(Lairs.begin(), Lairs.end(), [Lair](const FLair & Candidate) { return Candidate.Id == Lair; });
    return (Found != Lairs.end()) ? std::optional(*Found) : std::nullopt;
}


ELairResult FLairSubsystem::Enter(FLairId LairId, FWizardId Wizard, IDecisionMaker & Decisions)
{
    const auto Found = std::find_if(Lairs.begin(), Lairs.end(), [LairId](const FLair & Candidate) { return Candidate.Id == LairId; });
    const bool bCanEnter = (Found != Lairs.end()) && Found->bIsIntact;
    assert(bCanEnter && "ask FindAt() for the lair");
    if(!bCanEnter)
    {
        return ELairResult::Declined;
    }

    FLair & Lair = *Found;
    const bool bIsGuarded = (Lair.Guards[0].Count > 0);
    if(!AskToEnter(Lair, Wizard, Decisions) && bIsGuarded)
    {
        return ELairResult::Declined;
    }
    if(bIsGuarded && !FightGuards(Lair, Wizard))
    {
        return ELairResult::Lost;
    }
    GiveReward(Lair, Wizard, Decisions);
    Clear(Lair);
    return ELairResult::Won;
}


bool FLairSubsystem::AskToEnter(FLair & Lair, FWizardId Wizard, IDecisionMaker & Decisions)
{
    FLairQuestion Question{Lair.Id, Lair.Type, Lair.Position, std::nullopt};
    if(Lair.Guards[0].Count > 0)
    {
        Question.Guard = Lair.Guards[0].Type;
    }
    const bool bEnters = Decisions.EnterLair(Question);

    AddOnce(Lair.FoundBy, Wizard);
    Events.Broadcast(FLairFound{Wizard, Lair.Id, Lair.Type, Lair.Position});
    return bEnters;
}


bool FLairSubsystem::FightGuards(FLair & Lair, FWizardId Wizard)
{
    const FMonsterBattleResult Result = Battles.FightMonsters(Wizard, Lair.Position, MakeMonsters(Lair.Guards));
    AddOnce(Lair.FoughtBy, Wizard);
    ReturnSurvivors(Lair.Guards, Result.Survivors);     // nobody when the wizard has won
    return Result.bWizardWon;
}


void FLairSubsystem::GiveReward(FLair & Lair, FWizardId Wizard, IDecisionMaker & Decisions)
{
    const FLairReward Reward = Rewards.Roll(Lair, Wizard);
    Events.Broadcast(FLairCleared{Wizard, Lair.Id, Lair.Type, Lair.Position, Reward});

    Wizards.AddGold(Wizard, Reward.Gold);
    Wizards.AddMana(Wizard, Reward.Mana);
    if(Reward.Prisoner && Decisions.AcceptPrisoner(FPrisonerQuestion{*Reward.Prisoner, Lair.Position}))
    {
        const std::optional<FUnitId> Hero = Units.AddPrisoner(Wizard, *Reward.Prisoner, Lair.Position);
        const FUnit * Joined = Hero ? Units.Find(*Hero) : nullptr;
        if((Joined != nullptr) && Joined->Hero)
        {
            Units.SetHeroName(*Hero, Decisions.NameHero({*Reward.Prisoner, Joined->Hero->Name}));
        }
    }
    if(!Reward.Items.empty())
    {
        Events.Broadcast(FItemsFound{Wizard, Lair.Position, Reward.Items});
    }
    if(Reward.Spell)
    {
        Spells.Learn(Wizard, *Reward.Spell);
    }
}


void FLairSubsystem::Clear(FLair & Lair)
{
    Lair.bIsIntact = false;
    if(Lair.Type == ELairType::Tower)
    {
        const auto IsOtherSide = [&Lair](const FLair & Other) { return Other.bIsIntact && (Other.Position.Square == Lair.Position.Square); };
        const auto OtherSide = std::find_if(Lairs.begin(), Lairs.end(), IsOtherSide);
        if(OtherSide != Lairs.end())
        {
            OtherSide->bIsIntact = false;
        }
    }
}


bool FLairSubsystem::HasRoomForRuins() const
{
    return std::any_of(Lairs.begin(), Lairs.end(), IsFree);
}


std::optional<FLairId> FLairSubsystem::AddRuins(FMapPosition Position, const std::vector<FLairGuards> & Guards, int Gold)
{
    const auto Entry = std::find_if(Lairs.begin(), Lairs.end(), IsFree);
    if(Entry == Lairs.end())
    {
        return std::nullopt;
    }

    FLair Ruins;
    Ruins.Id = Ids.Create<FLairId>();
    Ruins.Type = ELairType::Ruins;
    Ruins.Position = Position;
    Ruins.bIsIntact = true;
    Ruins.Gold = Gold;

    assert(Guards.size() <= Ruins.Guards.size());
    std::copy_n(Guards.begin(), std::min(Guards.size(), Ruins.Guards.size()), Ruins.Guards.begin());
    for(FLairGuards & Kind : Ruins.Guards)
    {
        Kind.InitialCount = Kind.Count;
    }

    *Entry = Ruins;
    return Ruins.Id;
}


void FLairSubsystem::TakeOver(std::vector<FLair> InLairs)
{
    Lairs = std::move(InLairs);
    for(const FLair & Lair : Lairs)
    {
        Ids.Reserve(Lair.Id.GetValue());
    }
}


void FLairSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Lairs", 1, [&] { Archive << Lairs; });
}


std::unique_ptr<ILairs> CreateLairs(const FUnitTypeTable & UnitTypes, IWizards & Wizards, IUnits & Units, IItems & Items, ISpells & Spells,
    UBattleSubsystem & Battles, IRandom & Random, FIdGenerator & Ids, FGameEvents & Events, std::vector<FLair> Lairs)
{
    return std::make_unique<FLairSubsystem>(UnitTypes, Wizards, Units, Items, Spells, Battles, Random, Ids, Events, std::move(Lairs));
}
