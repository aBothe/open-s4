/* game/map/BlockObjectCursor.hpp - the cursor over the objects of the 16 x 16 blocks around a position, with a team and a
   search-mask test per object (no RTTI; the name is a guess from the walk). Namespace game::map.

   Original: the constructor 0x51C550 (thiscall, five stack arguments: x, y, radius, playerMask, playerIndex; ret 0x14; returns
   this) and Next 0x51C5D0 (thiscall, no arguments; ret 0; returns al, bool). The constructor 0x51C730 (three arguments, no tables)
   is not rebuilt here.

   Layout (the offsets of the original):
     +0x00  BlockList (the blocks around the position; count at +0, entries from +8; Collect writes at most 25 of them, which
            ends before +0xE0, so the fields below do not overlap the entries in use)
     +0xE0  positionX_   the position's x (cells)
     +0xE4  positionY_   the position's y (cells)
     +0xE8  radius_      the largest hex distance of an object from the position
     +0xEC  playerMask_  the mask of the owners that are accepted (bit per owner id: (1 << owner))
     +0xF0  teamIndex_   the team of the player (CPlayerManager::Team), the row base of the block table at 0x820324
     +0xF4  kindMask_    the search mask of the player (AIMaskTables::SearchMasks); tested with the object's kind nibble
     +0xF8  blockCursor_ the next block of the list
     +0xFC  objectId_    the id of the object Next found (0 at the end)
     +0x100 object_      the object pointer Next found (null at the end)
   Object records (of the object table at 0x738A4C, one pointer per id): +0x14 owner in the low nibble, +0x18 the position
   (x low word, y high word), +0x1E the id of the next object of the block chain (a word), +0x20 the kind in the high nibble.
   The block table at 0x820324 has nine words per block: the word at 9 * block + team is subtracted from the one at 9 * block.
   The head id of a block's chain is the word at 0x9A4690 + 20 * block. */
#ifndef S4R_GAME_MAP_BLOCKOBJECTCURSOR_HPP
#define S4R_GAME_MAP_BLOCKOBJECTCURSOR_HPP

#include "msvc6.h"
#include "game/map/BlockList.hpp"

namespace game::map {

class BlockObjectCursor {
public:
    /* 0x51C550 (thiscall, five stack arguments; ret 0x14; returns this): collects the blocks around (x, y) with the radius,
       then stores the position, the radius, the owner mask and the team and search mask of the player index; the cursor is reset. */
    BlockObjectCursor *Initialise(int32_t x, int32_t y, int32_t radius, uint32_t playerMask, uint32_t playerIndex);

    /* 0x51C5D0 (thiscall, no arguments; ret 0; returns bool): moves to the next object that passes the owner, kind and distance
       tests, walking the chain of the current block and then the next block of the list. Found: objectId_ and object_ are set and
       true is returned; at the end both are zero and false is returned. */
    bool Next();

    /* the BlockList at +0 (see the layout above) */
    BlockList &Blocks() { return *reinterpret_cast<BlockList *>(this); }

    /* the object Next found (null at the end) */
    uint8_t *Object() const { return object_; }

private:
    [[maybe_unused]] uint8_t blockBytes_[0xE0];   /* +0x00: the BlockList, read through Blocks() */
    int32_t positionX_;          /* +0xE0 */
    int32_t positionY_;          /* +0xE4 */
    int32_t radius_;             /* +0xE8 */
    uint32_t playerMask_;        /* +0xEC */
    uint32_t teamIndex_;         /* +0xF0 */
    uint32_t kindMask_;          /* +0xF4 */
    uint32_t blockCursor_;       /* +0xF8 */
    uint32_t objectId_;          /* +0xFC */
    uint8_t *object_;            /* +0x100 */
};

/* the fields are private, so only the total size is asserted here; the field offsets are commented at their declarations */
static_assert(sizeof(BlockObjectCursor) == 0x104, "BlockObjectCursor must be 0x104 bytes: the fields run from +0x00 to +0x100");

} // namespace game::map

/* the hook entries (thiscall) */
game::map::BlockObjectCursor *CC_THISCALL S4R_BlockObjectCursor_Initialise(game::map::BlockObjectCursor *self, int32_t x, int32_t y,
                                                                           int32_t radius, uint32_t playerMask, uint32_t playerIndex); /* 0x51C550 (ret 0x14) */
bool CC_THISCALL S4R_BlockObjectCursor_Next(game::map::BlockObjectCursor *self); /* 0x51C5D0 (ret 0; bool) */

#endif
