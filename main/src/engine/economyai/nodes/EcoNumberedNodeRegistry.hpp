/*
 * EcoNumberedNodeRegistry.hpp - the 0x1C-byte object of EconomyAI.dll that the sector AI object holds at +0x0C (the planner
 * gets it as valueTwo): three node lists and a counter that numbers the added nodes. Its registry list and the searches
 * over it are the base EcoNodeRegistry. No RTTI: the class and member names are guesses.
 * Members by file: EcoNumberedNodeRegistry.cpp (0x19809D10, 0x19809DE0, 0x19809F20), EcoNumberedNodeRegistry_Index.cpp
 * (0x1980A3A0..0x1980A4A0, 0x1980A560).
 */
#ifndef S4R_ECONOMYAI_ECONUMBEREDNODEREGISTRY_HPP
#define S4R_ECONOMYAI_ECONUMBEREDNODEREGISTRY_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"

namespace engine::economyai {

class EcoNumberedNodeRegistry : public EcoNodeRegistry {
public:
    /* 0x19809D10 (thiscall, no arguments; ret 0; returns this): the three lists (null when an allocation fails), lastNumber
     * 0, firstNumber 1, unknown14 and unknown18 0 */
    EcoNumberedNodeRegistry();
    /* 0x19809F20 (thiscall, no arguments; ret 0): clears and frees the three lists; the pointers are not reset */
    ~EcoNumberedNodeRegistry();

    /* 0x19809DE0 (thiscall, seven arguments; ret 0x1C; returns the node's number): numbers a new node. With parentId 0 it is an
     * EcoValueListNode (0x2C bytes) in valueNodes; otherwise an EcoNodeHoldingList (0x34 bytes) placed under the node that
     * matches parentId (or in the registry list), and an EcoKindNode (number, node) in numberNodes. */
    int32_t AddNumberedNode(int32_t id, int32_t kind, int32_t stateFlag, int32_t linkedId, uint8_t flag28, int32_t value1C,
                            int32_t parentId);

    /* 0x1980A560 (thiscall, one argument: id; ret 4; returns eax). Searches numberNodes from the position id - firstNumber
     * (clamped to the last position when it is past the end; kept as the original clamps it) backwards to position 0, and
     * returns the node of the first (number, node) element whose number is the argument. Null when no element matches. */
    EcoNode *LinkedNodeOfId(int32_t id) const;
    /* 0x1980A3A0 (thiscall, three arguments: id, firstOut, secondOut; ret 0xC; returns al). When a node is found, stores its
     * kind (+0x10) and stateFlag (+0x14) through the out pointers and returns true; else stores 0 in both and returns false. */
    bool FindNodeWords(int32_t id, int32_t *firstOut, int32_t *secondOut) const;
    /* 0x1980A440 (thiscall, one argument: id; ret 4; returns eax): linkedId (+0x20) of the found node, else 0. */
    int32_t LinkedIdOfNode(int32_t id) const;
    /* 0x1980A480 (thiscall, one argument: id; ret 4; returns eax): +0x2C of the found node, else 0. */
    int32_t Field2COfNode(int32_t id) const;
    /* 0x1980A4A0 (thiscall, one argument: id; ret 4; returns eax): the id (+0x0C) of the found node, else 0. */
    int32_t IdOfLinkedNode(int32_t id) const;

    EcoNodeList *numberNodes;   /* +0x08: EcoKindNode elements (number, node) */
    int32_t lastNumber;         /* +0x0C */
    int32_t firstNumber;        /* +0x10: subtracted from a number to get its position in numberNodes */
    int32_t unknown14;          /* +0x14 */
    int32_t unknown18;          /* +0x18 */
};

static_assert(offsetof(EcoNumberedNodeRegistry, numberNodes) == 0x08, "EcoNumberedNodeRegistry::numberNodes");
static_assert(offsetof(EcoNumberedNodeRegistry, firstNumber) == 0x10, "EcoNumberedNodeRegistry::firstNumber");
static_assert(offsetof(EcoNumberedNodeRegistry, lastNumber) == 0x0C, "EcoNumberedNodeRegistry::lastNumber");
static_assert(sizeof(EcoNumberedNodeRegistry) == 0x1C, "EcoNumberedNodeRegistry size");

EcoNumberedNodeRegistry *CC_THISCALL S4R_EcoNumberedNodeRegistry_Construct(EcoNumberedNodeRegistry *self);
int32_t CC_THISCALL S4R_EcoNumberedNodeRegistry_AddNumberedNode(EcoNumberedNodeRegistry *self, int32_t id, int32_t kind,
                                                                int32_t stateFlag, int32_t linkedId, int32_t flag28,
                                                                int32_t value1C, int32_t parentId);
void CC_THISCALL S4R_EcoNumberedNodeRegistry_DestructBody(EcoNumberedNodeRegistry *self);
EcoNode *CC_THISCALL S4R_EcoNumberedNodeRegistry_LinkedNodeOfId(EcoNumberedNodeRegistry *self, int32_t id);
bool CC_THISCALL S4R_EcoNumberedNodeRegistry_FindNodeWords(EcoNumberedNodeRegistry *self, int32_t id, int32_t *firstOut,
                                                           int32_t *secondOut);
int32_t CC_THISCALL S4R_EcoNumberedNodeRegistry_LinkedIdOfNode(EcoNumberedNodeRegistry *self, int32_t id);
int32_t CC_THISCALL S4R_EcoNumberedNodeRegistry_Field2COfNode(EcoNumberedNodeRegistry *self, int32_t id);
int32_t CC_THISCALL S4R_EcoNumberedNodeRegistry_IdOfLinkedNode(EcoNumberedNodeRegistry *self, int32_t id);

} /* namespace engine::economyai */

#endif
