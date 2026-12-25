// The bridge for units, heroes and items

#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameHeroes.h"
#include "OldGameUnits.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <optional>
#include <vector>

#include "LBX_Load.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "stu_compat.h"

#include "CITYCALC.h"
#include "LOADER.h"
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
static_assert(static_cast<int>(EHeroClass::Champion) == 2);

namespace
{

constexpr size_t HeroNameLength = 13;       // in NAMES.LBX

s_HERO & OldHero(FWizardId Wizard, EUnitType Type)
{
    return _HEROES2_writable[ToPlayerIndex(Wizard)]->heroes[ToIndex(Type)];
}

template<size_t TSize>
std::string ToString(const char (&Text)[TSize])
{
    return std::string(Text, strnlen(Text, TSize));
}

// The units of the connected session. _UNITS and the heroes in _players follow.
class FLinkedUnits final : public IUnits
{
    static IUnits & Module() { return OldGameBridge::GetSession().GetUnits(); }

    template<typename TChange>
    static auto Change(TChange && DoIt)
    {
        struct FRefreshAfterwards
        {
            ~FRefreshAfterwards() { RefreshUnits(); }
        };
        const FRefreshAfterwards Refresh;
        return DoIt(Module());
    }

public:
    std::optional<FUnitId> Create(const FNewUnit & Unit, const FOverlandEnchantmentSet & Enchantments) override
    {
        return CreateUnit(Unit, Enchantments);
    }
    FUnit Make(const FNewUnit & Unit, const FOverlandEnchantmentSet & Enchantments) override { return Module().Make(Unit, Enchantments); }
    void Remove(FUnitId Unit, EUnitLoss Loss) override
    {
        const FUnit Removed = *Module().Find(Unit);
        Change([&](IUnits & It) { It.Remove(Unit, Loss); });
        if(Removed.Hero)
        {
            RefreshHeroes(Removed.Owner);
        }
    }

    const FUnit * Find(FUnitId Unit) const override { return Module().Find(Unit); }
    std::vector<FUnitId> GetAll() const override { return Module().GetAll(); }
    int GetCount() const override { return _units; }       // also the slots of units that died in this turn, which the old limits count
    std::vector<FUnitId> GetAt(FMapPosition Position) const override { return Module().GetAt(Position); }
    int CountAt(FMapPosition Position, FWizardId Wizard) const override { return Module().CountAt(Position, Wizard); }

