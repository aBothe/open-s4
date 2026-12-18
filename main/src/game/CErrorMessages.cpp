/* game/CErrorMessages.cpp - CErrorMessages::Text (0x4E3AF0), see game/CErrorMessages.hpp */
#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CErrorMessages.hpp"

#define ERROR_MESSAGE_TABLE ((const CErrorMessages::Entry *)0x00654544)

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
    StoreVtable<kVtable>(reinterpret_cast<void *>(kInstance));
}

void CC_CDECL S4R_CErrorMessages_SetVtableOnly()
{
    CErrorMessages::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
