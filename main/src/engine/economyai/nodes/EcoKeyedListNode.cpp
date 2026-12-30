/*
 * EcoKeyedListNode.cpp - see EcoKeyedListNode.hpp. The exception frames of the original are not reproduced.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"

namespace engine::economyai {

/* 0x19802560 */
EcoKeyedListNode::EcoKeyedListNode(int32_t storedValue, const EcoKeyNode *keySource)
{
    void *keyBlock = operator new(sizeof(EcoKeyNode));
    keyNode = keyBlock != nullptr ? ::new (keyBlock) EcoKeyNode(keySource) : nullptr;
    this->storedValue = storedValue;
    void *listBlock = operator new(sizeof(EcoNodeList));
    list = listBlock != nullptr ? ::new (listBlock) EcoNodeList() : nullptr;
}

/* 0x198024F0 */
EcoKeyedListNode::~EcoKeyedListNode()
{
    if (list != nullptr) {
        list->Clear();
        operator delete(list);
    }
    delete keyNode;
}

/* 0x19802680 */
int32_t EcoKeyedListNode::AppendNode(EcoListNode *node)
{
    return list->Append(node);
}

} /* namespace engine::economyai */
