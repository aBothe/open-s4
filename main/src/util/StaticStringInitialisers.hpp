/* util/StaticStringInitialisers.hpp - the initialisers of the game's global strings (the counterparts of the destructors in
 * StaticStrings.hpp). Each one is entered through a static-initialiser wrapper that loads ecx with nothing the port can use, so
 * every thunk takes ecx as its only argument (CC_THISCALL) and reads the flag byte from it, as the original does.
 *
 * 0x4A96A0 writes the record at 0x794C08 (the selectedIds record of the CInputProcessor object; the same 16-byte layout).
 */
#ifndef S4R_UTIL_STATICSTRINGINITIALISERS_HPP
#define S4R_UTIL_STATICSTRINGINITIALISERS_HPP

#include "msvc6.h"
#include "msvc6_string.h"

/* 0x4A96A0 (thiscall, the flag from ecx; ret 0): the record at 0x794C08 */
void CC_THISCALL S4R_StaticStringInit_4A96A0(uintptr_t registerValue);
/* 0x4E7F70 (thiscall, the flag from ecx; ret 0): the wide string at 0x7B8D00 */
void CC_THISCALL S4R_StaticStringInit_4E7F70(uintptr_t registerValue);
/* 0x4E8080 (thiscall, the flag from ecx; ret 0): the string at 0x7B8C38 */
void CC_THISCALL S4R_StaticStringInit_4E8080(uintptr_t registerValue);
/* 0x4E8120 (thiscall, the flag from ecx; ret 0): the string at 0x7B8C98 */
void CC_THISCALL S4R_StaticStringInit_4E8120(uintptr_t registerValue);
/* 0x4E81C0 (thiscall, the flag from ecx; ret 0): the string at 0x7B8B88 */
void CC_THISCALL S4R_StaticStringInit_4E81C0(uintptr_t registerValue);
/* 0x4E8260 (thiscall, the flag from ecx; ret 0): the string at 0x7B8CF0 */
void CC_THISCALL S4R_StaticStringInit_4E8260(uintptr_t registerValue);
/* 0x4E8300 (thiscall, the flag from ecx; ret 0): the string at 0x7B8E10 */
void CC_THISCALL S4R_StaticStringInit_4E8300(uintptr_t registerValue);
/* 0x4E83A0 (thiscall, the flag from ecx; ret 0): the string at 0x7B8E50 */
void CC_THISCALL S4R_StaticStringInit_4E83A0(uintptr_t registerValue);
/* 0x4F5790 (thiscall, the flag from ecx; ret 0): the string at 0x7D20D0 */
void CC_THISCALL S4R_StaticStringInit_4F5790(uintptr_t registerValue);
/* 0x4E9BB0 (thiscall, the string at ecx; the flag is the top byte of ecx; ret 0) */
void CC_THISCALL S4R_StaticString_Construct_4E9BB0(msvc6::MsvcString *string);

#endif
