#ifndef S4R_TESTSWITCHES_HPP
#define S4R_TESTSWITCHES_HPP

/* The test entry points that main\src calls. The product build links the empty weak definitions in TestSwitches.cpp; the
 * test build (build.cmd test) links the strong ones in main\test\TestSwitches.cpp, which replace them. Nothing else in
 * main\src depends on the test build. */
void S4R_TestSwitchAI();   /* from the derived task force's target clear (0x515C30): the AI self-tests, once */
void S4R_TestSwitchLoop(); /* from WinMain, after the initialisation: the packed codec and path search self-tests */

#endif
