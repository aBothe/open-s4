/* game/FogRevealNode.hpp - FogRevealNode */
#ifndef S4R_GAME_FOGREVEALNODE_HPP
#define S4R_GAME_FOGREVEALNODE_HPP

#include "msvc6.h"

namespace game::map {

/* One record of CFogging::revealList (24 bytes, the game's heap). The payload is what the append at 0x51b6c0 stores
   and the save writes: three dwords and a byte. The three dwords are the first three arguments of the append. */
struct FogRevealNode {
    FogRevealNode *next;     /* +0x00 */
    FogRevealNode *prev;     /* +0x04 */
    uint32_t       value1;   /* +0x08 */
    uint32_t       value2;   /* +0x0C */
    uint32_t       value3;   /* +0x10 */
    uint8_t        level;    /* +0x14 */
};
static_assert(offsetof(FogRevealNode, value1) == 0x08, "FogRevealNode::value1");
static_assert(offsetof(FogRevealNode, level) == 0x14, "FogRevealNode::level");

} /* namespace game::map */

#endif
