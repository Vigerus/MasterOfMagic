#ifndef MAGIC_GAME_INSTANCE_H
#define MAGIC_GAME_INSTANCE_H

#include <memory>
#include <string>

#include "ISession.h"
#include "StaticData.h"

// From the command line
struct FStartOptions
{
    bool bSkipIntro = false;
    bool bContinue = false;         // --continue
    std::string LoadFileName;       // --load
};

// The running program: Platform must be started before, the engine and the static data are loaded here, once.
class FGameInstance
{
public:
    explicit FGameInstance(FStartOptions InOptions);

    // The screens, until the player quits. Returns the exit code.
    int Run();

private:
    void ShowIntro();

    FStartOptions Options;

    FUnitTypeTable UnitTypes;
    FSpellTable Spells;

    // The game that is played. For now the old code, started by Screen_Control(), plays without it.
    std::unique_ptr<ISession> Session;
};

#endif // MAGIC_GAME_INSTANCE_H
