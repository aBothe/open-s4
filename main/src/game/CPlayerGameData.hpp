/* game/CPlayerGameData.hpp - CPlayerGameData (RTTI, vtable 0x5E8D18): the part of a player's game data that is saved.
 * Its constructor is 0x4F0F90 (Construct, EH frame): it stores the vtable at +0x00, a zero at +0x80,
 * a list sentinel at +0x84 and the count at +0x88. The CPlayerManager code calls Load and Save for each record at
 * 0x4F1466 and 0x4F14E5 (original; the manager's vtable 0x5E8D00 has only slots 0 to 2).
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
#include "game/SPlayerBlock.hpp"

namespace game {

#define VTBL_CPlayerGameData      ((const void *)EXE_ADDRESS(0x005E8D18))
#define CPLAYERGAMEDATA_TAG       0x76234526u  /* the version dword of the record (the same in Load and Save) */

class CPlayerGameData {
public:
    const void *vtable;      /* +0x00: VTBL_CPlayerGameData (stored by the constructor, not rebuilt) */
    uint32_t    playerLostMarker; /* +0x04: the lost marker of ScriptPlayerLostNatives; set to 0x536034CF by Reset; not read or written by Load and Save */
    SPlayerBlock keyBlock;     /* +0x08: the first saved counted block (max 0x70 bytes): the key sequences (SPlayerBlock's layout, 0x4B8860) */
    uint8_t     block78[8];    /* +0x78: the second saved counted block (max 8 bytes) */
    uint8_t     flag80;        /* +0x80: the original's constructor copies an uninitialised stack byte here (not an argument); Construct
                                  stores 0. Not read by Load and Save */
    void       *slotListSentinel; /* +0x84: the list sentinel node made by Construct (its next and previous point to itself) */
    int32_t     slotNodeCount; /* +0x88: zero after 0x4F0F90 */
    void       *slotListFirst; /* +0x8C: the first node of the slot list, stored by Reset (the sentinel itself when the list is empty) */

    /* 0x4F0F90 (thiscall, no arguments; ret 0; returns this): the constructor. The sentinel is made first; if Reset throws, the
       list is freed (the original's unwind action: std::list destructor 0x47A500 on this + 0x80). */
    CPlayerGameData *Construct();

    /* 0x4B88C0 (thiscall, no arguments; ret 0): Reset. Sets playerLostMarker to 0x536034CF, runs SPlayerBlock::Init (0x4B8860) on keyBlock,
       zeroes block78, frees every node of the slot list (slotNodeCount goes down by one per node) and stores the list's first node in slotListFirst. */
    void Reset();

    /* 0x4B89B0 (stdcall, the object and the stream as two arguments; ret 8): slot 0 */
    void Load(void *stream);

    /* 0x4B89F0 (stdcall, the object and the stream as two arguments; ret 8): slot 1 */
    void Save(void *stream);

    /* one node of the slot list at +0x84: next and previous link, then the word (an eco sector slot) */
    struct SlotNode {
        SlotNode *next;   /* +0x00 */
        SlotNode *prev;   /* +0x04 */
        uint16_t  slot;   /* +0x08 */
    };

    /* unlinks and frees every node of the slot list (the sentinel stays); slotNodeCount goes down by one per node */
    void FreeSlotNodes();

    /* 0x4B8A30 (thiscall, the player as one argument; ret 4): frees every node of the list, then appends one node
       for each eco sector slot owned by the player */
    void ResetSlotList(int player);

    /* 0x4F1040 (thiscall, no arguments; ret 0): the destructor body: frees the nodes, then the sentinel; the list pointer and count go to 0 */
    void FreeSlotList();

    /* 0x4B8AB0 (thiscall, the word as one argument; ret 4): appends a node holding the word */
    void AppendSlot(uint16_t slot);

    /* 0x4B8B10 (thiscall, the word as one argument; ret 4): unlinks and frees every node that holds the word */
    void RemoveSlot(uint16_t slot);
};

static_assert(offsetof(CPlayerGameData, vtable) == 0x00, "CPlayerGameData::vtable");
static_assert(offsetof(CPlayerGameData, playerLostMarker) == 0x04, "CPlayerGameData::playerLostMarker");
static_assert(offsetof(CPlayerGameData, keyBlock) == 0x08, "CPlayerGameData::keyBlock");
static_assert(offsetof(CPlayerGameData, block78) == 0x78, "CPlayerGameData::block78");
static_assert(offsetof(CPlayerGameData, flag80) == 0x80, "CPlayerGameData::flag80");
static_assert(offsetof(CPlayerGameData, slotListSentinel) == 0x84, "CPlayerGameData::slotListSentinel");
static_assert(offsetof(CPlayerGameData, slotNodeCount) == 0x88, "CPlayerGameData::slotNodeCount");
static_assert(offsetof(CPlayerGameData, slotListFirst) == 0x8C, "CPlayerGameData::slotListFirst");
static_assert(sizeof(CPlayerGameData::SlotNode) == 0xC, "CPlayerGameData::SlotNode");

} /* namespace game */

/* hook entry points (CPlayerGameData.cpp) */
void CC_STDCALL S4R_CPlayerGameData_Load(game::CPlayerGameData *self, void *stream); /* 0x4B89B0 (slot 0, ret 8) */
void CC_STDCALL S4R_CPlayerGameData_Save(game::CPlayerGameData *self, void *stream); /* 0x4B89F0 (slot 1, ret 8) */
/* the counted blocks (stdcall, ret 0xC) */
void CC_STDCALL S4R_CPlayerGameData_LoadBlock(void *stream, void *dst, uint32_t maxSize); /* 0x4B8930 */
void CC_STDCALL S4R_CPlayerGameData_SaveBlock(void *stream, const void *src, uint32_t size); /* 0x4B8980 */
/* the slot list (thiscall, ret 4) */
void CC_THISCALL S4R_CPlayerGameData_ResetSlotList(game::CPlayerGameData *self, int player); /* 0x4B8A30 */
void CC_THISCALL S4R_CPlayerGameData_FreeSlotList(game::CPlayerGameData *self); /* 0x4F1040 (ret 0) */
void CC_THISCALL S4R_CPlayerGameData_AppendSlot(game::CPlayerGameData *self, uint16_t slot); /* 0x4B8AB0 */
void CC_THISCALL S4R_CPlayerGameData_RemoveSlot(game::CPlayerGameData *self, uint16_t slot); /* 0x4B8B10 */
void CC_THISCALL S4R_CPlayerGameData_Reset(game::CPlayerGameData *self); /* 0x4B88C0 (ret 0) */
game::CPlayerGameData *CC_THISCALL S4R_CPlayerGameData_Construct(game::CPlayerGameData *self); /* 0x4F0F90 (ret 0; returns self) */

#endif
