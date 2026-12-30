/*
 * EcoOwnerNode.cpp - see EcoOwnerNode.hpp. The exception frame of the original destructor body is not reproduced: it only
 * guards the two deletions, which do not throw.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoOwnerNode.hpp"

namespace engine {
namespace economyai {

/* 0x19802060 */
EcoOwnerNode::~EcoOwnerNode()
{
    delete ownedNode;
    delete entry;
}

} /* namespace economyai */
} /* namespace engine */
