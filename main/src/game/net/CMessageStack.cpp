/**
 * @file CMessageStack.cpp
 * @brief CMessageStack, CMessageStacks
 * @details
 *   `src/game/net/CMessageStack.cpp`, `src/game/net/CMessageStacks.cpp`
 *   the scalar deleting destructors and destructor bodies: 0x57D4F0 and 0x57D510; 0x57DD60 and 0x57DD80. Read in full.
 *
 *   CMessageStack (CMessageStack.hpp)
 */

/* CMessageStack.cpp - CMessageStack (CMessageStack.hpp) */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CMessageStack.hpp"
#include "game/net/SMsgNode.hpp"
using game::net::CMessageStack;
using game::net::SMsgNode;

/* 0x57D4B0 (thiscall, no argument; plain ret; returns this). Byte +4 is the top byte of this: the original pushes ecx and reads
 * byte 3 of that stack slot, so it is not a parameter. The sentinel is allocated (operator new 0x28, cdecl) and points to itself;
 * the vtable is stored last. The original's new is not checked for null. */
CMessageStack *CMessageStack::Construct()
{
    topByte04 = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    SMsgNode *const sentinel = static_cast<SMsgNode *>(game_new(0x28));
    sentinel->next = sentinel;
    sentinel->prev = sentinel;
    head           = sentinel;
    count          = 0;
    flag           = 0;
    stamp18        = 0;
    state          = -1;
    vtable         = VTBL_CMessageStack;
    return this;
}

/* 0x57D580 (thiscall, one stack argument: the event; ret 4; returns eax = timeGetTime()). The new node's next is the head (the node
 * itself when there is no head), its prev is the old tail (the node itself when there is none); head->prev = node; the old tail's
 * next = node. The event is copied to node + 8 (0x57C0B0, cdecl: dst, src), count goes up, and the stamp is the time. The tail is
 * read before the allocation, as the original does. */
uint32_t CMessageStack::Append(engine::CEvn_Logic *ev)
{
    SMsgNode *const headNode = head;
    SMsgNode *const tail     = headNode->prev;
    SMsgNode *const node     = static_cast<SMsgNode *>(game_new(0x28));
    node->next               = headNode ? headNode : node;
    node->prev               = tail ? tail : node;
    headNode->prev           = node;
    node->prev->next         = node;
    /* 0x57C0B0 (cdecl, dst then src): the whole event goes to the node's payload at +8 */
    engine::CEvn_Logic::CopyTo(reinterpret_cast<uint8_t *>(node) + 8, ev);
    count++;
    const uint32_t now = ((uint32_t(CC_STDCALL *)(void))IAT_PTR(0x005C194C))();
    stamp18            = now;
    return now;
}

/* 0x57D790 (thiscall, no argument; plain ret; returns al): the state is the expected count. -1 gives false at once. When the count
 * is above the state, the trace "MsgStacks.cpp: Message stack is: %d expected: %d!" gets (count, state) through S4R_Trace (0x4F69B0).
 * The result is state == count; the state is read again after the trace, the count is the one read before it. */
bool CMessageStack::CountMatchesState()
{
    if (state == -1)
        return false;
    const int32_t n = count;
    if (n > state)
        S4R_Trace(reinterpret_cast<const char *>(0x00664A60u), n, state);
    return state == n;
}

/* 0x57D7E0 (thiscall, one stack argument: the byte; ret 4; returns al): walks the list from the first node to the sentinel (the head);
 * the node's payload is the event at +8, whose handled byte is at +0x1C of the node. True at the first node that has the byte. */
bool CMessageStack::HasHandled(uint8_t handled)
{
    SMsgNode *const sentinel = head;
    for (SMsgNode *node = sentinel->next; node != sentinel; node = node->next) {
        const engine::CEvn_Logic *ev = reinterpret_cast<const engine::CEvn_Logic *>(reinterpret_cast<const uint8_t *>(node) + 8);
        if (ev->handled == handled)
            return true;
    }
    return false;
}

/* 0x57D720: take every node out of the list, release its object (slot 2) and delete the node */
void CMessageStack::Clear()
{
    if (count == 0)
        return;
    do {
        SMsgNode *node = head->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        ((void (CC_THISCALL *)(void *, int))node->object[2])(&node->object, 0);
        operator delete(node);
        count--;
    } while (count != 0);
}

/* 0x57D510 (thiscall, ret 0): the destructor body. The vtable is stored first; then the nodes are taken out one after
   another (the next one is read before the unlink), each payload is destroyed with its slot 2 (flag 0) and the node is
   deleted; the count goes down with each node; the head (the sentinel) is deleted last and the head and count are
   zeroed. The original's test for a null object is not kept: the vtable store before it would fault on null. */
