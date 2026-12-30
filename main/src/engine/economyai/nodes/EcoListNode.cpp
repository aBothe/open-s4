/*
 * EcoListNode.cpp - the node base of the EconomyAI.dll list (see EcoListNode.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine {
namespace economyai {

EcoListNode::~EcoListNode()
{
}

/* 0x19802CB0 (thiscall, ret 4): fild dword ptr [ecx+8]; ret 4. The value is the index converted to a float (st0). */
float EcoListNode::IndexAsFloat(int32_t ignoredArgument) const
{
    (void)ignoredArgument;
    return static_cast<float>(index);
}

} /* namespace economyai */
} /* namespace engine */
