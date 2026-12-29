/* util/BugreportStringInitialiser.cpp - the initialiser of the Bugreport message file name (see BugreportStringInitialiser.hpp).
 */
#include "util/StaticStrings.hpp"
#include "util/BugreportStringInitialiser.hpp"
#include "util/StringInitialiserSteps.hpp"

namespace {

/* the global string at 0x7B8E80 that holds the Bugreport message file name */

} /* namespace */

/* 0x4E9DC0 (thiscall, no stack arguments; ret 0): the string at 0x7B8E80, assigned inline by the original */
void CC_THISCALL S4R_StaticStringInit_4E9DC0(void)
{
    util::AssignLiteralInlined(util::BugreportFileNameString(), "Bugreport\\Message.txt");
    S4R_NO_TAIL_JUMP();
}
