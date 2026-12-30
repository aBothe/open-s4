/*
 * EcoKeyNode.hpp - an EcoListNode of EconomyAI.dll (DLL table 0x19816100) that carries four more dwords after the list links,
 * used as a key (the copy of 0x19802920 treats them as one key). The class name and the key word names are guesses from that
 * use; the meaning of each word is not known. It is also the "part" that EcoPartHolderNode owns.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKEYNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKEYNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

class EcoKeyNode final : public EcoListNode {
public:
    /* 0x19802A10 (thiscall, ret 0): all four key words zero */
    EcoKeyNode() : keyWordA(0), keyWordB(0), keyWordC(0), keyWordD(0) {}

    /* 0x19802970 (thiscall, four arguments; ret 0x10) */
    EcoKeyNode(uint32_t keyWordA, uint32_t keyWordB, uint32_t keyWordC, uint32_t keyWordD)
        : keyWordA(keyWordA), keyWordB(keyWordB), keyWordC(keyWordC), keyWordD(keyWordD)
    {
    }

    /* 0x19802920 (thiscall, one argument: source, read at +0x0C..+0x18 only; ret 4) */
    explicit EcoKeyNode(const EcoKeyNode *source)
        : keyWordA(source->keyWordA), keyWordB(source->keyWordB), keyWordC(source->keyWordC), keyWordD(source->keyWordD)
    {
    }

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

} /* namespace engine::economyai */

#endif
