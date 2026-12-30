/* game/map/TileLinks.hpp - the word lists of the tiling code: a link record is a byte count at +0, the byte 0xFD at +1, a
   word at +2 and one word per entry from +4 on, allocated from the word pool at 0x873E04 by 0x51F030 (the "Tiling: Out of
   links!" allocator in TilesAndLinks.cpp). The class name is a guess after that source file; the owner is not named yet. */
#ifndef S4R_GAME_MAP_TILELINKS_HPP
#define S4R_GAME_MAP_TILELINKS_HPP

#include "msvc6.h"
#include "game/map/TileLinkList.hpp"

namespace game::map {

class TileIdSet;

class TileLinks {
public:
    /* The source of a new link record, as 0x51F0B0 reads it: a dword count at +0, the head word (low word of the dword at +4),
       and the entries from +8 on, one dword each of which the record keeps the low word of. */
    struct Source {
        uint32_t count;
        uint32_t head;
        uint32_t entries[];
    };

    /* 0x51F0B0 (cdecl, one stack argument, the source record; plain ret): allocates a record for count entries, writes the
       count byte, the 0xFD marker, the head word and the low word of each entry, then calls the no-op 0x51EDD0. Returns the
       record. The allocator 0x51F030 is still original. */
    static TileLinkList *Create(const Source &source);

    /* 0x51ED30 (cdecl, three stack arguments, plain ret; bool result): looks for value among the entry words of the record
       (count byte at +0, words from +4). When found, the entry is set to replacement and true is returned. The compare is a
       dword compare of value with the zero-extended entry word, so a value above 0xFFFF never matches. */
    static bool ReplaceEntry(TileLinkList *list, uint32_t value, uint16_t replacement);

    /* 0x51EC10 (cdecl, one stack argument, the record; the original tail-calls the no-op 0x51EDD0): sets the record's count
       byte and its words to the pattern 0xFF00FF00 (ceil(count / 2) dwords after the head), and when the record's pool index
       is below the pool mark at 0x869D38, lowers the mark to that index (signed compare). The record's index is its offset
       from the word pool 0x873E04, divided by 2. */
    static void Release(TileLinkList *list);

    /* 0x51F1F0 (cdecl, one stack argument, the record; plain ret): for each entry word, calls the original 0x51F1D0 with
       (word, head word), where the head is the word at +2, and then calls Release on the record. */
    static void ReleaseEntries(TileLinkList *list);

    /* 0x51F230 (cdecl, one stack argument, the record; plain ret; name a guess, the mirror of ReleaseEntries): for each entry word,
       calls AddWord (0x51F100) with (word, head word), where the head is the word at +2. */
    static void AddEntries(TileLinkList *list);

    /* 0x51ECA0 (cdecl, two stack arguments: the list, the value; bool result): finds the first entry word equal to value (a
       dword compare with the zero-extended word). When found, the last entry moves into its slot, the last slot is set to
       0xFF00, the count drops by one, and when the old count was odd the first-free mark at 0x869D38 is lowered to the pool
       index past the released words. Returns true when an entry was removed; the no-op 0x51EDD0 is called either way. */
    static bool RemoveEntry(TileLinkList *list, uint32_t value);

    /* 0x51EC60 (cdecl, two stack arguments: the list, the value; plain ret): appends the low word of value as the entry
       after the last one, raises the count byte by one, and raises the top mark at 0x86BDFC to the pool index of the
       record's last word when that index is larger. The mark is a signed compare-by-store. */
    static void AppendEntry(TileLinkList *list, uint32_t value);

    /* 0x51F100 (cdecl, two stack arguments: the record index, the value; plain ret). Appends value to the list of the record
       unless it is already there; see TileLinks.cpp. */
    static void AddWord(uint32_t index, uint32_t value);

    /* 0x51F1D0 (cdecl, two stack arguments: the record index, then the value; plain ret; name a guess): removes value from the
       link list of the record at index (its link pointer at +0x10 in the record table at 0x9040F8), with RemoveEntry. */
    static void RemoveFromRecord(uint32_t index, uint32_t value);

    /* 0x51EB50 (cdecl, one stack argument: the number of words; eax result; the name is a guess): the first index of a free run
       of words in the word pool, or 0. It moves the first-free mark (0x869D38) and the top mark (0x86BDFC) as it scans. */
    static int32_t FindFreeRun(int32_t words);

