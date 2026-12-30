/*
 * EcoPartHolderNode.cpp - see EcoPartHolderNode.hpp. The original exception frames are not reproduced: they only free blocks
 * on an exception, and nothing here throws.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoPartHolderNode.hpp"

namespace engine {
namespace economyai {

/* 0x19802140 */
EcoPartHolderNode::EcoPartHolderNode(int32_t value, const int32_t *partWords) : value0C(value)
{
    void *block = operator new(sizeof(EcoKeyNode));
    part = block != nullptr ? ::new (block) EcoKeyNode(partWords[3], partWords[4], partWords[5], partWords[6]) : nullptr;
}

/* 0x198021F0 */
EcoPartHolderNode::~EcoPartHolderNode()
{
    delete part;
}

} /* namespace economyai */
} /* namespace engine */
