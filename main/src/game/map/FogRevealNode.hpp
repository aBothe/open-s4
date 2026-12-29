/* game/FogRevealNode.hpp - FogRevealNode */
#ifndef S4R_GAME_FOGREVEALNODE_HPP
#define S4R_GAME_FOGREVEALNODE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::map {

/* One record of CFogging::revealList (24 bytes, the game's heap). The payload is what the append at 0x51b6c0 stores
   and the save writes: three dwords and a byte. The three dwords are the first three arguments of the append: the cell
   x and y of the reveal (SightRing takes them), and the game tick until which the reveal lasts (PriestSpellCast). */
struct FogRevealNode {
    FogRevealNode *next;      /* +0x00 */
    FogRevealNode *prev;      /* +0x04 */
    uint32_t       x;         /* +0x08 */
    uint32_t       y;         /* +0x0C */
    uint32_t       untilTick; /* +0x10 */
    uint8_t        level;     /* +0x14 */
};
static_assert(offsetof(FogRevealNode, x) == 0x08, "FogRevealNode::x");
static_assert(offsetof(FogRevealNode, level) == 0x14, "FogRevealNode::level");

} /* namespace game::map */

#endif
