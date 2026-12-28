/*
 * EcoKeyNode.hpp - an EcoListNode of EconomyAI.dll with the vtable 0x19816100 (base table 0x198160D0) that carries four more
 * dwords after the list links, used as a key (the copy and the compare of 0x19802920 and 0x19802A40 treat them as one
 * key). The class name and the key word names are guesses from that use; the meaning of each word is not known.
 * Size 0x1C. Its scalar deleting destructor is slot 0 of the table 0x19816100.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKEYNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKEYNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

class EcoKeyNode : public EcoListNode {
public:
    /* 0x19816100 is the vptr of this class; the table at that address has slot 0 (the deleting destructor 0x19802950). */
    static constexpr uintptr_t kKeyNodeVtableAddress = 0x19816100u;

    /* 0x19802970 (thiscall, four arguments: keyWordA, keyWordB, keyWordC, keyWordD in that order; ret 0x10; returns this):
     * base construction, then the vptr and the four key words. */
    EcoKeyNode *ConstructWithKey(uint32_t keyWordA, uint32_t keyWordB, uint32_t keyWordC, uint32_t keyWordD);

    /* 0x19802A10 (thiscall, no arguments; ret 0; returns this): base construction, the vptr, all four key words zero. */
    EcoKeyNode *ConstructZeroed();

    /* 0x19802920 (thiscall, one argument: source; ret 4; returns this): base construction, the vptr, and the four key words
     * copied from source (the source is read at +0x0C..+0x18 only). */
    EcoKeyNode *ConstructFrom(const EcoKeyNode *source);

    /* 0x19802950 (thiscall, one argument: flags; ret 4; returns this): ResetToBaseVtable(), then deletes this when bit 0 of
     * flags is set (the scalar deleting destructor shape). */
    EcoKeyNode *ScalarDeletingDestructor(uint8_t flags);

    /* 0x19802A30 (thiscall, no arguments; ret 0): sets the vptr back to the base table 0x198160D0. Nothing else. */
    void ResetToBaseVtable();

    /* 0x19802A40 (thiscall, one argument: other; ret 4; returns 1 when the four key words are equal, else 0). */
    uint32_t HasSameKey(const EcoKeyNode *other) const;

    /* 0x198029A0 (thiscall, four arguments; ret 0x10; returns the third argument, which the original leaves in eax):
     * stores the four key words in order; no base construction and no vptr store. */
    uint32_t SetKeyWords(uint32_t keyWordAValue, uint32_t keyWordBValue, uint32_t keyWordCValue, uint32_t keyWordDValue);

    /* 0x198029C0 (thiscall, two arguments: wordNumber 1..4, value; ret 8). Stores value in key word 1..4 (+0x0C, +0x10,
     * +0x14, +0x18); other numbers store nothing. Returns the eax of the original: wordNumber - 1 for words 1 and 3 and
     * for the out-of-range case, value for words 2 and 4 (the jump table code leaves them there). */
    uint32_t SetKeyWord(int32_t wordNumber, uint32_t value);

    /* key words: named after their order only (+0x0C..+0x18) */
    uint32_t keyWordA; /* +0x0C */
    uint32_t keyWordB; /* +0x10 */
    uint32_t keyWordC; /* +0x14 */
    uint32_t keyWordD; /* +0x18 */
};

static_assert(offsetof(EcoKeyNode, keyWordA) == 0x0C, "EcoKeyNode::keyWordA");
static_assert(offsetof(EcoKeyNode, keyWordB) == 0x10, "EcoKeyNode::keyWordB");
static_assert(offsetof(EcoKeyNode, keyWordC) == 0x14, "EcoKeyNode::keyWordC");
static_assert(offsetof(EcoKeyNode, keyWordD) == 0x18, "EcoKeyNode::keyWordD");
static_assert(sizeof(EcoKeyNode) == 0x1C, "EcoKeyNode size");

/* hook thunks of EcoKeyNode (the original calling conventions) */
EcoKeyNode *CC_THISCALL S4R_EcoKeyNode_ConstructWithKey(EcoKeyNode *self, uint32_t keyWordA, uint32_t keyWordB, uint32_t keyWordC, uint32_t keyWordD);
EcoKeyNode *CC_THISCALL S4R_EcoKeyNode_ConstructZeroed(EcoKeyNode *self);
EcoKeyNode *CC_THISCALL S4R_EcoKeyNode_ConstructFrom(EcoKeyNode *self, const EcoKeyNode *source);
EcoKeyNode *CC_THISCALL S4R_EcoKeyNode_ScalarDeletingDestructor(EcoKeyNode *self, uint8_t flags);
void CC_THISCALL S4R_EcoKeyNode_ResetToBaseVtable(EcoKeyNode *self);
uint32_t CC_THISCALL S4R_EcoKeyNode_HasSameKey(const EcoKeyNode *self, const EcoKeyNode *other);
uint32_t CC_THISCALL S4R_EcoKeyNode_SetKeyWords(EcoKeyNode *self, uint32_t keyWordAValue, uint32_t keyWordBValue,
                                                uint32_t keyWordCValue, uint32_t keyWordDValue);
uint32_t CC_THISCALL S4R_EcoKeyNode_SetKeyWord(EcoKeyNode *self, int32_t wordNumber, uint32_t value);

} /* namespace engine::economyai */

#endif
