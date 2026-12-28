/**
 * @file CAISectorAI.cpp
 * @brief CAISectorAI (namespace game::ai): vtable 0x5F7060; Load, Save, slots 0, 2, 3, 4 and 10 rebuilt, and ResolvePosition (0x510740).
 * @details
 *   Load (slot 5, 0x5101D0) and Save (slot 6, 0x510270), both stdcall (object, stream), ret 8.
 *   Load: tag 0xA5920000, a check (1, 1; not used), tag 0xA5920002, the sub-object at +0x08 (vt slot 0), a count from a check (0, 15),
 *   each of the fifteen items loaded (vt slot 0) when its dword is not negative, the sub-object at +0x5C (vt slot 0), a check (0x20, 0x20;
 *   not used), 0x20 bytes at +0xE8, tag 0xA5920001.
 *   Save: the same, with the dword 1, the count 15, each item's dword max(+0x0C, 0) and save (vt slot 1), or -1 for a null item.
 *   Slot 0 (0x510410, the deleting helper, stdcall with one pointer argument, ret 4): calls the argument's vtable slot 4 with flag 1 when it
 *   is not null.
 *   Slot 2 (0x5104C0, thiscall): writes 0 and 0x20 through its last argument.
 *   Slot 3 (0x5104E0, thiscall): returns 0.
 *   Slot 4 (ScalarDtor, 0x5101B0, thiscall): runs the base body 0x5104F0, then frees the object when bit 0 is set.
 *   Slot 10 (0x5104B0, thiscall, ret 4): the stub `xor al, al; ret 4`, which returns false and does not read its argument.
 *   Slots 1 and 7 to 9 are the pure-virtual stub 0x5B037A and stay original.
 */

/*
 * CAISectorAI.cpp - the AI of one sector (CAISectorAI.hpp). Rebuilt: Load and Save. The stream is called through its vtable
 * as stdcall with the stream first:
 *   vtable +0x00  read bytes (stream, pointer, size)
 *   vtable +0x04  check a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x08  read a dword (stream)
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x10  write bytes (stream, pointer, size)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * The embedded sub-objects and the items are called through their own vtables: the sub-object at +0x08 with its own address
 * only (slot 0 for Load, slot 1 for Save), the item and the sub-object at +0x5C with the stream (slot 0 for Load, slot 1 for
 * Save).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AIMapCells.hpp"

using game::ai::sectors::CAISectorAI;

namespace {

const uint32_t kTagBegin = 0xA5920000;
const uint32_t kTagVersion2 = 0xA5920002;
const uint32_t kTagEnd = 0xA5920001;
const uint32_t kItemCount = 0xF;

typedef void (CC_STDCALL *ObjectFn)(void *object);
typedef void (CC_STDCALL *PartStreamFn)(void *part, io::stream::CMemStream *stream);

/* the vtable entry at byteOffset of obj (obj's first dword is its vtable pointer) */
template <typename Fn>
Fn VtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} /* namespace */

namespace game::ai::sectors {

/* 0x5101D0 (ret 8): slot 5, Load. The tag, a check (1, 1; its result is not used), the tag 2, the sub-object at +0x08 (slot
   0), a check (0, 15) giving the item count; each item reads a dword and, when it is not negative, loads (slot 0). Then the
   sub-object at +0x5C (slot 0 with the stream), a check (0x20, 0x20; not used), the 0x20 bytes of the block, the end tag. */
void CAISectorAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    stream.ReadIndex(1, 1);
    stream.ReadDwordExpect(kTagVersion2);

    void *sub08 = reinterpret_cast<char *>(this) + 0x08;
    VtableSlot<PartStreamFn>(sub08, 0)(sub08, &stream);

    const int32_t count = static_cast<int32_t>(stream.ReadIndex(0, kItemCount));
    for (int32_t i = 0; i < count; ++i) {
        if (static_cast<int32_t>(stream.ReadDword()) >= 0) {
            void *item = this->items[i];
            VtableSlot<PartStreamFn>(item, 0)(item, &stream);
        }
    }

