/* game/map/TileLinks.hpp - the word lists of the tiling code: a link record is a byte count at +0, the byte 0xFD at +1, a
   word at +2 and one word per entry from +4 on, allocated from the word pool at 0x873E04 by 0x51F030 (the "Tiling: Out of
   links!" allocator in TilesAndLinks.cpp). The class name is a guess after that source file; the owner is not named yet. */
#ifndef S4R_GAME_MAP_TILELINKS_HPP
#define S4R_GAME_MAP_TILELINKS_HPP

#include "msvc6.h"

namespace game::map {

class TileLinks {
public:
    /* The source of a new link record, as 0x51F0B0 reads it: a dword count at +0, the head word (low word of the dword at +4),
       and the entries from +8 on, one dword each of which the record keeps the low word of. */
    struct Source {
        uint32_t count;
        uint32_t head;
    };

    /* 0x51F0B0 (cdecl, one stack argument, the source record; plain ret): allocates a record for count entries, writes the
       count byte, the 0xFD marker, the head word and the low word of each entry, then calls the no-op 0x51EDD0. Returns the
       record. The allocator 0x51F030 is still original. */
    static uint8_t *Create(const Source &source);

    /* 0x51ED30 (cdecl, three stack arguments, plain ret; bool result): looks for value among the entry words of the record
       (count byte at +0, words from +4). When found, the entry is set to replacement and true is returned. The compare is a
       dword compare of value with the zero-extended entry word, so a value above 0xFFFF never matches. */
    static bool ReplaceEntry(uint8_t *list, uint32_t value, uint16_t replacement);

    /* 0x51EC10 (cdecl, one stack argument, the record; the original tail-calls the no-op 0x51EDD0): sets the record's count
       byte and its words to the pattern 0xFF00FF00 (ceil(count / 2) dwords after the head), and when the record's pool index
       is below the pool mark at 0x869D38, lowers the mark to that index (signed compare). The record's index is its offset
       from the word pool 0x873E04, divided by 2. */
    static void Release(uint8_t *list);

    /* 0x51F1F0 (cdecl, one stack argument, the record; plain ret): for each entry word, calls the original 0x51F1D0 with
       (word, head word), where the head is the word at +2, and then calls Release on the record. */
    static void ReleaseEntries(uint8_t *list);
};

} // namespace game::map

CC_CDECL uint8_t *S4R_TileLinks_Create(const void *source);
CC_CDECL bool S4R_TileLinks_ReplaceEntry(void *list, uint32_t value, uint16_t replacement);
CC_CDECL void S4R_TileLinks_Release(void *list);
CC_CDECL void S4R_TileLinks_ReleaseEntries(void *list);

#endif
