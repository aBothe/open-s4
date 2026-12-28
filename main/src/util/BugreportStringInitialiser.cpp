/* util/BugreportStringInitialiser.cpp - the initialiser of the Bugreport message file name (see BugreportStringInitialiser.hpp).
 */
#include "engine/ExeImage.hpp"
#include "util/BugreportStringInitialiser.hpp"
#include "util/StringInitialiserSteps.hpp"

namespace {

/* the global string at 0x7B8E80 that holds the Bugreport message file name */
msvc6::MsvcString &BugreportFileNameString() { return *reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x007B8E80u)); }

} /* namespace */

/* 0x4E9DC0 (thiscall, no stack arguments; ret 0): the string at 0x7B8E80, assigned inline by the original */
void CC_THISCALL S4R_StaticStringInit_4E9DC0(void)
{
    util::AssignLiteralInlined(BugreportFileNameString(), "Bugreport\\Message.txt");
    S4R_NO_TAIL_JUMP();
}
