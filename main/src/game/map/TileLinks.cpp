/* game/map/TileLinks.cpp - game::map::TileLinks (see TileLinks.hpp): the word lists of the tiling code (the class name is a guess after
   TilesAndLinks.cpp). Owner calls: none; all functions are cdecl.
   Create (0x51F0B0, one argument); ReplaceEntry (0x51ED30, three arguments, bool).
   Release (0x51EC10, one argument): clears the list to 0xFF00FF00 and lowers the pool mark at 0x869D38.
   ReleaseEntries (0x51F1F0, one argument): calls RemoveFromRecord per entry word.
   AppendEntry (0x51EC60, two arguments): appends a word and raises the top mark at 0x86BDFC.
   RemoveEntry (0x51ECA0, two arguments, bool): removes the first match, moves the last entry into its slot and lowers the first-free
   mark at 0x869D38 for an odd count. Its only caller, RemoveFromRecord, calls it directly.
   RemoveFromRecord (0x51F1D0, two arguments): the record's link list (+0x10) through RemoveEntry.
   AddWord (0x51F100, two arguments: record index, value): appends the value to the record's word list unless it is there; a full list is
   copied to a block from 0x51F030 and the old one is released through Release; calls the no-op 0x51EDD0. The caller 0x51F234 (takes its
   list in eax) is not rebuilt.
   The allocator 0x51F030 is AllocateLinks (a static of TileLinks, ported); the free 0x51E920 is still original.
   Checked: checkrets 0 mismatches; random map 3190 of 3190 installed, 27 E06D7363 lines (baseline); with S4REBUILD_COUNT=1 the hooks counted
   Create 114, ReplaceEntry 2, Release 142, ReleaseEntries 52, AppendEntry 1776, RemoveFromRecord 1236. */
#include "game/map/CTilingState.hpp"
#include "s4.h"
#include "game/map/TileLinks.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/TileIdSet.hpp"
#include "BBSupportImports.h"