    void *sub5C = reinterpret_cast<char *>(this) + 0x5C;
    VtableSlot<PartStreamFn>(sub5C, 0)(sub5C, &stream);

    stream.ReadIndex(0x20, 0x20);
    stream.Read(&this->word0E8, 0x20);
    stream.ReadDwordExpect(kTagEnd);
}

/* 0x510270 (ret 8): slot 6, Save. The tag, the dword 1, the tag 2, the sub-object at +0x08 (slot 1), the dword 15, then
   for each of the fifteen items: the dword max(field +0x0C, 0) and the item's save (slot 1), or the dword -1 for a null item;
   then the sub-object at +0x5C (slot 1 with the stream), the dword 0x20, the 0x20 bytes of the block, the end tag. */
void CAISectorAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 1;
    stream.WriteTag(kTagVersion2);

    void *sub08 = reinterpret_cast<char *>(this) + 0x08;
    VtableSlot<PartStreamFn>(sub08, 4)(sub08, &stream);

    stream << kItemCount;
    for (uint32_t i = 0; i < kItemCount; ++i) {
        void *item = this->items[i];
        if (item != nullptr) {
            const int32_t field = this->items[i]->childCount;
            stream << (field < 0 ? 0u : static_cast<uint32_t>(field));
            VtableSlot<PartStreamFn>(item, 4)(item, &stream);
        } else {
            stream << 0xFFFFFFFFu;
        }
    }

    void *sub5C = reinterpret_cast<char *>(this) + 0x5C;
    VtableSlot<PartStreamFn>(sub5C, 4)(sub5C, &stream);

    stream << 0x20;
    stream.WriteBytes(&this->word0E8, 0x20);
    stream.WriteTag(kTagEnd);
}

/* 0x5104C0 (ret 0x14): slot 2. Writes the pair 0 and 0x20 through the last argument (the arguments before it are not read). */
void CAISectorAI::Slot2(uint32_t unusedArg1, uint32_t unusedArg2, uint32_t unusedArg3, uint32_t unusedArg4, uint32_t *out)
{
    (void)unusedArg1;
    (void)unusedArg2;
    (void)unusedArg3;
    (void)unusedArg4;
    out[0] = 0;
    out[1] = 0x20;
}

} /* namespace game::ai::sectors */

/* 0x5104E0 (ret 0xC): slot 3. Returns 0; the arguments are not read. */
namespace game::ai::sectors {

/* 0x5104F0 (thiscall, no arguments; ret 0): the base body (see the header). The group's destructor body (0x514CC0) runs before
   the free of the event queue's block, as the listing does. */
void CAISectorAI::DtorBody()
{
    vptr = EXE_ADDRESS(0x005F7060);
    group.DtorBody();
    game_delete(events.items.first);
    events.items.first = nullptr;
    events.items.last = nullptr;
    events.items.end = nullptr;
}

/* 0x5101B0 (slot 4, ret 4): scalar deleting destructor. Runs the base body 0x5104F0, then frees the object when bit 0 is set */
CAISectorAI *CAISectorAI::ScalarDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x510410 (slot 0, ret 4): the deleting helper. If the pointer argument is not null, calls its vtable slot 4 with flag 1 */
/* 0x510460 (thiscall, two stack arguments; ret 8): see the header */
void CAISectorAI::NotifyItem(uint32_t id, uint32_t value)
{
    /* the original (0x510460) tests and indexes by the second argument (the kind nibble) and passes the first (the id)
       to AddCandidate (0x514870) with 0: items[value]->AddCandidate(id, 0). Checked on the disassembly. */
    if (value == 0) {
        return;
    }
    /* items is at +0x20; the original reads items[value] with no bound check */
    uint8_t *base = reinterpret_cast<uint8_t *>(this);
    taskforce::CAITaskForce *item = reinterpret_cast<taskforce::CAITaskForce **>(base + 0x20)[value];
    if (item == nullptr) {
        return;
    }
    item->AddCandidate(id, 0);
}

/* 0x510440 (thiscall, one stack argument; ret 4): see the header */
void CAISectorAI::NotifyItemOfKind(uint32_t id)
{
    NotifyItem(id, ObjectKindNibble(id));
}

void CAISectorAI::Slot0(void *p)
{
    if (p)
        reinterpret_cast<void(CC_THISCALL *)(void *, int32_t)>(VFUNC(p, 4))(p, 1);
}

uint32_t CAISectorAI::Slot3(uint32_t a, uint32_t b, uint32_t c)
{
    (void)a;
    (void)b;
    (void)c;
    return 0;
}

} /* namespace game::ai::sectors */

