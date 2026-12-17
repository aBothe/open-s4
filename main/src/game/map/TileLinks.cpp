/* game/map/TileLinks.cpp - see TileLinks.hpp */
#include "s4.h"
#include "game/map/TileLinks.hpp"

namespace game::map {

namespace {

/* 0x51F030 (cdecl, one stack argument: the entry count; returns the record in the word pool at 0x873E04). Still original. */
uint8_t *AllocateLinks(uint32_t count)
{
    return reinterpret_cast<uint8_t *(CC_CDECL *)(uint32_t)>(0x0051F030u)(count);
}

/* 0x51EDD0 (cdecl, no arguments, plain ret): does nothing in this build. Still original. */
void TouchLinks()
{
    reinterpret_cast<void(CC_CDECL *)()>(0x0051EDD0u)();
}

/* 0x51F1D0 (cdecl, two stack arguments: the entry word, then the head word; plain ret). Still original. */
void ReleaseLink(uint32_t word, uint32_t head)
{
    reinterpret_cast<void(CC_CDECL *)(uint32_t, uint32_t)>(0x0051F1D0u)(word, head);
}

} // namespace

/* 0x51F0B0 (cdecl, one stack argument; plain ret) */
uint8_t *TileLinks::Create(const Source &source)
{
    /* the count is read as a dword; the record keeps its low byte (mov byte [edi], dl) and only a positive count fills entries */
    const uint32_t count = source.count;
    uint8_t *record = AllocateLinks(count);
    record[0] = static_cast<uint8_t>(count);
    record[1] = 0xFD;
    /* the head word is the low word of the source dword at +4 (mov word [edi + 2], ax) */
    *reinterpret_cast<uint16_t *>(record + 2) = static_cast<uint16_t>(source.head);
    if (static_cast<int32_t>(count) > 0) {
        /* entries: the source dwords start at +8 and are 4 bytes apart; the record words start at +4 and are 2 bytes apart */
        const uint8_t *entries = reinterpret_cast<const uint8_t *>(&source) + 8;
        for (uint32_t k = 0; k < count; ++k) {
            const uint32_t entry = *reinterpret_cast<const uint32_t *>(entries + 4 * k);
            *reinterpret_cast<uint16_t *>(record + 4 + 2 * k) = static_cast<uint16_t>(entry);
        }
    }
    TouchLinks();
    return record;
}

/* 0x51ED30 (cdecl, three stack arguments; plain ret) */
bool TileLinks::ReplaceEntry(uint8_t *list, uint32_t value, uint16_t replacement)
{
    const uint32_t count = list[0];
    for (uint32_t i = 0; i < count; ++i) {
        uint16_t *entry = reinterpret_cast<uint16_t *>(list + 4 + 2 * i);
        if (static_cast<uint32_t>(*entry) == value) {
            *entry = replacement;
            return true;
        }
    }
    return false;
}

/* 0x51EC10 (cdecl, one stack argument; the original ends with a jump to 0x51EDD0) */
void TileLinks::Release(uint8_t *list)
{
    TouchLinks();
    /* the count is read before the pattern is written over it */
    const uint32_t count = list[0];
    *reinterpret_cast<uint32_t *>(list) = 0xFF00FF00u;
    /* ceil(count / 2) dwords from +4 (the rep stosd of the original) */
    const uint32_t dwords = (count + (count & 1u)) >> 1;
    uint32_t *words = reinterpret_cast<uint32_t *>(list + 4);
    for (uint32_t i = 0; i < dwords; ++i) {
        words[i] = 0xFF00FF00u;
    }
    /* the pool index of the record: its offset from 0x873E04 is a whole number of words; the mark at 0x869D38 is signed */
    const int32_t index = static_cast<int32_t>(reinterpret_cast<uint32_t>(list) - 0x00873E04u) >> 1;
    int32_t &poolMark = *reinterpret_cast<int32_t *>(0x00869D38u);
    if (index < poolMark) {
        poolMark = index;
    }
    TouchLinks();
}

/* 0x51F1F0 (cdecl, one stack argument; plain ret) */
void TileLinks::ReleaseEntries(uint8_t *list)
{
    const uint32_t count = list[0];
    const uint32_t head = *reinterpret_cast<uint16_t *>(list + 2);
    for (uint32_t k = 0; k < count; ++k) {
        const uint32_t word = *reinterpret_cast<uint16_t *>(list + 4 + 2 * k);
        ReleaseLink(word, head);
    }
    Release(list);
}

} // namespace game::map

CC_CDECL void S4R_TileLinks_Release(void *list)
{
    game::map::TileLinks::Release(static_cast<uint8_t *>(list));
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

CC_CDECL void S4R_TileLinks_ReleaseEntries(void *list)
{
    game::map::TileLinks::ReleaseEntries(static_cast<uint8_t *>(list));
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

CC_CDECL uint8_t *S4R_TileLinks_Create(const void *source)
{
    return game::map::TileLinks::Create(*static_cast<const game::map::TileLinks::Source *>(source));
}

CC_CDECL bool S4R_TileLinks_ReplaceEntry(void *list, uint32_t value, uint16_t replacement)
{
    return game::map::TileLinks::ReplaceEntry(static_cast<uint8_t *>(list), value, replacement);
}
