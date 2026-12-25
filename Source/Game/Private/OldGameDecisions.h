#ifndef GAME_OLD_GAME_DECISIONS_H
#define GAME_OLD_GAME_DECISIONS_H

#include <memory>

#include "IDecisionMaker.h"

namespace OldGameBridge
{

// The windows for the person at the screen, the old AI for all others.
std::unique_ptr<IDecisionMaker> MakeDecisionMaker(int Player);

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_DECISIONS_H
