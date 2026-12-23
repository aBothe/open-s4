/**
 * @file CPlayerGameData.cpp
 * @brief CPlayerGameData (namespace game)
 * @details
 *   CPlayerGameData: Load 0x4B89B0 and Save 0x4B89F0 (slots 0 and 1) with their counted-block helpers 0x4B8930 and 0x4B8980. The constructor 0x4F0F90 (EH frame, vtable store) stays original. Read in full.
 */

/* game/CPlayerGameData.cpp - CPlayerGameData: Load (0x4B89B0, slot 0) and Save (0x4B89F0, slot 1), and their counted
 * block helpers LoadBlock (0x4B8930) and SaveBlock (0x4B8980). The stream is the save stream (the CMemStream of
 * io/stream, vtable 0x5C1E90): slot 0 reads bytes (stdcall: stream, buf, count), slot 1 reads a dword between two
 * bounds (stdcall: stream, min, max), slot 4 writes bytes (stdcall: stream, buf, count) and slot 5 writes a dword
 * (stdcall: stream, value). */
#include "s4.h"
#include "game/CPlayerGameData.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"

#define OPERATOR_NEW(size) ((void *(CC_CDECL *)(uint32_t))0x005B0242)((size))
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))

#define STREAM_READ(stream, buf, count) \
    (((uint32_t (CC_STDCALL *)(void *, void *, uint32_t))VFUNC((stream), 0))((stream), (buf), (count)))
#define STREAM_READ_INDEX(stream, min, max) \
    (((uint32_t (CC_STDCALL *)(void *, uint32_t, uint32_t))VFUNC((stream), 1))((stream), (min), (max)))
#define STREAM_WRITE(stream, buf, count) \
    (((void (CC_STDCALL *)(void *, const void *, uint32_t))VFUNC((stream), 4))((stream), (buf), (count)))
#define STREAM_WRITE_DWORD(stream, value) \
    (((void (CC_STDCALL *)(void *, uint32_t))VFUNC((stream), 5))((stream), (value)))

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
    S4R_CPlayerGameData_LoadBlock(stream, block08, 0x70);
    S4R_CPlayerGameData_LoadBlock(stream, block78, 8);
}

/* 0x4B89F0 (slot 1): the version tag, then the two counted blocks */
void CPlayerGameData::Save(void *stream)
{
    STREAM_WRITE_DWORD(stream, CPLAYERGAMEDATA_TAG);
    S4R_CPlayerGameData_SaveBlock(stream, block08, 0x70);
    S4R_CPlayerGameData_SaveBlock(stream, block78, 8);
}

/* 0x4B88C0 (thiscall, no arguments; ret 0): Reset. The order of the original: field04 is set, then the original 0x4B8860 runs on block08
   (its address is this + 8, passed as ecx), block78 is zeroed, every node of the slot list is unlinked and freed (the count goes down
   by one for each), and the first node of the list is stored at +0x8C. The original has no exception frame. */
void CPlayerGameData::Reset()
{
    field04 = 0x536034CFu;
    ((void (CC_THISCALL *)(void *))0x004B8860u)(&block08);
    __builtin_memset(block78, 0, sizeof block78);
    SlotNode *const sentinel = static_cast<SlotNode *>(listSentinel84);
    SlotNode *node = sentinel->next;
    while (node != sentinel) {
        SlotNode *const next = node->next;
        node->prev->next = next;
        next->prev = node->prev;
        OPERATOR_DELETE(node);
        count88 -= 1;
        node = next;
    }
    listHead8C = sentinel->next;
}


/* 0x4B8A30 (thiscall, ret 4): the list is emptied first (each node is unlinked, freed and the count goes down), then
   a node is appended for every eco sector slot of the player, found by FindSlotOfOwner and FindSlotOfOwnerAfter. */
void CPlayerGameData::ResetSlotList(int player)
{
    SlotNode *sentinel = static_cast<SlotNode *>(listSentinel84);
    SlotNode *node = sentinel->next;
    while (node != sentinel) {
        SlotNode *next = node->next;
        node->prev->next = next;
        next->prev = node->prev;
        OPERATOR_DELETE(node);
        count88 -= 1;
        node = next;
    }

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
    SlotNode *sentinel = static_cast<SlotNode *>(listSentinel84);
    SlotNode *last = sentinel->prev;
    SlotNode *node = static_cast<SlotNode *>(OPERATOR_NEW(sizeof(SlotNode)));
    node->next = sentinel;
    node->prev = last;
    sentinel->prev = node;
    last->next = node;
    node->slot = slot;
    count88 += 1;
}

/* 0x4B8B10 (thiscall, ret 4): every node that holds the word is unlinked and freed; the others stay in place */
void CPlayerGameData::RemoveSlot(uint16_t slot)
{
    SlotNode *sentinel = static_cast<SlotNode *>(listSentinel84);
    SlotNode *node = sentinel->next;
    while (node != sentinel) {
        SlotNode *next = node->next;
        if (node->slot == slot) {
            node->prev->next = next;
            next->prev = node->prev;
            OPERATOR_DELETE(node);
            count88 -= 1;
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

/* 0x4B89B0 (slot 0) */
void CC_STDCALL S4R_CPlayerGameData_Load(game::CPlayerGameData *self, void *stream)
{
    self->Load(stream);
}

/* 0x4B89F0 (slot 1) */
void CC_STDCALL S4R_CPlayerGameData_Save(game::CPlayerGameData *self, void *stream)
{
    self->Save(stream);
}

/* 0x4B8A30 (thiscall, ret 4) */
void CC_THISCALL S4R_CPlayerGameData_ResetSlotList(game::CPlayerGameData *self, int player)
{
    self->ResetSlotList(player);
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
