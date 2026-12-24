/* SSystemInfo_OsNames.cpp - util::SSystemInfo::ConstructOsNames, the static initializer of the OS type names (original 0x4E2720).
 *
 * The original constructs the eleven std::string objects at 0x7B8A28 in order (empty, then assigned; the allocator byte comes
 * from an unwritten stack byte, stored here as 0). Its caller 0x4E2710 then registers their destructor with atexit (0x4E2A30).
 */
#include "util/SSystemInfo.hpp"

namespace util {

/* 0x4E2720 (cdecl, no arguments, ret 0) */
void SSystemInfo::ConstructOsNames()
{
    static const char *const kNames[kNumOsNames] = {
        "UNDEFINED",      "Windows 3.1 w/ win32s", "Windows 95A",  "Windows 95",   "Windows 98",    "Windows 98SE",
        "Windows ME",     "Windows 2xxx",          "Windows 2000", "Windows NT 3.5", "Windows NT 4.0",
    };
    for (int i = 0; i < kNumOsNames; ++i)
        OsNames()[i].Init(kNames[i]);
}

}

void CC_CDECL S4R_SSystemInfo_ConstructOsNames(void)
{
    util::SSystemInfo::ConstructOsNames();
    S4R_NO_TAIL_JUMP();
}
