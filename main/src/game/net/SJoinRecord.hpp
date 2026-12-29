/* game/net/SJoinRecord.hpp - the 0x64-byte join record that a client sends to the host (kind 0x3F5, built by 0x57A7A0).
 * Offsets are the record's own. The name is 31 characters copied with wcsncpy and a zero last unit, which the original
 * stores as a separate word. The five version dwords are the globals 0xA326B0, 0xA326B4, 0xA326A4, 0xA326A0 and 0xA326A8
 * (their meaning is not known; the names are guesses by position). The last six bytes are not written by the original:
 * they are sent as they were on the stack, and the rebuild sends zeros. */
#ifndef S4R_SJOINRECORD_HPP
#define S4R_SJOINRECORD_HPP

#include <stdint.h>

namespace game::net {

struct __attribute__((packed)) SJoinRecord {
    wchar_t  name[32];        /* +0x00: the player's name (at most 31 units from wcsncpy, unit 31 stays 0) */
    uint8_t  flag;            /* +0x40: 1 */
    uint32_t engineAddress;   /* +0x41: this machine's address (the engine's slot 4) */
    uint32_t version0;        /* +0x45: global 0xA326B0 */
    uint32_t version1;        /* +0x49: global 0xA326B4 */
    uint32_t version2;        /* +0x4D: global 0xA326A4 */
    uint32_t version3;        /* +0x51: global 0xA326A0 */
    uint32_t version4;        /* +0x55: global 0xA326A8 */
    uint8_t  unwritten59[4];  /* +0x59..+0x5C: not written by the original (zero here) */
    uint8_t  settings4A7;     /* +0x5D: the settings byte at +0x4A7 */
    uint8_t  unwritten5E[6];  /* +0x5E..+0x63: not written by the original (zero here) */
};

static_assert(sizeof(SJoinRecord) == 0x64, "game::net::SJoinRecord is 0x64 bytes");
static_assert(__builtin_offsetof(SJoinRecord, flag) == 0x40, "game::net::SJoinRecord");
static_assert(__builtin_offsetof(SJoinRecord, engineAddress) == 0x41, "game::net::SJoinRecord");
static_assert(__builtin_offsetof(SJoinRecord, version4) == 0x55, "game::net::SJoinRecord");
static_assert(__builtin_offsetof(SJoinRecord, settings4A7) == 0x5D, "game::net::SJoinRecord");

} // namespace game::net

#endif
