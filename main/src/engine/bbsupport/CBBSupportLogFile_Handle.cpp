/*
 * CBBSupportLogFile_Handle.cpp - the handle test of CBBSupportLogFile (BB_Support.dll, 0x180011CB). See CBBSupportLogFile.hpp.
 */
#include "msvc6.h"
#include "engine/bbsupport/CBBSupportLogFile.hpp"

namespace engine {
namespace bbsupport {

/* 0x180011CB (stdcall, ret 4): mov ecx, [esp+4]; xor eax, eax; cmp [ecx+0x10], eax; setne al; ret 4 */
bool CBBSupportLogFile::HasHandle(const CBBSupportLogFile *logFile)
{
    return logFile->handle != nullptr;
}

/* ---- hook thunk ---- */

bool CC_STDCALL S4R_CBBSupportLogFile_HasHandle(const CBBSupportLogFile *logFile)
{
    bool result = CBBSupportLogFile::HasHandle(logFile);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace bbsupport */
} /* namespace engine */
