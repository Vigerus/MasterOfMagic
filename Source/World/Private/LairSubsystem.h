#ifndef WORLD_LAIR_SUBSYSTEM_H
#define WORLD_LAIR_SUBSYSTEM_H

#include "ILairs.h"
#include "LairRewards.h"

class FLairSubsystem final : public ILairs
{
public:
    FLairSubsystem(const FUnitTypeTable & InUnitTypes, IWizards & InWizards, IUnits & InUnits, IItems & InItems, ISpells & InSpells,
        UBattleSubsystem & InBattles, IRandom & InRandom, FIdGenerator & InIds, FGameEvents & InEvents, std::vector<FLair> InLairs);

    void Generate(const FLairSites & Sites, const FGameSettings & Settings) override;

    std::optional<FLairId> FindAt(FMapPosition Position) const override;
    std::optional<FLair> Find(FLairId Lair) const override;
    std::vector<FLair> GetAll() const override { return Lairs; }

    ELairResult Enter(FLairId LairId, FWizardId Wizard, IPlayerDecisions & Decisions) override;

    bool HasRoomForRuins() const override;
    std::optional<FLairId> AddRuins(FMapPosition Position, const std::vector<FLairGuards> & Guards, int Gold) override;

    void TakeOver(std::vector<FLair> InLairs) override;
    void Serialize(FArchive & Archive) override;

private:
    bool AskToEnter(FLair & Lair, FWizardId Wizard, IPlayerDecisions & Decisions);
    bool FightGuards(FLair & Lair, FWizardId Wizard);
    void GiveReward(FLair & Lair, FWizardId Wizard, IPlayerDecisions & Decisions);
    void Clear(FLair & Lair);

    const FUnitTypeTable & UnitTypes;
    IWizards & Wizards;
    IUnits & Units;
    ISpells & Spells;
    UBattleSubsystem & Battles;
    IRandom & Random;
    FIdGenerator & Ids;
    FGameEvents & Events;
    FLairRewards Rewards;

    std::vector<FLair> Lairs;
};

#endif // WORLD_LAIR_SUBSYSTEM_H