/* 0x5101D0: thunk to CAISectorAI::Load */
void CC_STDCALL S4R_CAISectorAI_Load(CAISectorAI *self, io::stream::CMemStream *stream)
{
    self->Load(*stream);
}

/* 0x510270: thunk to CAISectorAI::Save */
void CC_STDCALL S4R_CAISectorAI_Save(CAISectorAI *self, io::stream::CMemStream *stream)
{
    self->Save(*stream);
}

/* 0x5104B0 (slot 10): the stub returns false (xor al, al; ret 4); the argument is not read */
bool CAISectorAI::Slot10(uint32_t a)
{
    (void)a;
    return false;
}

/* 0x510480 (thiscall, no arguments; ret 0): see CAISectorAI.hpp. events.Pop(1) (0x509DD0) gives the item at the head or null.
   Each item is passed to vtable slot 10 of this (thiscall, one argument); the next pop follows, until null. */
void CAISectorAI::DrainEvents()
{
    void *item = events.Pop(1);
    while (item != nullptr) {
        ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 10))(this, item);
        item = events.Pop(1);
    }
}

/* 0x510710 (thiscall, one stack argument: the list index; ret 4): see CAISectorAI.hpp. The next link is read before the deletion, so the
   walk continues from the saved link after vtable slot 3 frees the node. */
void CAISectorAI::ReleaseEmptyTaskForces(uint32_t listIndex)
{
    taskforce::CAITaskForce *node = group.lists[listIndex];
    while (node != nullptr) {
        taskforce::CAITaskForce *const next = node->listNext;
        if (node->childCount == 0)
            node->CallDelete();
        node = next;
    }
}

/* 0x510740 (thiscall, no arguments; ret 0): ResolvePosition. The record low word of the sector's cell is stored as sectorNumber
   first; when it is not 0 the function ends. Else the start cell (startY * stride + startX, the stride is the global at 0x7D8948)
   is tested with its flag bit 0 (0x508160). Flag clear: the position is the start and cell and sectorNumber follow from the start.
   Flag set: posX and posY are set to the start, 0x509370 (cdecl, two pointers to posX and posY) moves them to the nearest unflagged
   cell, and cell = posY * stride + posX with its record low word as sectorNumber. The stores of the listing are in that order. */
void CAISectorAI::ResolvePosition()
{
    sectorNumber = S4R_AIMapCell_RecordLow(cell);
    if (sectorNumber != 0) {
        return;
    }

    const uint32_t stride = static_cast<uint32_t>(game::map::CellStride());
    const uint32_t startCell = startY * stride + startX;
    if (S4R_AIMapCell_FlagBit0(startCell) == 0) {
        posX = startX;
        posY = startY;
        cell = startCell;
        sectorNumber = S4R_AIMapCell_RecordLow(startCell);
        return;
    }

    posX = startX;
    posY = startY;
    S4R_AIMapCell_FindUnflaggedOffset_509370(reinterpret_cast<int32_t *>(&posX), reinterpret_cast<int32_t *>(&posY));
    cell = posY * stride + posX;
    sectorNumber = S4R_AIMapCell_RecordLow(cell);
}

