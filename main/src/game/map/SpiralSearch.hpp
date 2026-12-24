/* game/map/SpiralSearch.hpp - SpiralSearch: the search context of the original's spiral search over the cells around a point
   (Init 0x46A8C0, Step 0x51E280). The name is a guess from the algorithm; the original has no class name for it. Namespace game::map.
   The step table at 0x66E6EC has 4 bytes per step: the signed dx and dy, then two bytes this search does not read. The word
   table at 0x66E5BE holds the last step of each kind (4 bytes apart; kind 6 is SearchCount at 0x66E5D6). The cell test
   (0x51E360, SpiralSearch::CellObjectId, which calls 0x402D70) is rebuilt here.
   Layout: 0x20 bytes, the fields below. */
#ifndef S4R_SPIRALSEARCH_HPP
#define S4R_SPIRALSEARCH_HPP

#include "msvc6.h"

namespace game::simulation {
class ObjectBase;
}

namespace game::map {

class SpiralSearch {
public:
    /* 0x46A8C0 (thiscall, three stack arguments x, y, kind; ret 0xC): sets index to 0, x, y, and count to the word of
       the table 0x66E5BE at kind. The mask and the limit are not set here (the caller fills them, as the original does). */
    void Init(int32_t startX, int32_t startY, uint32_t kind);

    /* 0x51E280 (thiscall, one stack argument: the out pointer of the found object; ret 4). Steps the spiral until a cell
       holds an object of the kind bit (class nibble bit in limit) and of the player bit in mask, and stores that object
       in *found. The result is the original's eax: al is 1 on success and 0 when the steps run past count. foundX and foundY hold the cell of the last occupied cell
       tested (the original stores them before the object checks). The upper bits are what the original
       leaves there: the object's address on success; count (stopped at the top) or the map size (stopped while off the map). */
    uint32_t Step(game::simulation::ObjectBase **found);

    /* 0x51E360 (cdecl, one stack argument: the cell index; plain ret; static): the word of the table at 0x681E08 (a pointer
       to words, one per cell) is the object id of the cell; when it is not 0, the id when the object is a settler
       (CObjectList::KindOneIdOrZero, 0x402D70), else 0. */
    static uint32_t CellObjectId(int32_t cell);

    int32_t index;   /* +0x00: the next step (the original's [ebx]) */
    int32_t x;       /* +0x04: the start cell */
    int32_t y;       /* +0x08 */
    int32_t count;   /* +0x0C: the last step (word from the table 0x66E5BE) */
    int32_t foundX;  /* +0x10: out */
    int32_t foundY;  /* +0x14: out */
    uint32_t mask;   /* +0x18: the player bits (for the owner: the dword of 0x807724 at the owner); bit (player - 1) */
    uint32_t limit;  /* +0x1C: the bits of the object's class nibble that are accepted (0xFC from the caller: meaning not known) */
};

static_assert(sizeof(SpiralSearch) == 0x20, "SpiralSearch");
static_assert(offsetof(SpiralSearch, index) == 0x00, "index");
static_assert(offsetof(SpiralSearch, x) == 0x04, "x");
static_assert(offsetof(SpiralSearch, y) == 0x08, "y");
static_assert(offsetof(SpiralSearch, count) == 0x0C, "count");
static_assert(offsetof(SpiralSearch, foundX) == 0x10, "foundX");
static_assert(offsetof(SpiralSearch, foundY) == 0x14, "foundY");
static_assert(offsetof(SpiralSearch, mask) == 0x18, "mask");
static_assert(offsetof(SpiralSearch, limit) == 0x1C, "limit");

} /* namespace game::map */

/* hook entry points */
game::map::SpiralSearch *CC_THISCALL S4R_SpiralSearch_Construct(game::map::SpiralSearch *self, int32_t x, int32_t y,
                                                              uint32_t kind); /* 0x46A8C0, ret 0xC; returns self (eax) */
uint32_t CC_THISCALL S4R_SpiralSearch_Step(game::map::SpiralSearch *self, game::simulation::ObjectBase **found); /* 0x51E280, ret 4 */
uint32_t CC_CDECL S4R_SpiralSearch_CellObjectId(int32_t cell); /* 0x51E360 (cdecl, one stack argument; plain ret) */

#endif
