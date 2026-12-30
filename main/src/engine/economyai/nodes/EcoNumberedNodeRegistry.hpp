/*
 * EcoNumberedNodeRegistry.hpp - the 0x1C-byte object of EconomyAI.dll that the sector AI object holds at +0x0C: three node
 * lists and a counter that numbers the added nodes. EcoNodeRegistry is a view of the same object (its "nodes" list is
 * registryNodes here). No RTTI: the class and member names are guesses.
 */
#ifndef S4R_ECONOMYAI_ECONUMBEREDNODEREGISTRY_HPP
#define S4R_ECONOMYAI_ECONUMBEREDNODEREGISTRY_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine::economyai {

class EcoNumberedNodeRegistry {
public:
    /* 0x19809D10 (thiscall, no arguments; ret 0; returns this): the three lists (null when an allocation fails), lastNumber
     * 0, unknown10 1, unknown14 and unknown18 0 */
    EcoNumberedNodeRegistry *Construct();

    /* 0x19809DE0 (thiscall, seven arguments; ret 0x1C; returns the node's number): numbers a new node. With parentId 0 it is an
     * EcoValueListNode (0x2C bytes) in valueNodes; otherwise an EcoNodeHoldingList (0x34 bytes) placed under the node that
     * matches parentId (or in registryNodes), and an EcoKindNode (number, node) in numberNodes. */
    int32_t AddNumberedNode(int32_t id, int32_t kind, int32_t stateFlag, int32_t linkedId, uint8_t flag28, int32_t value1C,
                            int32_t parentId);

    /* 0x19809F20 (thiscall, no arguments; ret 0): clears and frees the three lists; the pointers are not reset */
    void DestructBody();

    EcoNodeList *valueNodes;    /* +0x00 */
    EcoNodeList *registryNodes; /* +0x04 */
    EcoNodeList *numberNodes;   /* +0x08 */
    int32_t lastNumber;         /* +0x0C */
    int32_t unknown10;          /* +0x10 */
    int32_t unknown14;          /* +0x14 */
    int32_t unknown18;          /* +0x18 */
};

static_assert(offsetof(EcoNumberedNodeRegistry, registryNodes) == 0x04, "EcoNumberedNodeRegistry::registryNodes");
static_assert(offsetof(EcoNumberedNodeRegistry, lastNumber) == 0x0C, "EcoNumberedNodeRegistry::lastNumber");
static_assert(sizeof(EcoNumberedNodeRegistry) == 0x1C, "EcoNumberedNodeRegistry size");

EcoNumberedNodeRegistry *CC_THISCALL S4R_EcoNumberedNodeRegistry_Construct(EcoNumberedNodeRegistry *self);
int32_t CC_THISCALL S4R_EcoNumberedNodeRegistry_AddNumberedNode(EcoNumberedNodeRegistry *self, int32_t id, int32_t kind,
                                                                int32_t stateFlag, int32_t linkedId, int32_t flag28,
                                                                int32_t value1C, int32_t parentId);
void CC_THISCALL S4R_EcoNumberedNodeRegistry_DestructBody(EcoNumberedNodeRegistry *self);

} /* namespace engine::economyai */

#endif
