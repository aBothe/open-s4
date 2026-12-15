/* game/ai/AIProbe.hpp - a test-only probe that counts the calls of an original function it does not rebuild.
   Compiled only in the test build (`build.cmd test`). Started from the rebuilt derived ClearTargets (0x515C30) when the
   environment variable S4REBUILD_SELFTEST is "probe" (see taskforce::CAITaskForce.cpp). The probe patches the function's first five
   bytes with a jump to a stub that counts the call, runs the copied original instructions and jumps back, so the function
   behaves as before. The first call and every 100th call are logged with S4R_Log. */
#ifdef S4R_TESTS

#ifndef S4R_AIPROBE_HPP
#define S4R_AIPROBE_HPP

namespace game::ai {

/* installs the probes once; the probed functions: 0x5171B0 (five bytes) and 0x517000 (seven bytes, the first two instructions) */
void AIProbeRunOnce();

}

#endif
#endif
