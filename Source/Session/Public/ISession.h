#ifndef SESSION_I_SESSION_H
#define SESSION_I_SESSION_H

#include <cstdint>
#include <memory>

#include "GameEvents.h"
#include "GameSettings.h"
#include "StaticData.h"

class IBattlePathfinder;
class ILairs;
class IMapPathfinder;
class IWizards;

// One game. For now it only owns the rules modules; the turns, actions and views come with step 8.
class ISession
{
public:
    virtual ~ISession() = default;

    // For connecting the old code, until it goes through actions and views.
    virtual IWizards & GetWizards() = 0;
    virtual ILairs & GetLairs() = 0;
    virtual const IMapPathfinder & GetMapPathfinder() const = 0;
    virtual const IBattlePathfinder & GetBattlePathfinder() const = 0;
    virtual FGameEvents & GetEvents() = 0;

    // Writes or reads one block per module.
    virtual void Serialize(FArchive & Archive) = 0;
};

// The tables must live as long as the session.
std::unique_ptr<ISession> CreateSession(const FUnitTypeTable & UnitTypes, const FSpellTable & Spells, const FGameSettings & Settings, uint32_t Seed);

#endif // SESSION_I_SESSION_H
