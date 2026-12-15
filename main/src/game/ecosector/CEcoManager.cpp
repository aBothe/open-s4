/**
 * @file CEcoManager.cpp
 * @brief CEcoManager (namespace game::ecosector): the three vtable slots 73 to 75 that do not use the object.
 */

/*
 * CEcoManager.cpp - the static members of CEcoManager (CEcoManager.hpp) and their thiscall hook thunks. Slots 71 and 72
 * (0x4FAE00, 0x4FAE20) forward to 0x4B9610 and 0x4B9660 and stay original.
 */
#include "s4.h"
#include "game/ecosector/CEcoManager.hpp"

using game::ecosector::CEcoManager;

namespace {

/* the global pointer to an object whose dword at +0x20 slot 73 returns */
const uint32_t kGlobalObjectPointer = 0x00A32A04;
/* the word table of slot 74 (stride 4) and the byte table of slot 75 (stride 4, the second byte at +1) */
const uint32_t kWordTable = 0x0066E5C0;
const uint32_t kByteTable = 0x0066E6EC;

}

/* 0x4FAE40 (slot 73): mov eax, [0xA32A04]; mov eax, [eax + 0x20]; ret 4 */
int32_t CEcoManager::Field20OfGlobalObject()
{
    const uint8_t *object = *reinterpret_cast<const uint8_t *const *>(kGlobalObjectPointer);
    return *reinterpret_cast<const int32_t *>(object + 0x20);
}

/* 0x4FAE50 (slot 74): the word at 0x66E5C0 + index * 4 (zero extended), minus one (dec eax); ret 4 */
int32_t CEcoManager::WordTableMinusOne(uint32_t index)
{
    const uint16_t word = *reinterpret_cast<const uint16_t *>(kWordTable + index * 4);
    return static_cast<int32_t>(word) - 1;
}

/* 0x4FAE70 (slot 75): two signed bytes of the table at 0x66E6EC + index * 4, stored as dwords; ret 0xC */
void CEcoManager::ByteTablePair(uint32_t index, int32_t *first, int32_t *second)
{
    const int8_t *entry = reinterpret_cast<const int8_t *>(kByteTable + index * 4);
    *first = static_cast<int32_t>(entry[0]);
    *second = static_cast<int32_t>(entry[1]);
}

/* the thiscall thunks of the three slots; the object is not used */
int32_t CC_THISCALL S4R_CEcoManager_Slot73(CEcoManager *, uint32_t)
{
    return CEcoManager::Field20OfGlobalObject();
}

int32_t CC_THISCALL S4R_CEcoManager_Slot74(CEcoManager *, uint32_t index)
{
    return CEcoManager::WordTableMinusOne(index);
}

void CC_THISCALL S4R_CEcoManager_Slot75(CEcoManager *, uint32_t index, int32_t *first, int32_t *second)
{
    CEcoManager::ByteTablePair(index, first, second);
}
