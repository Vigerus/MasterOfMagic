#include <gtest/gtest.h>

#include "Support/OldGame.h"

int main(int argc, char ** argv)
{
    testing::InitGoogleTest(&argc, argv);
    const int Result = RUN_ALL_TESTS();
    FOldGame::Shutdown();
    return Result;
}
