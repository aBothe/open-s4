/**
 * @file CPlayerGameData.cpp
 * @brief CPlayerGameData (namespace game)
 * @details
 *   CPlayerGameData: Load 0x4B89B0 and Save 0x4B89F0 (slots 0 and 1) with their counted-block helpers 0x4B8930 and 0x4B8980. The constructor 0x4F0F90 (EH frame) is CPlayerGameData::CPlayerGameData. Read in full.
 */

/* game/CPlayerGameData.cpp - CPlayerGameData: Load (0x4B89B0, slot 0) and Save (0x4B89F0, slot 1), and their counted
 * block helpers LoadBlock (0x4B8930) and SaveBlock (0x4B8980). The stream is the save stream (the CMemStream of
 * io/stream, vtable 0x5C1E90): slot 0 reads bytes (stdcall: stream, buf, count), slot 1 reads a dword between two
 * bounds (stdcall: stream, min, max), slot 4 writes bytes (stdcall: stream, buf, count) and slot 5 writes a dword
 * (stdcall: stream, value). */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "UnwindGuard.hpp"
#include "game/CPlayerGameData.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "io/stream/CMemStream.hpp"

#define OPERATOR_NEW(size) msvc6::OperatorNew((size))
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

#define STREAM_READ(stream, buf, count) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->Read((buf), (count)))
#define STREAM_READ_INDEX(stream, min, max) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->ReadIndex((min), (max)))
#define STREAM_WRITE(stream, buf, count) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteBytes((buf), (count)))
#define STREAM_WRITE_DWORD(stream, value) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteDword((value)))

/* 0x4B8930 (stdcall, ret 0xC): reads a dword count between 1 and maxSize, the count of bytes into dst, and zeroes the
   rest of the maxSize bytes */
void CC_STDCALL S4R_CPlayerGameData_LoadBlock(void *stream, void *dst, uint32_t maxSize)
{
    uint32_t count = STREAM_READ_INDEX(stream, 1, maxSize);
    STREAM_READ(stream, dst, count);
    if (count < maxSize)
        __builtin_memset((uint8_t *)dst + count, 0, maxSize - count);
}

/* 0x4B8980 (stdcall, ret 0xC): writes the size as a dword, then the size bytes */
void CC_STDCALL S4R_CPlayerGameData_SaveBlock(void *stream, const void *src, uint32_t size)
{
    STREAM_WRITE_DWORD(stream, size);
    STREAM_WRITE(stream, src, size);
    S4R_NO_TAIL_JUMP();  /* keeps the last call from becoming a tail jump (the ret 0xC is the function's own) */
}

