/* game/CErrorMessages.cpp - CErrorMessages::Text (0x4E3AF0), see game/CErrorMessages.hpp */
#include "s4.h"
#include "game/CErrorMessages.hpp"

#define ERROR_MESSAGE_TABLE ((const CErrorMessages::Entry *)0x00654544)

const char *CC_STDCALL CErrorMessages::Text(const uint32_t *code)
{
    uint32_t value = *code;
    int index = ((int)value == 1) ? 1 : 0;
    return ERROR_MESSAGE_TABLE[index].text;
}
