/* game/CErrorMessages.cpp - CErrorMessages::Text (0x4E3AF0), see game/CErrorMessages.hpp */
#include "msvc6.h"
#include "game/CErrorMessages.hpp"
#include "BBSupportImports.h"

namespace {
/* 0x654544: entry 0's aux is the message name of the missing CD; the original's aux of entry 1 is the address of the object,
   which nothing reads */
constexpr CErrorMessages::Entry kErrorMessageTable[2] = {
    {"Unknown Error", "F_NO_CD_FND"},
    {"Could not find a Settlers IV CD-ROM.\n\nPlease insert a Settlers IV CD-ROM in any CD drive.", nullptr},
};
}

namespace {
/* the object's storage (the original's global at 0x7B8B3C, moved here): zeroed, and the constructor sets the vptr */
alignas(8) uint8_t s_errorMessagesStorage[sizeof(CErrorMessages)];
} /* namespace */

CErrorMessages *CErrorMessages::Instance()
{
    return reinterpret_cast<CErrorMessages *>(s_errorMessagesStorage);
}

/* 0x4E3AF0 (see the header) */
const char *CErrorMessages::Text(const uint32_t *code)
{
    uint32_t value = *code;
    int index = ((int)value == 1) ? 1 : 0;
    return kErrorMessageTable[index].text;
}

/* 0x4E3AF0 (slot 0; thiscall, one stack argument; ret 4) */
const char *CC_THISCALL S4R_CErrorMessages_Text(CErrorMessages *self, const uint32_t *code)
{
    const char *const r = self->CErrorMessages::Text(code);
    S4R_NO_TAIL_JUMP();
    return r;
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

/* 0x4E3B20 (cdecl, no arguments; ret 0): constructs the object at Instance(); the vptr is the class's own */
void CErrorMessages::ConstructInstance()
{
    new (Instance()) CErrorMessages;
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

/* 0x4E3A20 (see the header). The key is the aux string of entry 0 (the dword at 0x654548 in the original). */
uint32_t *CErrorMessages::FindCode(uint32_t *code, const char *name)
{
    *code = 0;
    if (name != nullptr && name[0] != '\0') {
        const char *const key = static_cast<const char *>(kErrorMessageTable[0].aux);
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