/* 0x5104B0: thunk to CAISectorAI::Slot10 */
void CC_THISCALL S4R_CAISectorAI_NotifyItem(game::ai::sectors::CAISectorAI *self, uint32_t id, uint32_t value)
{
    self->NotifyItem(id, value);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CAISectorAI_NotifyItemOfKind(game::ai::sectors::CAISectorAI *self, uint32_t id)
{
    self->NotifyItemOfKind(id);
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CAISectorAI_Slot10(CAISectorAI *self, uint32_t a)
{
    return self->Slot10(a);
}

/* 0x510480: thunk to CAISectorAI::DrainEvents (thiscall, ret 0) */
void CC_THISCALL S4R_CAISectorAI_DrainEvents(CAISectorAI *self)
{
    self->DrainEvents();
    S4R_NO_TAIL_JUMP();
}

/* 0x510710: thunk to CAISectorAI::ReleaseEmptyTaskForces (thiscall, one stack argument; ret 4) */
void CC_THISCALL S4R_CAISectorAI_ReleaseEmptyTaskForces(CAISectorAI *self, uint32_t listIndex)
{
    self->ReleaseEmptyTaskForces(listIndex);
    S4R_NO_TAIL_JUMP();
}

/* 0x5104C0: thunk to CAISectorAI::Slot2 */
void CC_THISCALL S4R_CAISectorAI_Slot2(CAISectorAI *self, uint32_t unusedArg1, uint32_t unusedArg2, uint32_t unusedArg3, uint32_t unusedArg4, uint32_t *out)
{
    self->Slot2(unusedArg1, unusedArg2, unusedArg3, unusedArg4, out);
}

/* 0x5104E0: thunk to CAISectorAI::Slot3 */
uint32_t CC_THISCALL S4R_CAISectorAI_Slot3(CAISectorAI *self, uint32_t a, uint32_t b, uint32_t c)
{
    return self->Slot3(a, b, c);
}

/* 0x510410: thunk to CAISectorAI::Slot0 */
void CC_STDCALL S4R_CAISectorAI_Slot0(void *p)
{
    CAISectorAI::Slot0(p);
    S4R_NO_TAIL_JUMP();
}

/* 0x5101B0: thunk to CAISectorAI::ScalarDtor */
CAISectorAI * CC_THISCALL S4R_CAISectorAI_ScalarDtor(CAISectorAI *self, uint32_t flags)
{
    return self->ScalarDtor(flags);
}

/* 0x510740: thunk to CAISectorAI::ResolvePosition (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAISectorAI_ResolvePosition(CAISectorAI *self)
{
    self->ResolvePosition();
    S4R_NO_TAIL_JUMP();
}

namespace game::ai::sectors {

/* 0x510130: the base constructor (thiscall, one stack argument; ret 4; returns this) */
CAISectorAI *CAISectorAI::Construct(uint8_t *secondary)
{
    vptr = EXE_ADDRESS(0x005F7090u);
    player = secondary;
    events.Construct();
    group.Construct(PlayerIndex());
    vptr = EXE_ADDRESS(0x005F7060u);
    for (taskforce::CAITaskForce *&item : items)
        item = nullptr;
    word0E8 = 0;
    startX = 0;
    startY = 0;
    keyObjectId = 0;
    posX = 0;
    posY = 0;
    cell = 0;
    sectorNumber = 0;
    return this;
}

} /* namespace game::ai::sectors */

/* 0x510130: thunk to CAISectorAI::Construct (thiscall, one stack argument; ret 4; returns this) */
CAISectorAI *CC_THISCALL S4R_CAISectorAI_Construct(CAISectorAI *self, uint8_t *secondary)
{
    CAISectorAI *const result = self->Construct(secondary);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5104F0: thunk to CAISectorAI::DtorBody (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAISectorAI_DtorBody(CAISectorAI *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}
