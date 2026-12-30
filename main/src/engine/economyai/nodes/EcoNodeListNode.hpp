/*
 * EcoNodeListNode.hpp - the list node that EcoActionQueue::InsertIntoList builds its alternatives in (DLL table 0x198160F0;
 * 0x19802340, 0x198023B0, 0x198023D0). Its constructor and destructor do what EcoOwningListNode's do, only the table is
 * another one, and the original calls EcoOwningListNode's members on it; it is therefore derived from that class. The class
 * name is a guess.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECONODELISTNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECONODELISTNODE_HPP

#include "engine/economyai/nodes/EcoOwningListNode.hpp"

namespace engine {
namespace economyai {

class EcoNodeListNode final : public EcoOwningListNode {
};

static_assert(sizeof(EcoNodeListNode) == 0x10, "EcoNodeListNode size");

} /* namespace economyai */
} /* namespace engine */

#endif
