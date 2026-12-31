#ifndef MAGIC_GAME_INSTANCE_H
#define MAGIC_GAME_INSTANCE_H

#include <memory>
#include <string>

#include "ISession.h"
#include "NextStep.h"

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

    // What happens after a screen. Each returns what comes next.
    FNextStep Handle(FNextScreen);
    FNextStep Handle(FMainMenu);
    FNextStep Handle(const FStartGame & Step);
    FNextStep Handle(const FLoadGame & Step);
    FNextStep Handle(FQuitProgram);

    // From now on the old code plays with this session, or with none. Returns the one before.
    std::unique_ptr<ISession> Play(std::unique_ptr<ISession> NewSession);

    FStartOptions Options;

    FStaticData Data;

    // The game that is played, none in the main menu
    std::unique_ptr<ISession> Session;
};

#endif // MAGIC_GAME_INSTANCE_H
