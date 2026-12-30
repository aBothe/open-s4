/*
 * EcoNumberedNodeRegistry.cpp - 0x19809D10, 0x19809DE0 and 0x19809F20 of EconomyAI.dll (see EcoNumberedNodeRegistry.hpp). The
 * exception frames are not reproduced. As in the original, a failed node allocation is not checked before the node is written.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"
#include "engine/economyai/nodes/EcoKindNode.hpp"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeHoldingList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/nodes/EcoValueListNode.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

EcoNodeList *NewNodeList()
{
    void *block = EconomyNew(0x0Cu);
    if (block == nullptr)
        return nullptr;
    static_cast<EcoNodeList *>(block)->Construct();
    return static_cast<EcoNodeList *>(block);
}

void FreeNodeList(EcoNodeList *list)
{
    if (list != nullptr) {
        list->Destruct();
        EconomyDelete(list);
    }
}

/* the bytes of EcoNode that it does not name */
void StoreValue1C(EcoNode *node, int32_t value)
{
    *reinterpret_cast<int32_t *>(node->unknown1C) = value;
}

void StoreFlag28(EcoNode *node, uint8_t value)
{
    node->unknown24[0x28 - 0x24] = value;
}

} /* namespace */

/* 0x19809D10 (thiscall, ret 0; eax = this) */
EcoNumberedNodeRegistry *EcoNumberedNodeRegistry::Construct()
{
    lastNumber = 0;
    valueNodes = NewNodeList();
    registryNodes = NewNodeList();
    numberNodes = NewNodeList();
    unknown14 = 0;
    unknown18 = 0;
    unknown10 = 1;
    return this;
}

/* 0x19809DE0 (thiscall, ret 0x1C; eax = [node+0x18]) */
int32_t EcoNumberedNodeRegistry::AddNumberedNode(int32_t id, int32_t kind, int32_t stateFlag, int32_t linkedId, uint8_t flag28,
                                                 int32_t value1C, int32_t parentId)
{
    EcoNode *node = nullptr;
    if (parentId == 0) {
        void *block = EconomyNew(0x2Cu);
        if (block != nullptr) {
            node = reinterpret_cast<EcoNode *>(static_cast<EcoValueListNode *>(block)->InitializeWithValues(id, kind, stateFlag));
        }
        lastNumber = static_cast<int32_t>(static_cast<uint32_t>(lastNumber) + 1u);
        node->field18 = lastNumber;
        valueNodes->Append(reinterpret_cast<EcoListNode *>(node));
        node->linkedId = linkedId;
        StoreFlag28(node, flag28);
        StoreValue1C(node, value1C);
    } else {
        void *block = EconomyNew(0x34u);
        if (block != nullptr) {
            node = reinterpret_cast<EcoNode *>(static_cast<EcoNodeHoldingList *>(block)->Construct(id, kind, stateFlag, parentId));
        }
        lastNumber = static_cast<int32_t>(static_cast<uint32_t>(lastNumber) + 1u);
        node->field18 = lastNumber;
        StoreFlag28(node, flag28);
        node->linkedId = linkedId;
        StoreValue1C(node, value1C);
        reinterpret_cast<EcoNodeRegistry *>(this)->AppendNodeUnlessKeyFound(reinterpret_cast<EcoListNode *>(node), parentId);

        EcoKindNode *numberNode = nullptr;
        void *numberBlock = EconomyNew(0x14u);
        if (numberBlock != nullptr) {
            numberNode = static_cast<EcoKindNode *>(numberBlock)
                             ->Construct(node->field18, static_cast<int32_t>(reinterpret_cast<uintptr_t>(node)));
        }
        numberNodes->Append(reinterpret_cast<EcoListNode *>(numberNode));
    }
    return node->field18;
}

/* 0x19809F20 (thiscall, ret 0) */
void EcoNumberedNodeRegistry::DestructBody()
{
    FreeNodeList(valueNodes);
    FreeNodeList(registryNodes);
    FreeNodeList(numberNodes);
}

EcoNumberedNodeRegistry *CC_THISCALL S4R_EcoNumberedNodeRegistry_Construct(EcoNumberedNodeRegistry *self)
{
    EcoNumberedNodeRegistry *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNumberedNodeRegistry_AddNumberedNode(EcoNumberedNodeRegistry *self, int32_t id, int32_t kind,
                                                                int32_t stateFlag, int32_t linkedId, int32_t flag28,
                                                                int32_t value1C, int32_t parentId)
{
    const int32_t result = self->AddNumberedNode(id, kind, stateFlag, linkedId, static_cast<uint8_t>(flag28), value1C, parentId);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoNumberedNodeRegistry_DestructBody(EcoNumberedNodeRegistry *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
