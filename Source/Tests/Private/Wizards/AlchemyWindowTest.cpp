#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "Platform.h"
#include "Platform_Keys.h"

#include "MagicScr.h"

#include "Support/OldGame.h"

// Without a header in the old code.
extern int16_t m_alchemy_conversion_direction;
extern int16_t m_alchemy_arrowbar_pos;
extern int16_t m_alchemy_amount;

namespace
{

// Moves the slider of the alchemy window and clicks on OK.
constexpr int FramesBeforeOk = 4;
int16_t AlchemySlider = 0;
int AlchemyFrames = 0;

void UseAlchemyWindow()
{
    if(++AlchemyFrames <= FramesBeforeOk)
    {
        m_alchemy_arrowbar_pos = AlchemySlider;
        return;
    }
    Platform_Keyboard_Buffer_Add_Key_Press(MOX_KEY_UNKNOWN, 0, 'O');
}

} // namespace


TEST(FAlchemyWindow, ExchangesWhatItShows)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(777);
    Platform_Register_Frame_Callback(UseAlchemyWindow);

    s_WIZARD & Person = _players[HUMAN_PLAYER_IDX];
    int MaxAmount = 0;
    for(const bool bGoldForMana : {true, false})
    {
        for(const bool bHasAlchemy : {false, true})
        {
            for(const int16_t Reserve : std::array<int16_t, 3>{101, 850, 29900})
            {
                for(const int16_t Slider : std::array<int16_t, 3>{3, 20, 53})
                {
                    Person.gold_reserve = bGoldForMana ? Reserve : 29800;
                    Person.mana_reserve = bGoldForMana ? 29800 : Reserve;
                    Person.alchemy = bHasAlchemy ? 1 : 0;

                    m_alchemy_conversion_direction = bGoldForMana ? 1 : 0;
                    AlchemySlider = Slider;
                    AlchemyFrames = 0;
                    Alchemy_Popup(60, 60);

                    const int Received = m_alchemy_amount / (bHasAlchemy ? 1 : 2);
                    EXPECT_EQ(bGoldForMana ? Person.gold_reserve : Person.mana_reserve, Reserve - m_alchemy_amount);
                    EXPECT_EQ(bGoldForMana ? Person.mana_reserve : Person.gold_reserve, std::min(29800 + Received, 30000));
                    MaxAmount = std::max<int>(MaxAmount, m_alchemy_amount);
                }
            }
        }
    }
    EXPECT_EQ(MaxAmount, 999);
}
