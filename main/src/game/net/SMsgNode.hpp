/* game/net/SMsgNode.hpp - SMsgNode */
#ifndef S4R_GAME_NET_SMSGNODE_HPP
#define S4R_GAME_NET_SMSGNODE_HPP

#include "msvc6.h"

namespace game::net {

/* an element of the list of a message stack: next, prev and an object with a virtual destructor-like
   function (slot 2) */
struct SMsgNode {
    SMsgNode *next, *prev;
    void    **object;
};

} /* namespace game::net */

#endif
