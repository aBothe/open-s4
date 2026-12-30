/* util/StaticStringInitialisers.cpp - the initialisers of the game's global strings (see StaticStringInitialisers.hpp).
 *
 * Each original starts with `push ecx` and reads its flag byte from [esp+3]: the top byte of the incoming ecx. The
 * static-initialiser wrappers do not set ecx to a fixed value, so the thunks read it from their register argument.
 */
#include "game/SMessageVector.hpp"
#include "config/CConfigManager.hpp"
#include "CInputProcessor.hpp"
#include "util/ConstructorInitialise.hpp"
#include "util/StaticStrings.hpp"
#include "util/StaticStringInitialisers.hpp"

namespace {

/* the narrow string at a fixed address, initialised with the flag byte of the register */
inline void InitStaticStringAt(uintptr_t objectAddress, uintptr_t registerValue)
{
    util::InitString(util::StaticStringAt(objectAddress), util::TopByteOfRegister(registerValue));
}

/* the wide string at a fixed address, initialised with the flag byte of the register */
inline void InitStaticWideStringAt(uintptr_t objectAddress, uintptr_t registerValue)
{
    util::InitWideString(*reinterpret_cast<msvc6::MsvcWString *>(objectAddress), util::TopByteOfRegister(registerValue));
}

}

/* 0x4A96A0 (thiscall, the flag from ecx; ret 0): the record at 0x794C08 (the same 16-byte layout as a string) */
void CC_THISCALL S4R_StaticStringInit_4A96A0(uintptr_t registerValue)
{
    InitStaticStringAt(reinterpret_cast<uintptr_t>(&::game::CInputProcessor::Instance().selectedIds), registerValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E7F70 (thiscall, the flag from ecx; ret 0): the wide string at 0x7B8D00 */
void CC_THISCALL S4R_StaticStringInit_4E7F70(uintptr_t registerValue)
{
    InitStaticWideStringAt(reinterpret_cast<uintptr_t>(config::CConfigManager::PlayerNameW()), registerValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E8080 (thiscall, the flag from ecx; ret 0): the string at 0x7B8C38 */
void CC_THISCALL S4R_StaticStringInit_4E8080(uintptr_t registerValue)
{
    InitStaticStringAt(reinterpret_cast<uintptr_t>(config::CConfigManager::HelpUrlEnglish()), registerValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E8120 (thiscall, the flag from ecx; ret 0): the string at 0x7B8C98 */
void CC_THISCALL S4R_StaticStringInit_4E8120(uintptr_t registerValue)
{
    InitStaticStringAt(reinterpret_cast<uintptr_t>(config::CConfigManager::HelpUrlGerman()), registerValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E81C0 (thiscall, the flag from ecx; ret 0): the string at 0x7B8B88 */
void CC_THISCALL S4R_StaticStringInit_4E81C0(uintptr_t registerValue)
{
    InitStaticStringAt(reinterpret_cast<uintptr_t>(config::CConfigManager::NormUrlEnglish()), registerValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E8260 (thiscall, the flag from ecx; ret 0): the string at 0x7B8CF0 */
void CC_THISCALL S4R_StaticStringInit_4E8260(uintptr_t registerValue)
{
    InitStaticStringAt(reinterpret_cast<uintptr_t>(config::CConfigManager::NormUrlGerman()), registerValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E8300 (thiscall, the flag from ecx; ret 0): the string at 0x7B8E10 */
void CC_THISCALL S4R_StaticStringInit_4E8300(uintptr_t registerValue)
{
    InitStaticStringAt(reinterpret_cast<uintptr_t>(config::CConfigManager::ManualUrl()), registerValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E83A0 (thiscall, the flag from ecx; ret 0): the string at 0x7B8E50 */
void CC_THISCALL S4R_StaticStringInit_4E83A0(uintptr_t registerValue)
{
    InitStaticStringAt(reinterpret_cast<uintptr_t>(config::CConfigManager::TipsUrl()), registerValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x4F5790 (thiscall, the flag from ecx; ret 0): the string at 0x7D20D0 */
void CC_THISCALL S4R_StaticStringInit_4F5790(uintptr_t registerValue)
{
    InitStaticStringAt(reinterpret_cast<uintptr_t>(&game::SMessageVector::Instance()), registerValue);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9BB0 (thiscall, the string at ecx; ret 0): the flag is the top byte of ecx, then ptr, len and res are zero */
void CC_THISCALL S4R_StaticString_Construct_4E9BB0(msvc6::MsvcString *string)
{
    util::InitString(*string, util::TopByteOfRegister(reinterpret_cast<uintptr_t>(string)));
    S4R_NO_TAIL_JUMP();
}
