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

} // namespace game::map

CC_CDECL uint8_t *S4R_TileLinks_Create(const void *source)
{
    return game::map::TileLinks::Create(*static_cast<const game::map::TileLinks::Source *>(source));
}

CC_CDECL bool S4R_TileLinks_ReplaceEntry(void *list, uint32_t value, uint16_t replacement)
{
    return game::map::TileLinks::ReplaceEntry(static_cast<uint8_t *>(list), value, replacement);
}
