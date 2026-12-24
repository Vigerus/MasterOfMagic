#include "HireWindows.h"

#include <sstream>

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

namespace HireWindows
{

void StartWorld()
{
    FOldGame::StartNewWorld(12345);
    for(int Turn = 0; Turn < 3; Turn++)
    {
        FOldGame::PlayTurn();
    }
}


std::string DescribeNewUnits(int FirstSlot)
{
    std::ostringstream Text;
    for(int Slot = FirstSlot; Slot < _units; Slot++)
    {
        const s_UNIT & Unit = _UNITS[Slot];
        Text << "unit type " << static_cast<int>(Unit.type) << " level " << static_cast<int>(Unit.Level) << " experience " << static_cast<int>(Unit.XP)
            << " moves " << static_cast<int>(Unit.moves2) << " finished " << static_cast<int>(Unit.Finished)
            << " hero slot " << static_cast<int>(Unit.Hero_Slot) << "\n";
    }
    for(const s_OWNED_HERO & Hero : _players[Person].Heroes)
    {
        if(Hero.unit_idx != ST_UNDEFINED)
        {
            Text << "hero " << static_cast<const char *>(Hero.name) << "\n";
        }
    }
    return Text.str();
}

} // namespace HireWindows