namespace game::map {

namespace {

/* 0x51EDD0 (cdecl, no arguments, plain ret): does nothing in this build. Still original. */
void TouchLinks()
{
    S4R_TileLinks_TouchLinks();
}

/* the first-free mark of the word pool (0x869D38, signed) and the top mark (0x86BDFC, signed) */
int32_t &FirstFreeMark()
{
    return ::game::map::CTilingState::Instance().wordPoolFirstFree;
}

int32_t &TopMark()
{
    return ::game::map::CTilingState::Instance().wordPoolTop;
}

namespace {

/* the header bytes and words of the two pools that ResetPools clears (the names are by use: the first pool 0x873E04, the
   second pool 0x8F3E00); the dword at 0x869D40 is cleared by ResetFirstFreeToTop and set by ResetPools (not named) */
uint16_t &FirstPoolHeadWordAt6() { return ::game::map::CTilingState::Instance().wordPool[1]; }
uint8_t &FirstPoolHeadByteAt5() { return reinterpret_cast<uint8_t *>(::game::map::CTilingState::Instance().wordPool)[1]; }
uint8_t &SecondPoolHeadByte() { return ::game::map::CTilingState::Instance().secondPoolHead[0]; }
uint8_t &SecondPoolHeadByteAt1() { return ::game::map::CTilingState::Instance().secondPoolHead[1]; }
uint16_t &SecondPoolHeadWordAt2() { return *reinterpret_cast<uint16_t *>(&::game::map::CTilingState::Instance().secondPoolHead[2]); }
int32_t &SpareWordPoolDword()
{
    static int32_t value;
    return value;
}
/* the dwords of the first pool from 0x873E08 on (0x1FFFE of them, up to the second pool) */
uint32_t *FirstPoolDwordsFromAt8() { return reinterpret_cast<uint32_t *>(&::game::map::CTilingState::Instance().wordPool[2]); }

} /* namespace */

/* the pool index of a record: its offset from the word pool (TileRecord::WordPool) in words */
int32_t PoolIndexOf(const uint8_t *list)
{
    return static_cast<int32_t>(reinterpret_cast<uint32_t>(list) - reinterpret_cast<uint32_t>(TileRecord::WordPool())) >> 1;
}

/* the high byte of the pool word at index (the word is at WordPool + 2 * index, little endian) */
uint8_t WordHigh(int32_t index)
{
    return reinterpret_cast<const uint8_t *>(TileRecord::WordPool())[2 * index + 1];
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
    const int32_t index = PoolIndexOf(list);
    if (index < FirstFreeMark()) {
        FirstFreeMark() = index;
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

/* 0x51F230 (cdecl, one stack argument; plain ret; name a guess) */
void TileLinks::AddEntries(uint8_t *list)
{
    const uint32_t count = list[0];
    const uint32_t head = *reinterpret_cast<uint16_t *>(list + 2);
    for (uint32_t k = 0; k < count; ++k) {
        const uint32_t word = *reinterpret_cast<uint16_t *>(list + 4 + 2 * k);
        AddWord(word, head);
    }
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
            const int32_t base = PoolIndexOf(list);
            const int32_t freed = base + static_cast<int32_t>(((count - 1) & 1u) + count + 1);
            if (freed < FirstFreeMark()) {
                FirstFreeMark() = freed;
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
    const int32_t base = PoolIndexOf(list);
    const int32_t used = base + static_cast<int32_t>(((count - 1) & 1u) + count + 3);
    if (used >= TopMark()) {
        TopMark() = used;
    }
}

/* 0x51EB50 (cdecl, one stack argument: the number of words; eax result; the name is a guess). Moves the first-free mark up to
   the first pool word, in steps of two, whose high byte is not below 0xFE. Then it moves the top mark down past the words
   whose high byte (two below it) is 0xFF. When the first-free index is below the top mark and the words from there on, up to
   the requested count, all have high byte 0xFF, that index is the result. Else the top mark is the result when the words
   above it still fit below 0x3FFFE, and 0 is the result when they do not. */
int32_t TileLinks::FindFreeRun(int32_t words)
{
    int32_t start = FirstFreeMark();
    while (WordHigh(start) < 0xFE) {
        start += 2;
    }
    FirstFreeMark() = start;

    int32_t top = TopMark();
    while (WordHigh(top - 2) == 0xFF) {
        top -= 2;
    }
    TopMark() = top;

    if (start < top) {
        const int32_t end = start + words;
        int32_t index = start;
        while (index < end && WordHigh(index) == 0xFF) {
            index += 2;
        }
        if (index >= end) {
            return start;
        }
    }
    /* signed, as the original's setl: the room above the top mark against the request */
    const int32_t room = 0x0003FFFE - top;
    return (room >= words) ? top : 0;
}

/* 0x51EB10 (cdecl, one stack argument: the number of words; eax result; the name is a guess). Allocates the words of a count
   entry list: the count rounded up to even, plus two. The block is found by FindFreeRun (0x51EB50); the top mark rises to its
   end when that is larger. Returns the first index of the block, or 0 when there is no room. */
int32_t TileLinks::AllocateWords(int32_t count)
{
    const int32_t words = count + (count & 1) + 2;
    const int32_t start = FindFreeRun(words);
    if (start == 0) {
        return 0;
    }
    const int32_t end = start + words;
    if (end > TopMark()) {
        TopMark() = end;
    }
    return start;
}

/* 0x51F1D0 (cdecl, two stack arguments; plain ret) */
void TileLinks::RemoveFromRecord(uint32_t index, uint32_t value)
{
    uint8_t *list = TileRecord::At(index).Links();
    RemoveEntry(list, value);
}

/* 0x51F030 (cdecl, one stack argument: the entry count; returns the record's address in the word pool). See the header for the steps.
   The second AllocateWords succeeding runs CompactWordPool(0x7FFFFFFF) and its block is then left unused (the original's quirk). The
   report is BBSupportDbgReport (stdcall import 0x5C1054, the file, line 0x558 and the text); answer 1 runs an int3. */
uint8_t *TileLinks::AllocateLinks(uint32_t count)
{
    const int32_t first = AllocateWords(static_cast<int32_t>(count));
    if (first != 0)
        return reinterpret_cast<uint8_t *>(TileRecord::WordPool() + first);
    CTiling::CompactWordPool(0x10);
    const int32_t second = AllocateWords(static_cast<int32_t>(count));
    if (second != 0)
        CTiling::CompactWordPool(0x7FFFFFFF);
    const int32_t third = AllocateWords(static_cast<int32_t>(count));
    if (third != 0)
        return reinterpret_cast<uint8_t *>(TileRecord::WordPool() + third);
    if (BBSupportDbgReport(
            1, CTiling::SourceFile(), 0x558u, reinterpret_cast<const char *>(0x00660790u)) == 1) {
        __asm__ __volatile__("int3");
    }
    return reinterpret_cast<uint8_t *>(TileRecord::WordPool());
}

/* 0x51F100 (cdecl, two stack arguments: the record index, the value; plain ret). The list of the record is the count byte at +0,
   the head word at +2 and one word per entry from +4. When the value is among the entries nothing changes. Otherwise, when the
   slot after the last entry is free (its high byte is 0xFF), the value is appended. Else the list is copied to a block from
   AllocateLinks (0x51F030) with count + 1 entries (one more than the list has, for the appended value; the first version of
   this rebuild passed count, so the append wrote one entry past the block and corrupted the next block: random map crash),
   the record takes the new block, the old list is released, and the value is
   appended to the new list. TouchLinks (0x51EDD0, a no-op) is called last in both cases. */
void TileLinks::AddWord(uint32_t index, uint32_t value)
{
    TileRecord &record = TileRecord::At(index);
    uint8_t *list = record.Links();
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
        uint8_t *fresh = AllocateLinks(count + 1);
        record.SetLinks(fresh);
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

/* 0x51EAA0 (cdecl, no arguments; plain ret; eax = the top mark): the first-free mark takes the top mark, the dword at 0x869D40 is
   cleared (not named), then the no-op TouchLinks runs (the original tail-jumps to it). */
int32_t TileLinks::ResetFirstFreeToTop()
{
    const int32_t top = TopMark();
    SpareWordPoolDword() = 0;
    FirstFreeMark() = top;
    TouchLinks();
    return top;
}

/* 0x51EA40 (cdecl, no arguments; plain ret). The byte and word stores come first, then the 0xFF00FF00 fill of 0x1FFFE dwords from
   0x873E08 (which ends at 0x8F3E00, the second pool), then the marks. */
void TileLinks::ResetPools()
{
    *reinterpret_cast<uint8_t *>(TileRecord::WordPool()) = 0;
    FirstPoolHeadWordAt6() = 0;
    SecondPoolHeadByte() = 0;
    SecondPoolHeadWordAt2() = 0;
    FirstPoolHeadByteAt5() = 0xFC;
    SecondPoolHeadByteAt1() = 0xFE;
    SpareWordPoolDword() = 1;
    uint32_t *const fill = FirstPoolDwordsFromAt8();
    for (uint32_t i = 0; i < 0x1FFFEu; ++i)
        fill[i] = 0xFF00FF00u;
    FirstFreeMark() = 2;
    TopMark() = 2;
}

/* 0x51EAC0 (cdecl, one stack argument: the set; plain ret; returns the record). The record is bumped from the top mark, which rises by
   the count rounded up to even, plus 2. The count is a signed compare: a count of 0 or less writes no ids. */
uint8_t *TileLinks::CreateFromSet(const TileIdSet *set)
{
    const int32_t oldTop = TopMark();
    const int32_t count = static_cast<int32_t>(set->count_);
    TopMark() = oldTop + count + (count & 1) + 2;

    uint8_t *const record = reinterpret_cast<uint8_t *>(
        reinterpret_cast<uintptr_t>(TileRecord::WordPool()) + static_cast<uintptr_t>(static_cast<uint32_t>(oldTop) * 2u));
    record[0] = static_cast<uint8_t>(count);
    record[1] = 0xFD;
    *reinterpret_cast<uint16_t *>(record + 2) = static_cast<uint16_t>(set->value_);
    if (count > 0) {
        const uint32_t *const ids = reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(set) + 8);
        uint16_t *const out = reinterpret_cast<uint16_t *>(record + 4);
        for (int32_t k = 0; k < count; ++k)
            out[k] = static_cast<uint16_t>(ids[k]);
    }
    return record;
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

CC_CDECL void S4R_TileLinks_AddEntries(void *list)
{
    game::map::TileLinks::AddEntries(static_cast<uint8_t *>(list));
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

CC_CDECL int32_t S4R_TileLinks_FindFreeRun(int32_t words)
{
    const int32_t start = game::map::TileLinks::FindFreeRun(words);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return start;
}

CC_CDECL int32_t S4R_TileLinks_AllocateWords(int32_t count)
{
    const int32_t start = game::map::TileLinks::AllocateWords(count);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return start;
}

CC_CDECL uint8_t *S4R_TileLinks_AllocateLinks(uint32_t count)
{
    uint8_t *const record = game::map::TileLinks::AllocateLinks(count);
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x51EDD0 (cdecl, no arguments, plain ret): the no-op that the list code calls last. Nothing to do in this build. */
CC_CDECL void S4R_TileLinks_TouchLinks()
{
}

/* 0x51EAA0 (cdecl, no arguments; plain ret; eax = the top mark) */
CC_CDECL int32_t S4R_TileLinks_ResetFirstFreeToTop()
{
    const int32_t top = game::map::TileLinks::ResetFirstFreeToTop();
    S4R_NO_TAIL_JUMP();
    return top;
}

/* 0x51EA40 (cdecl, no arguments, plain ret): thunk to TileLinks::ResetPools */
CC_CDECL void S4R_TileLinks_ResetPools()
{
    game::map::TileLinks::ResetPools();
    S4R_NO_TAIL_JUMP();
}

/* 0x51EAC0 (cdecl, one stack argument, plain ret; returns the record): thunk to TileLinks::CreateFromSet */
CC_CDECL uint8_t *S4R_TileLinks_CreateFromSet(const void *set)
{
    uint8_t *const record = game::map::TileLinks::CreateFromSet(static_cast<const game::map::TileIdSet *>(set));
    S4R_NO_TAIL_JUMP();
    return record;
}
