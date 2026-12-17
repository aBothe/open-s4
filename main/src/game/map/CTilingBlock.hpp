/* game/map/CTilingBlock.hpp - the 16 x 16 tile block object at 0x8348C0 (a plain global, no vtable). Its caller is the
   block loop that RebuildSectors runs (0x52033E). Layout: words[0] and words[1] hold the two arguments of Build, words[2]
   counts the tiles that took the owner-flag branch, words[3] counts the tiles set to -1, words[4] and words[5] are zero,
   and words[6 + 16 * row + column] holds one cell word per tile of the block. */
#ifndef S4R_GAME_MAP_CTILINGBLOCK_HPP
#define S4R_GAME_MAP_CTILINGBLOCK_HPP

#include "msvc6.h"

namespace game::map {

class CTilingBlock {
public:
    /* the block object at 0x8348C0 */
    static CTilingBlock *Instance() { return reinterpret_cast<CTilingBlock *>(0x008348C0u); }

    /* 0x51F850 (thiscall, two stack arguments, ret 8): fills the 16 x 16 cell words of the block at tile
       (a0 + column, a1 + row). Each tile takes its owner nibble, its kind from table 0x681CF8 and the two flag bits
       from the argument pair. */
    void Build(int32_t a0, int32_t a1);

    /* 0x51F980 (thiscall, two stack arguments, ret 8): the same block with a different rule. A tile whose flag byte is
       set gets -1. Otherwise a tile gets -1 when a neighbour offset from the table at 0x83DAE0 (after a -1 tile) or
       from the index table at 0x5F91A0 (after a stored tile) is flagged; the rest store the argument flags. */
    void BuildFlagged(int32_t a0, int32_t a1);

    uint32_t words[262];
};

static_assert(sizeof(CTilingBlock) == 262 * 4, "CTilingBlock is 6 header words and 256 cell words");

} // namespace game::map

void CC_THISCALL S4R_CTilingBlock_Build(game::map::CTilingBlock *self, int32_t a0, int32_t a1);
void CC_THISCALL S4R_CTilingBlock_BuildFlagged(game::map::CTilingBlock *self, int32_t a0, int32_t a1);

#endif
