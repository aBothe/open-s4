/* game/map/TileRecord.cpp - game::map::TileRecord::Release (0x51F270, cdecl, one argument; the name is a guess): for an index of 10 to 0x7FFE
   whose record is in use (flags below 0xFFFFFFFD), it releases the record's link list (TileLinks::ReleaseEntries) and frees it with
   FreeRecord (0x51E920, the original's free; rebuilt as CTiling::FreeRecord). Checked: checkrets 0 mismatches; random map hits 38 (53 in a
   later run). */
#include "s4.h"
#include "game/map/TileRecord.hpp"
#include "game/map/TileLinks.hpp"
#include "game/map/CTiling.hpp"

namespace game::map {

/* 0x51F270 (cdecl, one stack argument; plain ret) */
void TileRecord::Release(uint32_t index)
{
    /* unsigned range check: index - 10 must be at most 0x7FF4, so 10 to 0x7FFE pass */
    if (index - 10u > 0x7FF4u) {
        return;
    }
    TileRecord &record = At(index);
    /* a free record has all flags set (the unsigned compare with 0xFFFFFFFD) */
    if (record.flags_ >= 0xFFFFFFFDu) {
        return;
    }
    /* words_ is typed as words in TileRecord.hpp; the link list it points to starts with a byte count, so it is read as bytes */
    TileLinks::ReleaseEntries(reinterpret_cast<uint8_t *>(record.words_));
    CTiling::FreeRecord(index);
}

/* 0x522F50 (stdcall, four stack arguments; ret 0x10; see the header) */
bool TileRecord::FindLinkedMatch(int32_t x, int32_t y, uint32_t a, uint32_t b)
{
    const uint32_t cell = (static_cast<uint32_t>(y) << 6) + static_cast<uint32_t>(x);
    uint32_t id = *reinterpret_cast<const uint16_t *>(0x0083DC2Cu + 4u * cell);
    while (id != 0) {
        const TileRecord &tile = At(id);
        if (tile.flags_ & 0x10000000u) {
            const uint8_t *list = reinterpret_cast<const uint8_t *>(tile.words_);
            const uint32_t count = list[0];
            for (uint32_t i = 0; i < count; ++i) {
                const uint32_t linked = *reinterpret_cast<const uint16_t *>(list + 4 + 2 * i);
                const TileRecord &other = At(linked);
                if (!(other.flags_ & 0x10000000u)) {
                    continue;
                }
                const uint32_t raw = *reinterpret_cast<const uint32_t *>(&other.pos_);
                const bool fieldA = ((raw >> 4) & 0xFFFu) == a;
                const bool fieldB = static_cast<uint32_t>(static_cast<int32_t>(raw) >> 20) == b;
                if (fieldA && fieldB) {
                    return true;
                }
            }
        }
        id = tile.nextId_;
    }
    return false;
}

} // namespace game::map

CC_CDECL void S4R_TileRecord_Release(uint32_t index)
{
    game::map::TileRecord::Release(index);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

CC_STDCALL bool S4R_TileRecord_FindLinkedMatch(int32_t x, int32_t y, uint32_t a, uint32_t b)
{
    const bool found = game::map::TileRecord::FindLinkedMatch(x, y, a, b);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return found;
}
