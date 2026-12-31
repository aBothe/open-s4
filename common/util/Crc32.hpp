/* util/Crc32.hpp - the game's CRC-32: the dword table at 0xA34120, no inversion of the state. The record checksum
   (0x404DA0), the map file checksum (CMapFile), the general chunk (0x407F80, 0x407F30, 0x407EF0) and the campaign save
   check (0x4E99D0) use it. The 16-bit values the game stores are the low word of the state with its two bytes swapped. */
#ifndef S4R_CRC32_HPP
#define S4R_CRC32_HPP

#include "msvc6.h"

namespace util {

class Crc32 {
public:
    /* the 256 dwords of the table (the exe's place was 0x00A34120); zero until InitTable fills them, as the exe's data is */
    static inline uint32_t s_table[256] = {};
    static const uint32_t *Table() { return s_table; }

    /* the state after one more byte */
    static uint32_t Update(uint32_t state, uint8_t byte) { return (state >> 8) ^ Table()[(state & 0xff) ^ byte]; }

    /* the state after `count` more bytes */
    static uint32_t Update(uint32_t state, const void *data, uint32_t count)
    {
        const uint8_t *bytes = static_cast<const uint8_t *>(data);
        for (uint32_t i = 0; i < count; ++i)
            state = Update(state, bytes[i]);
        return state;
    }

    /* the low 16 bits of the state, the two bytes swapped */
    static uint32_t Swapped16(uint32_t state) { return ((state & 0xff) << 8) | ((state >> 8) & 0xff); }

    /* 0x4E99D0: the 16-bit checksum of `length` bytes from a zero state; a count of zero or less gives 0 */
    static uint32_t Checksum16(const void *data, int length)
    {
        return length > 0 ? Swapped16(Update(0, data, static_cast<uint32_t>(length))) : 0;
    }

    /* 0x406A30 (and 0x407FB0, the same code; cdecl, ret): fills the 256 dwords at 0xA34120 once; the flag byte at 0xA34104
       is set first. Each entry is a 16-bit value. Then it registers the no-op 0x406B00 with the CRT (0x5B0204, cdecl). */
    static void InitTable();

    /* 0x406B00 (cdecl, ret 0): the no-op that InitTable registers with the CRT (0x5B0204); the original is a bare ret */
    static void AtExitNoOp();
};

}

/* hook entry (cdecl, two stack arguments: the bytes and their signed count; ret 0; returns eax) */
unsigned CC_CDECL S4R_Crc16Swapped(const void *data, int length); /* 0x4e99d0 */
void CC_CDECL S4R_Crc32_InitTable(); /* 0x406a30 (cdecl, ret): util::Crc32::InitTable; 0x407fb0 is the same code */
void CC_CDECL S4R_Crc32_AtExitNoOp(); /* 0x406b00 (cdecl, ret 0): util::Crc32::AtExitNoOp */

#endif
