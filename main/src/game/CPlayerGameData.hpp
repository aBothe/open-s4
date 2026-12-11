/* game/CPlayerGameData.hpp - CPlayerGameData (RTTI, vtable 0x5E8D18): the part of a player's game data that is saved.
 * The CPlayerManager (vtable 0x5E8D00, the global at 0x7D19AC) calls its Load and Save for each player (0x4F1466 and
 * 0x4F14E5, still original); the manager's vtable has them as its slots 6 and 7.
 *
 * Vtable: slots 0 and 1 are Load and Save (stdcall, the object and the stream as two arguments; ret 8). Each one first
 * reads (Load) or writes (Save) a version dword, the tag 0x76234526, through the stream's virtual slots, then two
 * counted blocks: 0x70 bytes at +0x08 and 8 bytes at +0x78. A counted block is a dword count and the bytes; on Load the
 * count must be between 1 and the block size, and the rest of the block is zeroed.
 *
 * The object's other fields are not known; only the saved part is named here. The size of the object is not known.
 * Namespace game. */
#ifndef S4R_CPLAYERGAMEDATA_HPP
#define S4R_CPLAYERGAMEDATA_HPP

#include "msvc6.h"

namespace game {

#define VTBL_CPlayerGameData      ((const void *)0x005E8D18)
#define CPLAYERGAMEDATA_TAG       0x76234526u  /* the version dword of the record (the same in Load and Save) */

class CPlayerGameData {
public:
    const void *vtable;      /* +0x00: VTBL_CPlayerGameData (stored by the constructor, not rebuilt) */
    uint32_t    field04;     /* +0x04: not read or written by Load and Save; use not known */
    uint8_t     block08[0x70]; /* +0x08: the first saved counted block (max 0x70 bytes) */
    uint8_t     block78[8];    /* +0x78: the second saved counted block (max 8 bytes) */

    /* 0x4B89B0 (stdcall, the object and the stream as two arguments; ret 8): slot 0 */
    void Load(void *stream);

    /* 0x4B89F0 (stdcall, the object and the stream as two arguments; ret 8): slot 1 */
    void Save(void *stream);
};

static_assert(offsetof(CPlayerGameData, vtable) == 0x00, "CPlayerGameData::vtable");
static_assert(offsetof(CPlayerGameData, block08) == 0x08, "CPlayerGameData::block08");
static_assert(offsetof(CPlayerGameData, block78) == 0x78, "CPlayerGameData::block78");

} /* namespace game */

/* hook entry points (CPlayerGameData.cpp) */
void CC_STDCALL S4R_CPlayerGameData_Load(game::CPlayerGameData *self, void *stream); /* 0x4B89B0 (slot 0, ret 8) */
void CC_STDCALL S4R_CPlayerGameData_Save(game::CPlayerGameData *self, void *stream); /* 0x4B89F0 (slot 1, ret 8) */
/* the counted blocks (stdcall, ret 0xC) */
void CC_STDCALL S4R_CPlayerGameData_LoadBlock(void *stream, void *dst, uint32_t maxSize); /* 0x4B8930 */
void CC_STDCALL S4R_CPlayerGameData_SaveBlock(void *stream, const void *src, uint32_t size); /* 0x4B8980 */

#endif