namespace game {

/* 0x4B89B0 (slot 0): the version tag (both bounds the tag), then the two counted blocks */
void CPlayerGameData::Load(void *stream)
{
    STREAM_READ_INDEX(stream, CPLAYERGAMEDATA_TAG, CPLAYERGAMEDATA_TAG);
    S4R_CPlayerGameData_LoadBlock(stream, &keyBlock, 0x70);
    S4R_CPlayerGameData_LoadBlock(stream, block78, 8);
}

/* 0x4B89F0 (slot 1): the version tag, then the two counted blocks */
void CPlayerGameData::Save(void *stream)
{
    STREAM_WRITE_DWORD(stream, CPLAYERGAMEDATA_TAG);
    S4R_CPlayerGameData_SaveBlock(stream, &keyBlock, 0x70);
    S4R_CPlayerGameData_SaveBlock(stream, block78, 8);
}

/* 0x4B88C0 (thiscall, no arguments; ret 0): Reset. The order of the original: playerLostMarker is set, then keyBlock is initialised by
   SPlayerBlock::Init (0x4B8860; its address is this + 8, passed as ecx), block78 is zeroed, every node of the slot list is unlinked
   and freed (the count goes down by one for each), and the first node of the list is stored at +0x8C. The original has no
   exception frame. */
void CPlayerGameData::Reset()
{
    playerLostMarker = 0x536034CFu;
    keyBlock.Init();
    __builtin_memset(block78, 0, sizeof block78);
    SlotNode *const sentinel = static_cast<SlotNode *>(slotListSentinel);
    SlotNode *node = sentinel->next;
    while (node != sentinel) {
        SlotNode *const next = node->next;
        node->prev->next = next;
        next->prev = node->prev;
        OPERATOR_DELETE(node);
        slotNodeCount -= 1;
        node = next;
    }
    slotListFirst = sentinel->next;
}


/* 0x4F0F90 (thiscall, no arguments; ret 0; returns this): the constructor. The sentinel is allocated and linked to itself, the
   count is zero, then Reset runs; if Reset throws, the list is freed (the unwind action of the original,
   0x47A500, the std::list destructor, on this + 0x80). The stack byte the original copies into flag80 is not an argument; zero is stored. */
CPlayerGameData::CPlayerGameData()
{
    flag80 = 0;
    SlotNode *const sentinel = static_cast<SlotNode *>(OPERATOR_NEW(sizeof(SlotNode)));
    sentinel->next = sentinel;
    sentinel->prev = sentinel;
    slotListSentinel = sentinel;
    slotNodeCount = 0;
    msvc6::UnwindGuard freeSlotList([this] { FreeSlotList(); });
    Reset();
    freeSlotList.Dismiss();
}

/* the destructor: the slot list is freed (the body of 0x4F1040, FreeSlotList) */
CPlayerGameData::~CPlayerGameData()
{
    FreeSlotList();
}

/* unlinks and frees each node between the sentinel and itself; slotNodeCount goes down by one per node */
void CPlayerGameData::FreeSlotNodes()
{
    SlotNode *sentinel = static_cast<SlotNode *>(slotListSentinel);
    SlotNode *node = sentinel->next;
    while (node != sentinel) {
        SlotNode *next = node->next;
        node->prev->next = next;
        next->prev = node->prev;
        OPERATOR_DELETE(node);
        slotNodeCount -= 1;
        node = next;
    }
}

/* 0x4F1040 (thiscall, no arguments; ret 0): the nodes, then the sentinel itself, are freed; the list is empty afterwards */
void CPlayerGameData::FreeSlotList()
{
    FreeSlotNodes();
    OPERATOR_DELETE(slotListSentinel);
    slotListSentinel = nullptr;
    slotNodeCount = 0;
}

/* 0x4B8A30 (thiscall, ret 4): the list is emptied first (each node is unlinked, freed and the count goes down), then
   a node is appended for every eco sector slot of the player, found by FindSlotOfOwner and FindSlotOfOwnerAfter. */
void CPlayerGameData::ResetSlotList(int player)
{
    FreeSlotNodes();

    game::ecosector::CEcoSectorManager &sectors = game::ecosector::CEcoSectorManager::Instance();
    int slot = sectors.FindSlotOfOwner(player);
    while (slot > 0) {
        AppendSlot(static_cast<uint16_t>(slot));
        slot = sectors.FindSlotOfOwnerAfter(player, slot);
    }
}

/* 0x4B8AB0 (thiscall, ret 4): a new node goes at the end of the list, before the sentinel, and holds the word */
void CPlayerGameData::AppendSlot(uint16_t slot)
{
    SlotNode *sentinel = static_cast<SlotNode *>(slotListSentinel);
    SlotNode *last = sentinel->prev;
    SlotNode *node = static_cast<SlotNode *>(OPERATOR_NEW(sizeof(SlotNode)));
    node->next = sentinel;
    node->prev = last;
    sentinel->prev = node;
    last->next = node;
    node->slot = slot;
    slotNodeCount += 1;
}

/* 0x4B8B10 (thiscall, ret 4): every node that holds the word is unlinked and freed; the others stay in place */
void CPlayerGameData::RemoveSlot(uint16_t slot)
{
    SlotNode *sentinel = static_cast<SlotNode *>(slotListSentinel);
    SlotNode *node = sentinel->next;
    while (node != sentinel) {
        SlotNode *next = node->next;
        if (node->slot == slot) {
            node->prev->next = next;
            next->prev = node->prev;
            OPERATOR_DELETE(node);
            slotNodeCount -= 1;
        }
        node = next;
    }
}

} /* namespace game */

void CC_THISCALL S4R_CPlayerGameData_Reset(game::CPlayerGameData *self)
{
    self->Reset();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F0F90 (thiscall, no arguments; ret 0; returns self) */
game::CPlayerGameData *CC_THISCALL S4R_CPlayerGameData_Construct(game::CPlayerGameData *self)
{
    return new (self) game::CPlayerGameData();
}

/* 0x4B89B0 (slot 0) */
void CC_STDCALL S4R_CPlayerGameData_Load(game::CPlayerGameData *self, void *stream)
{
    self->game::CPlayerGameData::Load(stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4B89F0 (slot 1) */
void CC_STDCALL S4R_CPlayerGameData_Save(game::CPlayerGameData *self, void *stream)
{
    self->game::CPlayerGameData::Save(stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4B8A30 (thiscall, ret 4) */
void CC_THISCALL S4R_CPlayerGameData_ResetSlotList(game::CPlayerGameData *self, int player)
{
    self->ResetSlotList(player);
}

/* 0x4F1040 (thiscall, ret 0): the destructor body of the slot list (the static destructor calls it) */
void CC_THISCALL S4R_CPlayerGameData_FreeSlotList(game::CPlayerGameData *self)
{
    self->FreeSlotList();
}

/* 0x4B8AB0 (thiscall, ret 4) */
void CC_THISCALL S4R_CPlayerGameData_AppendSlot(game::CPlayerGameData *self, uint16_t slot)
{
    self->AppendSlot(slot);
}

/* 0x4B8B10 (thiscall, ret 4) */
void CC_THISCALL S4R_CPlayerGameData_RemoveSlot(game::CPlayerGameData *self, uint16_t slot)
{
    self->RemoveSlot(slot);
}
