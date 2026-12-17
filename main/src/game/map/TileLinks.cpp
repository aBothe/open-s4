/* game/map/TileLinks.cpp - see TileLinks.hpp */
#include "s4.h"
#include "game/map/TileLinks.hpp"
#include "game/map/TileRecord.hpp"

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
        RemoveFromRecord(word, head);
    }
    Release(list);
}

/* 0x51ECA0 (cdecl, two stack arguments; bool result; plain ret) */
bool TileLinks::RemoveEntry(uint8_t *list, uint32_t value)
{
    const uint32_t count = list[0];
    for (uint32_t i = 0; i < count; ++i) {
        uint16_t *entry = reinterpret_cast<uint16_t *>(list + 4 + 2 * i);
        if (static_cast<uint32_t>(*entry) != value) {
            continue;
        }
        /* the last entry (at +2 + 2 * count, the word after the entries) moves into the removed slot, and its own slot is cleared */
        uint16_t *last = reinterpret_cast<uint16_t *>(list + 2 + 2 * count);
        *entry = *last;
        *last = 0xFF00u;
        list[0] = static_cast<uint8_t>(count - 1);
        if (count & 1u) {
            /* an odd old count frees the pool index past the released words; the first-free mark at 0x869D38 is signed */
            const int32_t base = static_cast<int32_t>(reinterpret_cast<uint32_t>(list) - 0x00873E04u) >> 1;
            const int32_t freed = base + static_cast<int32_t>(((count - 1) & 1u) + count + 1);
            int32_t &firstFree = *reinterpret_cast<int32_t *>(0x00869D38u);
            if (freed < firstFree) {
                firstFree = freed;
            }
        }
        TouchLinks();
        return true;
    }
    TouchLinks();
    return false;
}

/* 0x51EC60 (cdecl, two stack arguments; plain ret) */
void TileLinks::AppendEntry(uint8_t *list, uint32_t value)
{
    const uint32_t count = list[0];
    list[0] = static_cast<uint8_t>(count + 1);
    *reinterpret_cast<uint16_t *>(list + 4 + 2 * count) = static_cast<uint16_t>(value);
    const int32_t base = static_cast<int32_t>(reinterpret_cast<uint32_t>(list) - 0x00873E04u) >> 1;
    const int32_t used = base + static_cast<int32_t>(((count - 1) & 1u) + count + 3);
    int32_t &topMark = *reinterpret_cast<int32_t *>(0x0086BDFCu);
    if (used >= topMark) {
        topMark = used;
    }
}

/* 0x51F1D0 (cdecl, two stack arguments; plain ret) */
void TileLinks::RemoveFromRecord(uint32_t index, uint32_t value)
{
    uint8_t *list = reinterpret_cast<uint8_t *>(TileRecord::At(index).Words());
    RemoveEntry(list, value);
}

/* 0x51F100 (cdecl, two stack arguments: the record index, the value; plain ret). The list of the record is the count byte at +0,
   the head word at +2 and one word per entry from +4. When the value is among the entries nothing changes. Otherwise, when the
   slot after the last entry is free (its high byte is 0xFF), the value is appended. Else the list is copied to a block from
   AllocateLinks (0x51F030) of the same count, the record takes the new block, the old list is released, and the value is
   appended to the new list. TouchLinks (0x51EDD0, a no-op) is called last in both cases. */
void TileLinks::AddWord(uint32_t index, uint32_t value)
{
    TileRecord &record = TileRecord::At(index);
    uint8_t *list = reinterpret_cast<uint8_t *>(record.Words());
    const uint32_t count = list[0];
    const uint16_t *words = reinterpret_cast<const uint16_t *>(list + 4);
    for (uint32_t k = 0; k < count; ++k)
    {
        if (words[k] == value)
            return;
    }

    if (list[5 + 2 * count] == 0xFFu)
    {
        AppendEntry(list, value);
    }
    else
    {
        uint8_t *fresh = AllocateLinks(count);
        record.SetWords(reinterpret_cast<uint16_t *>(fresh));
        /* the copy is (count + 3) / 2 dwords: the head and the words (the original copies the dwords with one loop) */
        const uint32_t dwords = (count + 3) >> 1;
        const uint32_t *src = reinterpret_cast<const uint32_t *>(list);
        uint32_t *dst = reinterpret_cast<uint32_t *>(fresh);
        for (uint32_t k = 0; k < dwords; ++k)
            dst[k] = src[k];
        Release(list);
        AppendEntry(fresh, value);
    }
    TouchLinks();
}

} // namespace game::map

CC_CDECL void S4R_TileLinks_AddWord(uint32_t index, uint32_t value)
{
    game::map::TileLinks::AddWord(index, value);
    S4R_NO_TAIL_JUMP();
}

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

CC_CDECL bool S4R_TileLinks_RemoveEntry(void *list, uint32_t value)
{
    const bool removed = game::map::TileLinks::RemoveEntry(static_cast<uint8_t *>(list), value);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return removed;
}

CC_CDECL void S4R_TileLinks_AppendEntry(void *list, uint32_t value)
{
    game::map::TileLinks::AppendEntry(static_cast<uint8_t *>(list), value);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

CC_CDECL void S4R_TileLinks_RemoveFromRecord(uint32_t index, uint32_t value)
{
    game::map::TileLinks::RemoveFromRecord(index, value);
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
