#include <gtest/gtest.h>

#if defined(_MSC_VER)
#include <cstdio>
#include <cstdlib>

#include <crtdbg.h>
#endif

#include "Support/OldGame.h"

namespace
{

#if defined(_MSC_VER) && defined(_DEBUG)
int FailWithMessage(int Type, char * Message, int *)
{
    std::fprintf(stderr, "Visual Studio runtime: %s\n", Message);
    if(Type != _CRT_WARN)
    {
        std::fflush(stderr);
        std::_Exit(EXIT_FAILURE);
    }
    return 1;
}
#endif

// An error that the debug runtime of Visual Studio finds makes the test fail. Otherwise a box waits for a click.
void StopAtRuntimeErrors()
{
#if defined(_MSC_VER) && defined(_DEBUG)
    _CrtSetReportHook(FailWithMessage);
#endif
}

} // namespace

int main(int argc, char ** argv)
{
    StopAtRuntimeErrors();
    testing::InitGoogleTest(&argc, argv);
    const int Result = RUN_ALL_TESTS();
    FOldGame::Shutdown();
    return Result;
}
