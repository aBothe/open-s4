/* game/map/TileRecord.cpp - see TileRecord.hpp */
#include "s4.h"
#include "game/map/TileRecord.hpp"
#include "game/map/TileLinks.hpp"

namespace game::map {

namespace {

/* 0x51E920 (cdecl, one stack argument: the record index; frees the record). Still original. */
void FreeRecord(uint32_t index)
{
    reinterpret_cast<void(CC_CDECL *)(uint32_t)>(0x0051E920u)(index);
}

} // namespace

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
    FreeRecord(index);
}

} // namespace game::map

CC_CDECL void S4R_TileRecord_Release(uint32_t index)
{
    game::map::TileRecord::Release(index);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
