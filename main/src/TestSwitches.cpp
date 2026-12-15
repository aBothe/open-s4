/* The weak stubs of the test entry points (see TestSwitches.hpp). The product build has no test code; main\test\TestSwitches.cpp
 * defines the strong versions when build.cmd test links it. */
#include "TestSwitches.hpp"

__attribute__((weak)) void S4R_TestSwitchAI() {}
__attribute__((weak)) void S4R_TestSwitchLoop() {}
