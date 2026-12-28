/* SSystemInfo_Release.cpp - util::SSystemInfo::ReleaseStrings, the atexit destructor of the start-up info (original 0x4E2650).
 *
 * The original: when bit 0x01 of the guard byte 0x7B8A21 is set it returns; otherwise it sets the bit, releases the string at
 * block +0x44 (object 0x7B8B1C, ptr at 0x7B8B20) and then Csd() (object 0x7B8AE8, ptr at 0x7B8AEC). Each release is the inlined
 * std::string release (msvc6::MsvcString::ReleaseShared), which clears ptr, len and res. Plain ret, no arguments.
 */
#include "engine/ExeImage.hpp"
#include "util/SSystemInfo.hpp"

namespace util {

namespace {

/* the guard byte at 0x7B8A21: bit 0x01 is set once the strings are released */
uint8_t &ReleaseGuardByte()
{
    return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8A21));
}

} /* namespace */

/* 0x4E2650 (cdecl, no arguments, ret 0) */
void SSystemInfo::ReleaseStrings()
{
    uint8_t &guard = ReleaseGuardByte();
    if (guard & 0x01)
        return;
    guard = static_cast<uint8_t>(guard | 0x01);

    /* block +0x44: the string at 0x7B8B1C (its use is not known; the original releases it first) */
    reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x007B8B1C))->ReleaseShared();
    Csd().ReleaseShared();
}

}

void CC_CDECL S4R_SSystemInfo_ReleaseStrings(void)
{
    util::SSystemInfo::ReleaseStrings();
    S4R_NO_TAIL_JUMP();
}
