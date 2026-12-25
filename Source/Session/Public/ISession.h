#ifndef SESSION_I_SESSION_H
#define SESSION_I_SESSION_H

#include <cstdint>
#include <memory>

#include "GameEvents.h"
#include "GameSettings.h"
#include "StaticData.h"

class IBattlePathfinder;
class IHeroes;
class IItems;
class ILairs;
class IMapPathfinder;
class ITowns;
class IUnits;
class IWizards;
struct FOldModules;

// One game. For now it only owns the rules modules; the turns, actions and views come with step 8.
class ISession
{
public:
    virtual ~ISession() = default;

    // For connecting the old code, until it goes through actions and views.
    virtual IWizards & GetWizards() = 0;
    virtual IItems & GetItems() = 0;
    virtual IHeroes & GetHeroes() = 0;
    virtual IUnits & GetUnits() = 0;
    virtual ITowns & GetTowns() = 0;
    virtual ILairs & GetLairs() = 0;
    virtual const IMapPathfinder & GetMapPathfinder() const = 0;
    virtual const IBattlePathfinder & GetBattlePathfinder() const = 0;
    virtual FGameEvents & GetEvents() = 0;
    // The old code creates the session before a game is chosen.
    virtual void SetSettings(const FGameSettings & Settings) = 0;

    // Writes or reads one block per module.
    virtual void Serialize(FArchive & Archive) = 0;
};

// The static data must live as long as the session.
std::unique_ptr<ISession> CreateSession(const FStaticData & Data, const FGameSettings & Settings, uint32_t Seed);

// For the old code: its modules are used where they are not empty.
std::unique_ptr<ISession> CreateSession(const FStaticData & Data, const FGameSettings & Settings, uint32_t Seed, FOldModules OldModules);

#endif // SESSION_I_SESSION_H
