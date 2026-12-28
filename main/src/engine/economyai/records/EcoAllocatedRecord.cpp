/*
 * EcoAllocatedRecord.cpp - the constructor and the destructor of EcoAllocatedRecord (vtable 0x198162D8). The thunks at the
 * bottom keep the original calling convention and ret N.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine {
namespace economyai {

namespace {

/* the vtable this record has once its destructor body has run (0x19813ED0: mov [ecx], 0x198162D8) */
constexpr uint32_t kAllocatedRecordVtable = 0x198162D8u;

/* base destructor of the owned block (0x19802C20: jmp 0x19802E40, a thiscall without arguments that returns nothing) */
using OwnedBlockBaseDestructorFn = void(CC_THISCALL *)(void *);

/* base constructor of the owned block (0x19802C10: thiscall without arguments; zeroes its first three dwords; eax = this) */
using OwnedBlockBaseConstructorFn = void *(CC_THISCALL *)(void *);

/* size of the owned block (0x19813E40: push 0xC before operator new) */
constexpr uint32_t kOwnedBlockSize = 0x0C;

/* vtable slot 2 of an item (thiscall, no arguments): the score, left in st0 as a float or double (read as extended here) */
using ItemScoreFn = long double(CC_THISCALL *)(void *self);

/* vtable slot 0 of an item: the scalar deleting destructor (thiscall, one argument: flags; ret 4) */
using ItemDeletingDestructorFn = void(CC_THISCALL *)(void *self, uint32_t flags);

/* the address stored at vtable slot index of the object (the vptr is the first dword of the object) */
void *VirtualSlot(const void *object, uintptr_t slotIndex)
{
    void *const vtable = *static_cast<void *const *>(object);
    return static_cast<void *const *>(vtable)[slotIndex];
}

/* the score of an item: slot 2 of its vtable, truncated toward zero (the _ftol of the listing) */
int32_t ScoreOfItem(EcoListNode *item)
{
    return static_cast<int32_t>(((ItemScoreFn)VirtualSlot(item, 2))(item));
}

/* destroys an item with its deleting destructor (slot 0, flags 1); a null item is left alone (the listing tests it) */
void DestroyItem(EcoListNode *item)
{
    if (item != nullptr)
        ((ItemDeletingDestructorFn)VirtualSlot(item, 0))(item, 1u);
}

} /* namespace */

/* 0x19813E40 (thiscall, ret 4):
 *   push esi; mov esi, ecx; [esi] = 0x198162D8; block = operator new(0xC); if block != null, eax = base ctor 0x19802C10(block)
 *   (returns block); [esi+4] = eax; [esi+8] = 0; [esi+0xC] = argument; [esi+0x10] = 0; mov eax, esi; ret 4
 * The exception frame that the original sets up around the allocation is not reproduced (cleanup only). */
EcoAllocatedRecord *EcoAllocatedRecord::Construct(uint32_t value)
{
    vtable = kAllocatedRecordVtable;
    void *block = EconomyNew(kOwnedBlockSize);
    if (block != nullptr)
        block = reinterpret_cast<OwnedBlockBaseConstructorFn>(static_cast<uintptr_t>(0x19802C10u))(block);
    ownedBlock = block;
    zeroedFieldA = 0;
    storedValue = value;
    zeroedFieldB = 0;
    return this;
}

/* 0x19813ED0 (thiscall, ret 0):
 *   esi = [ecx+4]; [ecx] = 0x198162D8; if esi != 0 { ecx = esi; call 0x19802C20; push esi; call operator delete; }
 * The stored vtable and the owned block are read in that order; nothing reads eax afterwards. */
void EcoAllocatedRecord::DestructBody()
{
    void *block = ownedBlock;
    vtable = kAllocatedRecordVtable;
    if (block != nullptr) {
        reinterpret_cast<OwnedBlockBaseDestructorFn>(static_cast<uintptr_t>(0x19802C20u))(block);
        EconomyDelete(block);
    }
}

/* 0x19813EB0 (thiscall, ret 4):
 *   push esi; mov esi, ecx; call 0x19813ED0; if (flags & 1) { push esi; call operator delete; } mov eax, esi; ret 4 */
