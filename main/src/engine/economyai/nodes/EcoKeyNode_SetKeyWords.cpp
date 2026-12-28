/*
 * EcoKeyNode_SetKeyWords.cpp - the two key word setters of EcoKeyNode (EconomyAI.dll, see EcoKeyNode.hpp): 0x198029A0 stores
 * four words, 0x198029C0 stores one word by its number through a jump table. The thunks at the bottom keep the calling
 * convention and ret N of each original entry; both return the eax the original leaves behind.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoKeyNode.hpp"

namespace engine::economyai {

/* 0x198029A0 (thiscall, four arguments; ret 0x10; eax = the third argument on return):
 *   mov eax,[esp+4]; mov edx,[esp+8]; [ecx+0x0C] = eax; eax = [esp+0xC]; [ecx+0x10] = edx; edx = [esp+0x10];
 *   [ecx+0x14] = eax; [ecx+0x18] = edx; ret 0x10 */
uint32_t EcoKeyNode::SetKeyWords(uint32_t keyWordAValue, uint32_t keyWordBValue, uint32_t keyWordCValue, uint32_t keyWordDValue)
{
    keyWordA = keyWordAValue;
    keyWordB = keyWordBValue;
    keyWordC = keyWordCValue;
    keyWordD = keyWordDValue;
    return keyWordCValue;
}

/* 0x198029C0 (thiscall, two arguments; ret 8). eax = wordNumber - 1 before the jump table; the table entries 1 and 3 keep
 * that value, entries 2 and 4 load the value into eax, and the out-of-range exit (ja) keeps wordNumber - 1. */
uint32_t EcoKeyNode::SetKeyWord(int32_t wordNumber, uint32_t value)
{
    const uint32_t wordIndex = static_cast<uint32_t>(wordNumber) - 1u;
    switch (wordIndex) {
    case 0:
        keyWordA = value;
        return wordIndex;
    case 1:
        keyWordB = value;
        return value;
    case 2:
        keyWordC = value;
        return wordIndex;
    case 3:
        keyWordD = value;
        return value;
    default:
        return wordIndex;
    }
}

/* ---- thunks: original calling convention and ret N ---- */

/* 0x198029A0 thunk: SetKeyWords (thiscall, four stack arguments; ret 0x10; eax = third argument) */
uint32_t CC_THISCALL S4R_EcoKeyNode_SetKeyWords(EcoKeyNode *self, uint32_t keyWordAValue, uint32_t keyWordBValue,
                                                uint32_t keyWordCValue, uint32_t keyWordDValue)
{
    uint32_t result = self->SetKeyWords(keyWordAValue, keyWordBValue, keyWordCValue, keyWordDValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x198029C0 thunk: SetKeyWord (thiscall, two stack arguments; ret 8; eax as the original leaves it) */
uint32_t CC_THISCALL S4R_EcoKeyNode_SetKeyWord(EcoKeyNode *self, int32_t wordNumber, uint32_t value)
{
    uint32_t result = self->SetKeyWord(wordNumber, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
