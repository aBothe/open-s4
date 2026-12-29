/* game/net/SListBRecord.hpp - the 0x169-byte record of the game host's second list (CGameHost::ListBNode keeps it at node + 8) */
#ifndef S4R_SLISTBRECORD_HPP
#define S4R_SLISTBRECORD_HPP

#include <stddef.h>
#include <stdint.h>

namespace game::net {

/* One record of the second list: the key (the first dword), the name in wide characters (+0x09) and the map name in
 * narrow characters (+0x49), both NUL-terminated inside the record, and the fields the lobby connect screen reads.
 * Packed: the fields are not aligned. The byte +0x163 is read by 0x57BD70 too (its name is not known). */
struct __attribute__((packed)) SListBRecord {
    uint32_t key;                    /* +0x00 */
    uint8_t  byte04;                 /* +0x04 */
    uint8_t  stamp[4];               /* +0x05: the stamp written by the caller (CGameHost::ListBNode::stamp) */
    uint8_t  wideName[0x49 - 0x09];  /* +0x09: the name, read as a wchar_t string */
    uint8_t  mapName[0x152 - 0x49];  /* +0x49: the map name, read as a char string */
    uint32_t sessionPlayerCount;     /* +0x152: the player count of the session (the lobby's m_sessionPlayerCount) */
    uint32_t sessionPlayerCountCopy; /* +0x156: a copy of sessionPlayerCount, written by the host (CGameHost_LoadIni) */
    uint8_t  byte15A;                /* +0x15A */
    uint8_t  gap15B[0x163 - 0x15B];
    uint8_t  isSavegame;             /* +0x163: nonzero for a saved game (the lobby's m_isSavegame); also read by 0x57BD70 */
    uint8_t  gap164[0x168 - 0x164];
    uint8_t  byte168;                /* +0x168 */
};
static_assert(offsetof(SListBRecord, key) == 0x00, "SListBRecord::key");
static_assert(offsetof(SListBRecord, stamp) == 0x05, "SListBRecord::stamp");
static_assert(offsetof(SListBRecord, wideName) == 0x09, "SListBRecord::wideName");
static_assert(offsetof(SListBRecord, mapName) == 0x49, "SListBRecord::mapName");
static_assert(offsetof(SListBRecord, sessionPlayerCount) == 0x152, "SListBRecord::sessionPlayerCount");
static_assert(offsetof(SListBRecord, sessionPlayerCountCopy) == 0x156, "SListBRecord::sessionPlayerCountCopy");
static_assert(offsetof(SListBRecord, byte15A) == 0x15A, "SListBRecord::byte15A");
static_assert(offsetof(SListBRecord, isSavegame) == 0x163, "SListBRecord::isSavegame");
static_assert(offsetof(SListBRecord, byte168) == 0x168, "SListBRecord::byte168");
static_assert(sizeof(SListBRecord) == 0x169, "SListBRecord is 0x169 bytes");

}

#endif