void CMessageStack::DestructBody()
{
    vtable = VTBL_CMessageStack;
    SMsgNode *sentinel = head;
    SMsgNode *node     = sentinel->next;
    while (node != sentinel) {
        SMsgNode *next = node->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        ((void (CC_THISCALL *)(void *, int))node->object[2])(&node->object, 0);
        game_delete(node);
        count--;
        node = next;
    }
    game_delete(sentinel);
    head  = NULL;
    count = 0;
}

/* 0x57D4F0 (thiscall, ret 4): the scalar deleting destructor; bit 0 of the flags deletes the object; returns this */
CMessageStack *CMessageStack::ScalarDeleting(uint32_t flags)
{
    DestructBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

CMessageStack *CC_THISCALL S4R_CMessageStack_Construct(CMessageStack *self)
{
    CMessageStack *const r = self->Construct();
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_THISCALL S4R_CMessageStack_Append(CMessageStack *self, engine::CEvn_Logic *ev)
{
    const uint32_t r = self->Append(ev);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CMessageStack_CountMatchesState(CMessageStack *self)
{
    const bool r = self->CountMatchesState();
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CMessageStack_HasHandled(CMessageStack *self, uint32_t handled)
{
    const bool r = self->HasHandled(static_cast<uint8_t>(handled));
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_CDECL S4R_CEvn_Logic_CopyTo(void *dst, const void *src)
{
    void *const r = engine::CEvn_Logic::CopyTo(dst, src);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CMessageStack_Clear(CMessageStack *self) { self->Clear(); }
CMessageStack *CC_THISCALL S4R_CMessageStack_ScalarDeleting(CMessageStack *self, uint32_t flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CMessageStack_DestructBody(CMessageStack *self) { self->DestructBody(); }

/* 0x57D5E0 (thiscall, one stack argument: out; ret 4; returns out). The first node's event (node + 8) is copied into a local event
 * (+4 to +0x13, the bytes +0x14..+0x17, +0x18, +0x1C, +0x1E and +0x1F; the vtable 0x603F70), then the node is unlinked, its event
 * gets slot 2 with flag 0, the node is deleted and the count goes down. out is copy-constructed from the local (the imported
 * CEvn_Event copy constructor), then gets +0x18, +0x1C, +0x1E, +0x1F and the vtable 0x603F70. The iterator step 0x57DAF0 of the
 * list is inline here. The EH frame (cleanup of the local) is not reproduced. */
engine::CEvn_Logic *CMessageStack::PopFront(engine::CEvn_Logic *out)
{
    SMsgNode *const      node    = head->next;
    uint8_t *const       payload = reinterpret_cast<uint8_t *>(&node->object);
    alignas(4) uint8_t   local[0x20];
    __builtin_memcpy(local + 0x04, payload + 0x04, 0x14);
    __builtin_memcpy(local + 0x18, payload + 0x18, 4);
    __builtin_memcpy(local + 0x1C, payload + 0x1C, 2);
    local[0x1E] = payload[0x1E];
    local[0x1F] = payload[0x1F];
    *reinterpret_cast<uint32_t *>(local) = 0x00603F70u;

    node->prev->next = node->next;
    node->next->prev = node->prev;
    ((void(CC_THISCALL *)(void *, uint32_t))VFUNC(payload, 2))(payload, 0);
    game_delete(node);
    --count;

    /* ??0CEvn_Event@@QAE@ABV0@@Z (EventEngine.dll) */
    ((void(CC_THISCALL *)(void *, const void *))IAT_PTR(0x005C1090))(out, local);
    uint8_t *const d = reinterpret_cast<uint8_t *>(out);
    __builtin_memcpy(d + 0x18, local + 0x18, 4);
    __builtin_memcpy(d + 0x1C, local + 0x1C, 2);
    d[0x1E] = local[0x1E];
    d[0x1F] = local[0x1F];
    *reinterpret_cast<uint32_t *>(d) = 0x00603F70u;
    return out;
}

engine::CEvn_Logic *CC_THISCALL S4R_CMessageStack_PopFront(CMessageStack *self, engine::CEvn_Logic *out)
{
    engine::CEvn_Logic *const r = self->PopFront(out);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57D770 (thiscall, one stack argument: the state; ret 4; returns eax = timeGetTime()). The name is a guess from the field
 * it sets: state (+0x10) gets the argument, the stamp (+0x18) gets the time. The timeGetTime import is 0x5C194C. */
uint32_t CMessageStack::SetState(int32_t value)
{
    state   = value;
    stamp18 = ((uint32_t(CC_STDCALL *)(void))IAT_PTR(0x005C194C))();
    return stamp18;
}

uint32_t CC_THISCALL S4R_CMessageStack_SetState(CMessageStack *self, int32_t value)
{
    const uint32_t result = self->SetState(value);
    S4R_NO_TAIL_JUMP();
    return result;
}
