/* game/ai/AIDifferentialSelfTest.hpp - the differential self-test of the rebuilt cell searches (0x509370 and 0x51DA40).
   Compiled only in the test build (`build.cmd test`). Started from the rebuilt derived ClearTargets (0x515C30) when the
   environment variable S4REBUILD_SELFTEST is "aidiff" (see GameStart.cpp and taskforce::CAITaskForce.cpp). For each random input the
   rebuilt function and the original are run on the live map; the original's five hooked bytes are swapped back in only for
   its call. Logs the mismatch count per function with S4R_Log. */
#ifdef S4R_TESTS

#ifndef S4R_AIDIFFERENTIALSELFTEST_HPP
#define S4R_AIDIFFERENTIALSELFTEST_HPP

namespace game::ai {

/* runs the comparisons; returns the number of mismatches */
int AIDifferentialSelfTest();

/* runs the comparisons once, when S4REBUILD_SELFTEST is "aidiff" (called from the rebuilt ClearTargets, 0x515C30, on its first call) */
void AIDifferentialRunOnce();

}

#endif
#endif
