/* MapCheckWords.hpp - the 16-bit counters of the map check (0x420480) that live in its stack frame. The original keeps them
 * in the frame at E0 + 0x558 .. 0xD17 (E0 = the stack pointer after the four register pushes, the frame's base). They are
 * addressed here by the same E0-relative byte offsets as the listing, so every access can be checked against the asm:
 * an access written as [esp + x] at a site where the stack pointer is E0 - n is At(x - n). The object counts are
 * indexed by player and record id (0x560 + 2 * (67 * player + id) in the listing), the cell counts by player and item
 * (0xA1E + 2 * (43 * player + item)). All of it is zeroed at the start, as the original's rep stosd does. */
#pragma once

#include <stdint.h>

namespace editor {
namespace mapcheck {

class MapCheckWords {
public:
    /* the first byte of the words, relative to E0 (the zeroing of 0x420480 starts at [esp + 0x558]) */
    static constexpr int32_t kFirstFrameOffset = 0x558;

    /* the counter at the E0-relative byte offset frameOffset (even offsets; 16-bit wrap as the original's word arithmetic) */
    uint16_t &At(int32_t frameOffset) { return words[(frameOffset - kFirstFrameOffset) / 2]; }
    uint16_t At(int32_t frameOffset) const { return words[(frameOffset - kFirstFrameOffset) / 2]; }

private:
    /* 0x558 .. 0xD17 is 0x7C0 bytes: 992 words */
    uint16_t words[0x3E0]{};
};

} // namespace mapcheck
} // namespace editor
