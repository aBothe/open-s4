/* game/net/SHostAnnounceMessage.hpp - the 0x66-byte message of kind 0x3FF that CGameHost::OnNewHostRecord (0x577540) sends
 * to the first client. It is a word kind followed by the body of SJoinRecord (game/net/SJoinRecord.hpp, the join record
 * of 0x577AD0): the name at +2 (the record's +0 plus the kind word), the engine address at +0x43, the five version
 * dwords at +0x47..+0x5A, the settings byte at +0x5F. The bytes that SJoinRecord leaves unwritten (+0x5B..+0x65) are
 * filled from the list-B record and the probe. The names of those are neutral: they are not known yet.
 * Offsets are the message's own (the kind word is at +0). */
#ifndef S4R_SHOSTANNOUNCEMESSAGE_HPP
#define S4R_SHOSTANNOUNCEMESSAGE_HPP

#include <stdint.h>

namespace game::net {

struct __attribute__((packed)) SHostAnnounceMessage {
    uint16_t kind;                /* +0x00: 0x3FF (the message kind; the name of the kind is not known) */
    wchar_t  name[32];            /* +0x02: the local player's name (CopyPlayerName, 31 units from wcsncpy); unit 31 is 0 */
    uint8_t  recordByte4;         /* +0x42: byte 4 of the list-B record (the ListBNode's recordB4) */
    uint32_t engineAddress;       /* +0x43: this machine's address (LocalAddress, the engine's slot 4) */
    uint32_t version0;            /* +0x47: global 0xA326B0 (FileVersionMS) */
    uint32_t version1;            /* +0x4B: global 0xA326B4 (FileVersionLS) */
    uint32_t version2;            /* +0x4F: global 0xA326A4 (DisplayValue0) */
    uint32_t version3;            /* +0x53: global 0xA326A0 (DisplayValue1) */
    uint32_t version4;            /* +0x57: global 0xA326A8 (DisplayValue2) */
    uint32_t recordDword15B;      /* +0x5B: the list-B record's dword at +0x15B (name not known) */
    uint8_t  settings4A7;         /* +0x5F: the game settings' byte at +0x4A7 */
    uint8_t  recordNeedsTest;     /* +0x60: the list-B record's byte at +0x163 (0 = the record needs no test) */
    uint32_t recordValue;         /* +0x61: the list-B record's int at +0x15F (the value the record test compares) */
    uint8_t  chunkByte83C;        /* +0x65: byte +0x83C of the probe (CGameChunkGeneral::b83c) after S4R_CheckSaveFileAddOns */
};

static_assert(sizeof(SHostAnnounceMessage) == 0x66, "game::net::SHostAnnounceMessage is 0x66 bytes");
static_assert(__builtin_offsetof(SHostAnnounceMessage, name) == 0x02, "game::net::SHostAnnounceMessage");
static_assert(__builtin_offsetof(SHostAnnounceMessage, recordByte4) == 0x42, "game::net::SHostAnnounceMessage");
static_assert(__builtin_offsetof(SHostAnnounceMessage, engineAddress) == 0x43, "game::net::SHostAnnounceMessage");
static_assert(__builtin_offsetof(SHostAnnounceMessage, version0) == 0x47, "game::net::SHostAnnounceMessage");
static_assert(__builtin_offsetof(SHostAnnounceMessage, version4) == 0x57, "game::net::SHostAnnounceMessage");
static_assert(__builtin_offsetof(SHostAnnounceMessage, settings4A7) == 0x5F, "game::net::SHostAnnounceMessage");
static_assert(__builtin_offsetof(SHostAnnounceMessage, chunkByte83C) == 0x65, "game::net::SHostAnnounceMessage");

} // namespace game::net

#endif
