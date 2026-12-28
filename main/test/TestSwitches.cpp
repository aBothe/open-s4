/* The test entry points (see main\src\TestSwitches.hpp). Compiled only by build.cmd test, with S4R_TESTS and main\test on the
 * include path (tools\compile.ps1). They replace the weak stubs of the product build. */
#include "TestSwitches.hpp"
#include "s4.h"
#include "ai/AIDifferentialSelfTest.hpp"
#include "ai/AIProbe.hpp"
#include "astar/CAStar64SelfTest.hpp"

void S4R_PackedEncoderSelfTest(); /* main\test\io\PackedEncoderTest.cpp (S4REBUILD_ENCTEST=1) */
void S4R_PackedDecoderSelfTest(); /* main\test\io\PackedDecoderTest.cpp (S4REBUILD_DECTEST=1) */
void S4R_MapAccessCodecSelfTest(); /* main\test\io\MapAccessCodecTest.cpp (S4REBUILD_MAPTEST=1) */

void S4R_TestSwitchAI()
{
    game::ai::AIDifferentialRunOnce(); /* S4REBUILD_SELFTEST=aidiff, once */
    game::ai::AIProbeRunOnce();        /* S4REBUILD_SELFTEST=probe, once */
}

void S4R_TestSwitchLoop()
{
    /* S4REBUILD_ENCTEST=1 runs the packed encoder comparison; S4REBUILD_DECTEST=1 the decoder's; the path search's
     * self-test on a synthetic map is S4REBUILD_SELFTEST=astar (main\test\astar) */
    char flag[8];
    if (GetEnvironmentVariableA("S4REBUILD_ENCTEST", flag, sizeof flag) && flag[0] == '1')
        S4R_PackedEncoderSelfTest();
    if (GetEnvironmentVariableA("S4REBUILD_DECTEST", flag, sizeof flag) && flag[0] == '1')
        S4R_PackedDecoderSelfTest();
    if (GetEnvironmentVariableA("S4REBUILD_MAPTEST", flag, sizeof flag) && flag[0] == '1')
        S4R_MapAccessCodecSelfTest();
    if (GetEnvironmentVariableA("S4REBUILD_SELFTEST", flag, sizeof flag) && lstrcmpA(flag, "astar") == 0)
        game::astar::CAStar64SelfTest();
}
