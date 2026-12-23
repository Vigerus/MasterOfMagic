#ifndef WORLD_LAIR_SUBSYSTEM_H
#define WORLD_LAIR_SUBSYSTEM_H

#include "ILairs.h"

// Skeleton: finds, saves and loads lairs. Nothing is generated, and nobody gets into one yet.
class FLairSubsystem final : public ILairs
{
public:
    explicit FLairSubsystem(std::vector<FLair> InLairs) : Lairs(std::move(InLairs)) {}

    void Generate(const FLairSites &, const FGameSettings &) override {}

    std::optional<FLairId> FindAt(FMapPosition Position) const override;
    std::optional<FLair> Find(FLairId Lair) const override;
    std::vector<FLair> GetAll() const override { return Lairs; }

    ELairResult Enter(FLairId, FWizardId, IPlayerDecisions &) override { return ELairResult::Declined; }

    bool HasRoomForRuins() const override { return false; }
    std::optional<FLairId> AddRuins(FMapPosition, const std::vector<FLairGuards> &, int) override { return std::nullopt; }

    void Serialize(FArchive & Archive) override;

private:
    std::vector<FLair> Lairs;
};

#endif // WORLD_LAIR_SUBSYSTEM_H