EcoAllocatedRecord *EcoAllocatedRecord::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19813E40 thunk: Construct (thiscall, one stack argument; ret 4; eax = this) */
EcoAllocatedRecord *CC_THISCALL S4R_EcoAllocatedRecord_Construct(EcoAllocatedRecord *self, uint32_t value)
{
    EcoAllocatedRecord *result = self->Construct(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19813ED0 thunk: DestructBody (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_EcoAllocatedRecord_DestructBody(EcoAllocatedRecord *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x19813FF0 (thiscall, one argument: index; ret 4; eax = node):
 *   eax = [ecx+4] (the list); eax = [eax] (head); ecx = 0;
 *   while (eax != 0 && ecx != index) { eax = [eax+4]; ecx++; } return eax */
EcoListNode *EcoAllocatedRecord::NodeAtPosition(int32_t index) const
{
    EcoNodeList *list = reinterpret_cast<EcoNodeList *>(ownedBlock);
    EcoListNode *node = list->First();
    int32_t position = 0;
    while (node != nullptr && position != index) {
        node = node->next;
        ++position;
    }
    return node;
}

/* 0x19813EF0 (thiscall, one argument: item; ret 4; al = result). Follows the listing; the names are the ones of the members.
 *   itemScore = score(item); if (itemScore < cutoff (+0x10)) { destroy item; return false; }
 *   position = 1; capacity = +0x0C; walk from the head: for each node, if (!inserted && score(node) < itemScore) insert item
 *   before it; then if (position > capacity) { cutoff = score(node) (the last one visited); if (inserted) return true;
 *   destroy item; return false; } position++; until the end. Not inserted: append at the end (previous node or head),
 *   count++, inserted = true. Finally, if (count <= capacity) +0x08 = count; return inserted. */
bool EcoAllocatedRecord::InsertByScore(EcoListNode *item)
{
    EcoNodeList *list = reinterpret_cast<EcoNodeList *>(ownedBlock);
    const int32_t itemScore = ScoreOfItem(item);
    if (itemScore < static_cast<int32_t>(zeroedFieldB)) {
        DestroyItem(item);
        return false;
    }

    const int32_t capacity = static_cast<int32_t>(storedValue);
    bool inserted = false;
    EcoListNode *previous = nullptr;
    EcoListNode *node = list->First();
    int32_t position = 1;
    int32_t nodeScore = 0;
    while (node != nullptr) {
        nodeScore = ScoreOfItem(node);
        if (!inserted && nodeScore < itemScore) {
            item->next = node;
            if (node == list->First())
                list->First() = item;
            else
                previous->next = item;
            list->count++;
            inserted = true;
        }
        previous = node;
        node = node->next;
        if (position > capacity) {
            zeroedFieldB = static_cast<uint32_t>(nodeScore);
            if (inserted)
                return true;
            DestroyItem(item);
            return false;
        }
        ++position;
    }

    if (!inserted) {
        if (list->First() == nullptr)
            list->First() = item;
        else
            previous->next = item;
        list->count++;
        inserted = true;
    }

    const int32_t count = list->count;
    if (count <= capacity)
        zeroedFieldA = static_cast<uint32_t>(count);
    return inserted;
}

/* 0x19813FF0 thunk: NodeAtPosition (thiscall, one stack argument; ret 4; eax = node) */
EcoListNode *CC_THISCALL S4R_EcoAllocatedRecord_NodeAtPosition(EcoAllocatedRecord *self, int32_t index)
{
    EcoListNode *result = self->NodeAtPosition(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19813EF0 thunk: InsertByScore (thiscall, one stack argument; ret 4; al = result) */
bool CC_THISCALL S4R_EcoAllocatedRecord_InsertByScore(EcoAllocatedRecord *self, EcoListNode *item)
{
    const bool result = self->InsertByScore(item);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19813EB0 thunk: DeletingDestructor (thiscall, one stack argument; ret 4; eax = this) */
EcoAllocatedRecord *CC_THISCALL S4R_EcoAllocatedRecord_DeletingDestructor(EcoAllocatedRecord *self, uint32_t flags)
{
    EcoAllocatedRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
