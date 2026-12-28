/* game/CErrorMessages.cpp - CErrorMessages::Text (0x4E3AF0), see game/CErrorMessages.hpp */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CErrorMessages.hpp"
#include "BBSupportImports.h"

#define ERROR_MESSAGE_TABLE ((const CErrorMessages::Entry *)EXE_ADDRESS(0x00654544))

const char *CC_STDCALL CErrorMessages::Text(const uint32_t *code)
{
    uint32_t value = *code;
    int index = ((int)value == 1) ? 1 : 0;
    return ERROR_MESSAGE_TABLE[index].text;
}

/* 0x4E3AE0 */
uint32_t CC_FASTCALL CErrorMessages::ReadCode(const uint32_t *code)
{
    return *code;
}

uint32_t CC_FASTCALL S4R_CErrorMessages_ReadCode(const uint32_t *code)
{
    const uint32_t r = CErrorMessages::ReadCode(code);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4E3B20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void CErrorMessages::SetVtableOnly()
{
    StoreVtable(reinterpret_cast<void *>(kInstance), reinterpret_cast<const void *>(kVtable));
}

void CC_CDECL S4R_CErrorMessages_SetVtableOnly()
{
    CErrorMessages::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

namespace {

/* the two strings are equal (the original's pairwise compare, which ends at the first zero) */
bool SameString(const char *a, const char *b)
{
    for (;;) {
        if (*a != *b)
            return false;
        if (*a == '\0')
            return true;
        ++a;
        ++b;
    }
}

} /* namespace */

/* 0x4E3A20 (see the header). The key is the aux string of entry 0 (the dword at 0x654548). */
uint32_t *CErrorMessages::FindCode(uint32_t *code, const char *name)
{
    *code = 0;
    if (name != nullptr && name[0] != '\0') {
        const char *const key = static_cast<const char *>(ERROR_MESSAGE_TABLE[0].aux);
        if (SameString(name, key)) {
            *code = 1;
            return code;
        }
    }
    uint32_t &failures = Failures();
    ++failures;
    BBSupportTracePrintF(3, "Unkwown error message <%s>!", (name != nullptr) ? name : "NULL");
    return code;
}

uint32_t *CC_THISCALL S4R_CErrorMessages_FindCode(uint32_t *code, const char *name)
{
    uint32_t *const r = CErrorMessages::FindCode(code, name);
    S4R_NO_TAIL_JUMP();
    return r;
}