    void SetOwner(FUnitId Unit, FWizardId Owner) override { Change([&](IUnits & It) { It.SetOwner(Unit, Owner); }); }
    void SetPosition(FUnitId Unit, FMapPosition Position, bool bIsInTower) override { Change([&](IUnits & It) { It.SetPosition(Unit, Position, bIsInTower); }); }
    void SetOrder(FUnitId Unit, EUnitOrder Order, FMapSquare Destination) override { Change([&](IUnits & It) { It.SetOrder(Unit, Order, Destination); }); }
    void SetMovesLeft(FUnitId Unit, int MovesLeft) override { Change([&](IUnits & It) { It.SetMovesLeft(Unit, MovesLeft); }); }
    void SetFinished(FUnitId Unit, bool bIsFinished) override { Change([&](IUnits & It) { It.SetFinished(Unit, bIsFinished); }); }
    void SetRoad(FUnitId Unit, int TurnsLeft, FMapSquare Start) override { Change([&](IUnits & It) { It.SetRoad(Unit, TurnsLeft, Start); }); }
    void SetDamage(FUnitId Unit, int Damage) override { Change([&](IUnits & It) { It.SetDamage(Unit, Damage); }); }
    void SetEnchantments(FUnitId Unit, uint32_t Enchantments) override { Change([&](IUnits & It) { It.SetEnchantments(Unit, Enchantments); }); }
    void SetMutations(FUnitId Unit, uint8_t Mutations) override { Change([&](IUnits & It) { It.SetMutations(Unit, Mutations); }); }
    void ApplyChaosChannels(FUnitId Unit) override { Change([&](IUnits & It) { It.ApplyChaosChannels(Unit); }); }
    void ApplyChaosChannels(FUnit & Unit) override { Module().ApplyChaosChannels(Unit); }
    void AddExperience(FUnitId Unit, int Amount) override { Change([&](IUnits & It) { It.AddExperience(Unit, Amount); }); }
    void UpdateLevel(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) override { Change([&](IUnits & It) { It.UpdateLevel(Unit, Enchantments); }); }
    void UpdateLevel(FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const override { Module().UpdateLevel(Unit, Enchantments); }
    void UpdateBaseLevel(FUnit & Unit) const override { Module().UpdateBaseLevel(Unit); }
    void SetMoveFailed(FUnitId Unit, bool bMoveFailed) override { Change([&](IUnits & It) { It.SetMoveFailed(Unit, bMoveFailed); }); }
    void SetDrawPriority(FUnitId Unit, int DrawPriority) override { Change([&](IUnits & It) { It.SetDrawPriority(Unit, DrawPriority); }); }

    FArmyTotals GetTotals(FWizardId Wizard) const override { return Module().GetTotals(Wizard); }
    int GetGoldUpkeep(FUnitId Unit) const override { return Module().GetGoldUpkeep(Unit); }
    int GetManaUpkeep(FUnitId Unit) const override { return Module().GetManaUpkeep(Unit); }
    int GetMoves(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) const override { return Module().GetMoves(Unit, Enchantments); }
    int GetMaxHits(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) const override { return Module().GetMaxHits(Unit, Enchantments); }
    int GetGoldUpkeep(const FUnit & Unit) const override { return Module().GetGoldUpkeep(Unit); }
    int GetManaUpkeep(const FUnit & Unit) const override { return Module().GetManaUpkeep(Unit); }
    int GetMoves(const FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const override { return Module().GetMoves(Unit, Enchantments); }
    int GetMaxHits(const FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const override { return Module().GetMaxHits(Unit, Enchantments); }
    int GetFame(FWizardId Wizard, const FOverlandEnchantmentSet & Enchantments) const override { return Module().GetFame(Wizard, Enchantments); }
    FStackMoves GetStackMoves(const std::vector<FUnitId> & Stack) const override { return Module().GetStackMoves(Stack); }
    std::vector<FUnitId> GetBoatRiders(const std::vector<FUnitId> & Stack) const override { return Module().GetBoatRiders(Stack); }
    FStackMoves GetStackMoves(const std::vector<FUnit> & Stack) const override { return Module().GetStackMoves(Stack); }
    std::vector<size_t> FindBoatRiders(const std::vector<FUnit> & Stack) const override { return Module().FindBoatRiders(Stack); }
    // By slots, because the order decides between equals
    std::optional<FUnitId> FindWeakestOfTooMany(FMapPosition Position) const override
    {
        const FUnitId Weakest = ToUnitId(OldGameBridge::FindWeakestOfTooMany(Position.Square.X, Position.Square.Y, static_cast<int>(Position.Plane)));
        return Weakest.IsValid() ? std::optional(Weakest) : std::nullopt;
    }
    size_t FindWeakest(const std::vector<FUnit> & Stack) const override { return Module().FindWeakest(Stack); }

    const FHeroRoster & GetHeroes(FWizardId Wizard) const override { return Module().GetHeroes(Wizard); }
    void SetHeroes(FWizardId, FHeroRoster) override { NotConnected(0); }
    std::optional<EUnitType> PickHero(FWizardId Wizard, EHeroClass Class, std::optional<int> Fame) override { return Module().PickHero(Wizard, Class, Fame); }
    bool HasFreeHeroSlot(FWizardId Wizard) const override { return Module().HasFreeHeroSlot(Wizard); }
    std::optional<int> FindFreeHeroSlot(FWizardId Wizard) const override { return Module().FindFreeHeroSlot(Wizard); }
    std::optional<FUnitId> Hire(FWizardId Wizard, EUnitType Hero, FMapPosition Position) override
    {
        const std::optional<FUnitId> Hired = Change([&](IUnits & It) { return It.Hire(Wizard, Hero, Position); });
        RefreshHeroes(Wizard);
        return Hired;
    }
    std::optional<FUnitId> Resurrect(FWizardId Wizard, EUnitType Hero, FMapPosition Position, const FOverlandEnchantmentSet & Enchantments) override
    {
        const std::optional<FUnitId> Brought = Change([&](IUnits & It) { return It.Resurrect(Wizard, Hero, Position, Enchantments); });
        RefreshHeroes(Wizard);
        return Brought;
    }
    void SetHeroName(FUnitId Hero, const std::string & Name) override
    {
        Change([&](IUnits & It) { It.SetHeroName(Hero, Name); });
        const FUnit & Named = *Module().Find(Hero);
        if(ToPlayerIndex(Named.Owner) == HUMAN_PLAYER_IDX)
        {
            OldGameBridge::SetHeroName(ToIndex(Named.Type), Name.c_str());      // for when he comes back
        }
    }
    void SetHeroItem(FUnitId Hero, int Slot, FItemId Item) override { Change([&](IUnits & It) { It.SetHeroItem(Hero, Slot, Item); }); }
    std::optional<EUnitType> PickPrisoner(FWizardId Wizard) override
    {
        const int16_t Hero = PickRandomHero(ToPlayerIndex(Wizard), true, static_cast<int>(EHeroClass::Hero));
        return (Hero > ST_UNDEFINED) ? std::optional(static_cast<EUnitType>(Hero)) : std::nullopt;
    }

    // Original bug: the weakest one of a full fortress leaves, although the hero is not there.
    std::optional<FUnitId> AddPrisoner(FWizardId Wizard, EUnitType Hero, FMapPosition Position) override
    {
        AddAcceptedHero(ToPlayerIndex(Wizard), ToIndex(Hero));
        s_UNIT & Unit = _UNITS[_units - 1];
        Unit.wx = Position.Square.X;
        Unit.wy = Position.Square.Y;
        Unit.wp = static_cast<int>(Position.Plane);
        const FUnitId Id = ToUnitId(_units - 1);
        return Id.IsValid() ? std::optional(Id) : std::nullopt;
    }

    std::optional<FMercenaryOffer> RollMercenaries(const FMercenaryInput & Input) override { return Module().RollMercenaries(Input); }

    void RefreshMoves(const FOverlandEnchantmentSet & Enchantments) override { Change([&](IUnits & It) { It.RefreshMoves(Enchantments); }); }
    void Train(const FOverlandEnchantmentSet & Enchantments, FWizardId TimeStop, const std::function<bool(FUnitId)> & ResistsStasis) override
    {
        Change([&](IUnits & It) { It.Train(Enchantments, TimeStop, ResistsStasis); });
    }
    void Heal(const FOverlandEnchantmentSet & Enchantments, FWizardId TimeStop, const std::vector<FGarrisonedTown> & Towns) override
    {
        Change([&](IUnits & It) { It.Heal(Enchantments, TimeStop, Towns); });
    }

    void SetUpkeepPercent(FWizardId Wizard, int Percent) override { Module().SetUpkeepPercent(Wizard, Percent); }

    void TakeOver(std::vector<FUnit>) override { NotConnected(0); }
    void Overwrite(const FUnit & Unit) override { Change([&](IUnits & It) { It.Overwrite(Unit); }); }
    FUnitId Adopt(const FUnit & Unit) override { return Change([&](IUnits & It) { return It.Adopt(Unit); }); }
    void Forget(FUnitId Unit) override { Change([&](IUnits & It) { It.Forget(Unit); }); }
    void Serialize(FArchive &) override { NotConnected(0); }
};

} // namespace


FUnitTypeTable OldGameBridge::MakeUnitTypeTable()
{
    // The old code calculates the upkeep when its resources and a game are loaded, and until then others may still use the numbers from before.
    const std::vector<s_UNIT_TYPE> Before(std::begin(_unit_type_table), std::end(_unit_type_table));
    Units_Upkeeps();
    Patch_Units_Upkeep_And_Sound();
    const std::vector<s_UNIT_TYPE> OldTable(std::begin(_unit_type_table), std::end(_unit_type_table));
    std::copy(Before.begin(), Before.end(), std::begin(_unit_type_table));

    FUnitTypeTable Table;
    for(const s_UNIT_TYPE & Old : OldTable)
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


FHeroRoster OldGameBridge::ReadHeroes(FWizardId Wizard)
{
    const IUnits & Units = GetSession().GetUnits();
    const FHeroRoster & Before = Units.GetHeroes(Wizard);
    std::vector<FHero> Candidates;
    std::vector<FHero> InService;
    std::vector<FHero> Dead;
    for(int Index = 0; Index < NUM_HERO_TYPES; Index++)
    {
        const EUnitType Type = static_cast<EUnitType>(Index);
        const s_HERO & Old = OldHero(Wizard, Type);
        FHero Hero;
        Hero.Type = Type;
        Hero.Abilities = Old.abilities;
        Hero.CastingSkill = Old.Casting_Skill;
        std::transform(std::begin(Old.Spells), std::end(Old.Spells), Hero.Spells.begin(), [](uint8_t Spell) { return static_cast<ESpell>(Spell); });
        if(const FHero * Known = Before.Find(Type))
        {
            Hero.Name = Known->Name;
            Hero.Experience = Known->Experience;
        }
        if(Old.Level >= 0)
        {
            Hero.Level = Old.Level;
            Candidates.push_back(Hero);
        }
        else if(Old.Level == GoneLevel)
        {
            const std::vector<FUnitId> All = Units.GetAll();
            const auto Found = std::find_if(All.begin(), All.end(), [&](FUnitId Id)
            {
                const FUnit & Unit = *Units.Find(Id);
                return Unit.Hero && (Unit.Owner == Wizard) && (Unit.Type == Type);
            });
            if(Found != All.end())
            {
                Hero.Unit = *Found;
                Hero.Level = (Before.Find(Type) != nullptr) ? Before.Find(Type)->Level : 0;
                InService.push_back(Hero);
            }
        }
        else if(Type != EUnitType::HeroChosen)      // never comes back
        {
            Hero.Level = -Old.Level - 1;
            if(ToPlayerIndex(Wizard) == HUMAN_PLAYER_IDX)
            {
                Hero.Name = ToString(hero_names_table[Index].name);
                Hero.Experience = hero_names_table[Index].experience_points;
            }
            Dead.push_back(Hero);
        }
    }
    return FHeroRoster(std::move(Candidates), std::move(InService), std::move(Dead));
}


void OldGameBridge::TakeOverHeroes(FWizardId Wizard)
{
    GetSession().GetUnits().SetHeroes(Wizard, ReadHeroes(Wizard));
}


void OldGameBridge::RefreshHeroes(FWizardId Wizard)
{
    const FHeroRoster & Heroes = GetSession().GetUnits().GetHeroes(Wizard);
    for(int Index = 0; Index < NUM_HERO_TYPES; Index++)
    {
        OldHero(Wizard, static_cast<EUnitType>(Index)).Level = GoneLevel;
    }
    for(const FHero & Hero : Heroes.GetCandidates())
    {
        OldHero(Wizard, Hero.Type).Level = static_cast<int16_t>(Hero.Level);
    }
    for(const FHero & Hero : Heroes.GetDead())
    {
        OldHero(Wizard, Hero.Type).Level = static_cast<int16_t>(-Hero.Level - 1);
    }
}


std::unique_ptr<IUnits> OldGameBridge::CreateUnits()
{
    return std::make_unique<FLinkedUnits>();
}