    /* 0x51EB10 (cdecl, one stack argument: the number of words; eax result; the name is a guess): allocates count entries of a
       list (count rounded up to even, plus two words) with FindFreeRun, raises the top mark to the end of the block, and returns
       its first index, or 0. */
    static int32_t AllocateWords(int32_t count);

    /* 0x51F030 (cdecl, one stack argument: the entry count; returns the record's address in the word pool at 0x873E04): AllocateWords
       (0x51EB10) first; when that fails, CompactWordPool(0x10) and a second AllocateWords, whose success runs CompactWordPool(0x7FFFFFFF)
       (the second block is then not used: the original's quirk, kept); then a third AllocateWords. When all fail, the debug report
       "Tiling: Out of links!" (BBSupportDbgReport, the stdcall import 0x5C1054) runs, an int3 when it answers 1, and the pool base is returned. */
    static TileLinkList *AllocateLinks(uint32_t count);

    /* 0x51EAA0 (cdecl, no arguments; plain ret; eax = the top mark): the first-free mark (0x869D38) takes the top mark (0x86BDFC),
       the dword at 0x869D40 is cleared (not named yet), then TouchLinks (0x51EDD0, the no-op) runs. Called by
       CTiling::BuildTileNeighbourLists, which does not read the result. */
    static int32_t ResetFirstFreeToTop();

    /* 0x51EA40 (cdecl, no arguments; plain ret): resets the word pools at 0x873E04 and 0x8F3E00: the head bytes and words of each,
       the 0xFF00 fill of the words from 0x873E08 up to 0x8F3E00 (0x1FFFE dwords of 0xFF00FF00), the byte 0xFC or 0xFE after the first
       byte, the dword at 0x869D40 = 1, and both the first-free mark (0x869D38) and the top mark (0x86BDFC) = 2. Called by
       CTiling::BuildTileNeighbourLists before the neighbour lists are built. */
    static void ResetPools();

    /* 0x51EAC0 (cdecl, one stack argument: the TileIdSet; plain ret; returns the record): a record of the set's ids, bumped from the top
       mark. The top mark goes up by count (rounded up to even) + 2. The record gets the count byte, the byte 0xFD, the set's value
       (low word) at +2, then the low word of each id from +4 on. Returns the record's address (0x873E04 + 2 * the old top mark).
       It does not allocate with FindFreeRun: the caller reads the result as the record (the neighbour list of the tile). */
    static TileLinkList *CreateFromSet(const TileIdSet *set);
};

} // namespace game::map

CC_CDECL uint8_t *S4R_TileLinks_Create(const void *source);
CC_CDECL bool S4R_TileLinks_ReplaceEntry(void *list, uint32_t value, uint16_t replacement);
CC_CDECL void S4R_TileLinks_Release(void *list);
CC_CDECL void S4R_TileLinks_ReleaseEntries(void *list);
CC_CDECL void S4R_TileLinks_AddEntries(void *list);
CC_CDECL bool S4R_TileLinks_RemoveEntry(void *list, uint32_t value);
CC_CDECL void S4R_TileLinks_AppendEntry(void *list, uint32_t value);
CC_CDECL void S4R_TileLinks_AddWord(uint32_t index, uint32_t value);
CC_CDECL void S4R_TileLinks_RemoveFromRecord(uint32_t index, uint32_t value);
CC_CDECL int32_t S4R_TileLinks_FindFreeRun(int32_t words);
CC_CDECL int32_t S4R_TileLinks_AllocateWords(int32_t count);
CC_CDECL uint8_t *S4R_TileLinks_AllocateLinks(uint32_t count); /* 0x51F030 (cdecl, ret 0) */
CC_CDECL void S4R_TileLinks_TouchLinks(); /* 0x51EDD0 (cdecl, no arguments, plain ret): a no-op in this build */
CC_CDECL int32_t S4R_TileLinks_ResetFirstFreeToTop(); /* 0x51EAA0 (cdecl, no arguments, plain ret; eax = the top mark) */
CC_CDECL void S4R_TileLinks_ResetPools(); /* 0x51EA40 (cdecl, no arguments, plain ret) */
CC_CDECL uint8_t *S4R_TileLinks_CreateFromSet(const void *set); /* 0x51EAC0 (cdecl, one stack argument, plain ret; returns the record) */

#endif
