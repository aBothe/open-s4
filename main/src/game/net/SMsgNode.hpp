/* game/net/SMsgNode.hpp - SMsgNode */
#ifndef S4R_GAME_NET_SMSGNODE_HPP
#define S4R_GAME_NET_SMSGNODE_HPP

#include "engine/CEvn_Logic.hpp"

namespace game::net {

/* an element of the list of a message stack (0x28 bytes): next, prev and a copy of a whole CEvn_Logic */
struct SMsgNode {
    SMsgNode *next, *prev;
    unsigned char payload[sizeof(engine::CEvn_Logic)];

    engine::CEvn_Logic &Event() { return *reinterpret_cast<engine::CEvn_Logic *>(payload); }
};
static_assert(sizeof(SMsgNode) == 0x28, "SMsgNode size");

} /* namespace game::net */

#endif
