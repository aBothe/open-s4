/* StaticStrings.cpp - the atexit destructors of the game's global std::string objects (see StaticStrings.hpp).
 *
 * Originals: 0x4DD010 (unguarded), 0x4E7FA0, 0x4E80B0, 0x4E8150, 0x4E81F0, 0x4E8290, 0x4E8330, 0x4E83D0 (guarded by a bit of
 * 0x7B8B73 / 0x7B8B74), 0x4E9EB0 (unguarded). Each is 69 to 91 bytes and ends in a plain ret.
 *
 * 0x4E7FA0 releases the wide player name (CConfigManager::PlayerNameW): its count byte is at ptr - 1 and its allocation
 * starts one character (2 bytes) before the text.
 */
#include "util/MapFileNameFormats.hpp"
#include "util/StaticStrings.hpp"
#include "msvc6_string.h"
#include "config/CConfigManager.hpp"

namespace {

/* the string of a destructor without a guard: release it at once (the original's inlined release) */
inline void ReleaseStaticString(uintptr_t objectAddress)
{
    util::StaticStringAt(objectAddress).ReleaseShared();
}

/* the byte 0x7B8B73; bit 0x20 guards the wide player name. The same byte holds bits of the config variables
 * (configvars.inc), so the name rests on this destructor only. */
uint8_t &WidePlayerNameGuard() { static uint8_t value{}; return value; } /* 0x7B8B73 */

}

/* 0x4DD010 (cdecl, ret 0): the string at 0x7B8930 (ptr 0x7B8934) */
void CC_CDECL S4R_StaticString_4DD010(void)
{
    ReleaseStaticString(reinterpret_cast<uintptr_t>(&::util::MapFileNameFormats::tutorial));
    S4R_NO_TAIL_JUMP();
}

/* 0x4E7FA0 (cdecl, ret 0): guard 0x7B8B73 bit 0x20, the wide player name (0x7B8D00) */
void CC_CDECL S4R_StaticString_4E7FA0(void)
{
    uint8_t &guard = WidePlayerNameGuard();
    if (guard & 0x20)
        return;
    guard = static_cast<uint8_t>(guard | 0x20);

    msvc6::MsvcWString &name = *config::CConfigManager::PlayerNameW();
    if (name.ptr) {
        uint8_t *count = reinterpret_cast<uint8_t *>(name.ptr) - 1;
        if (*count != 0 && *count != 0xFF)
            --*count;
        else
            msvc6::OperatorDelete(reinterpret_cast<uint8_t *>(name.ptr) - 2);
    }
    name.ptr = 0;
    name.len = 0;
    name.res = 0;
    S4R_NO_TAIL_JUMP();
}

/* 0x4E80B0 (cdecl, ret 0): guard 0x7B8B74 bit 0x01, the string at 0x7B8C38 (ptr 0x7B8C3C) */
void CC_CDECL S4R_StaticString_4E80B0(void)
{
    util::ReleaseStaticStringOnce(util::DestructorGuard(),0x01, reinterpret_cast<uintptr_t>(config::CConfigManager::HelpUrlEnglish()));
    S4R_NO_TAIL_JUMP();
}

/* 0x4E8150 (cdecl, ret 0): guard 0x7B8B74 bit 0x02, the string at 0x7B8C98 (ptr 0x7B8C9C) */
void CC_CDECL S4R_StaticString_4E8150(void)
{
    util::ReleaseStaticStringOnce(util::DestructorGuard(),0x02, reinterpret_cast<uintptr_t>(config::CConfigManager::HelpUrlGerman()));
    S4R_NO_TAIL_JUMP();
}

/* 0x4E81F0 (cdecl, ret 0): guard 0x7B8B74 bit 0x04, the string at 0x7B8B88 (ptr 0x7B8B8C) */
void CC_CDECL S4R_StaticString_4E81F0(void)
{
    util::ReleaseStaticStringOnce(util::DestructorGuard(),0x04, reinterpret_cast<uintptr_t>(config::CConfigManager::NormUrlEnglish()));
    S4R_NO_TAIL_JUMP();
}

/* 0x4E8290 (cdecl, ret 0): guard 0x7B8B74 bit 0x08, the string at 0x7B8CF0 (ptr 0x7B8CF4) */
void CC_CDECL S4R_StaticString_4E8290(void)
{
    util::ReleaseStaticStringOnce(util::DestructorGuard(),0x08, reinterpret_cast<uintptr_t>(config::CConfigManager::NormUrlGerman()));
    S4R_NO_TAIL_JUMP();
}

/* 0x4E8330 (cdecl, ret 0): guard 0x7B8B74 bit 0x10, the string at 0x7B8E10 (ptr 0x7B8E14) */
void CC_CDECL S4R_StaticString_4E8330(void)
{
    util::ReleaseStaticStringOnce(util::DestructorGuard(),0x10, reinterpret_cast<uintptr_t>(config::CConfigManager::ManualUrl()));
    S4R_NO_TAIL_JUMP();
}

/* 0x4E83D0 (cdecl, ret 0): guard 0x7B8B74 bit 0x20, the string at 0x7B8E50 (ptr 0x7B8E54) */
void CC_CDECL S4R_StaticString_4E83D0(void)
{
    util::ReleaseStaticStringOnce(util::DestructorGuard(),0x20, reinterpret_cast<uintptr_t>(config::CConfigManager::TipsUrl()));
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9EB0 (cdecl, ret 0): the string at 0x7B8E80 (ptr 0x7B8E84; its allocator byte at 0x7B8E80 is set by the Bugreport
 * assign at 0x4E9DC0, BugreportStringInitialiser.cpp) */
void CC_CDECL S4R_StaticString_4E9EB0(void)
{
    ReleaseStaticString(reinterpret_cast<uintptr_t>(&util::BugreportFileNameString()));
    S4R_NO_TAIL_JUMP();
}

/* 0x5326F0 (cdecl, ret 0): the string at 0xA0A520 (ptr 0xA0A524, len 0xA0A528, res 0xA0A52C): the same release as the
 * destructors above (the count byte at ptr - 1, the block freed at ptr - 1 when the count is 0 or 0xFF), then ptr, len and
 * res are zeroed. The listing stores 0 to the three dwords after the release; the allocator byte at +0 is not touched. */
void CC_CDECL S4R_StaticString_5326F0(void)
{
    ReleaseStaticString(reinterpret_cast<uintptr_t>(&util::AddOnPictureSpeechFormatString()));
    S4R_NO_TAIL_JUMP();
}

/* 0x532600 (cdecl, no arguments; ret 0): the dynamic initializer of the string at 0xA0A520 from the literal at 0x660A58. The
 * listing stores the top byte of the saved ecx as the allocator byte; it is written as the empty allocator (0). */
void CC_CDECL S4R_StaticString_532600(void)
{
    msvc6::InitMsvcStringFromLiteral(util::AddOnPictureSpeechFormatString(), "Snd\\Campaign\\ao_picture%1i.mp3");
    S4R_NO_TAIL_JUMP();
}
