/**
 * @file CClientList.cpp
 * @brief CClientList
 * @details
 *   CClientList (CClientList.hpp)
 */

/* CClientList.cpp - CClientList (CClientList.hpp) */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/net/CClientList.hpp"
using game::net::CClientList;
using game::net::CClient;

/* 0x5732F0 (ret 4): remove the client with this address: the following ones move down (all but the vtable
   and the padding after +4), the last one is destroyed (virtual destructor without delete) */
bool CClientList::Remove(unsigned addr)
{
    if (!first)
        return false;
    unsigned n = (unsigned)(last - first);
    unsigned i = 0;
    for (; i < n; i++)
        if (first[i].MatchesAddress(addr))
            break;
    if (i >= n)
        return false;
    for (CClient *c = &first[i]; c + 1 != last; c++) {
        c->b04     = c[1].b04;
        c->address = c[1].address;
        c->f0c     = c[1].f0c;
        c->f10     = c[1].f10;
        c->f14     = c[1].f14;
        c->f18     = c[1].f18;
        c->f1c     = c[1].f1c;
    }
    CClient *dead = last - 1;
    ((void (CC_THISCALL *)(void *, int))dead->vtable[0])(dead, 0);
    last--;
    return true;
}

bool CC_THISCALL S4R_CClientList_Remove(CClientList *self, unsigned addr) { return self->Remove(addr); }

/* the field copy of Remove and of the range moves: the byte at +4 and the dwords +8..+0x1C; the vptr is not copied */
static void CopyClientFields(CClient *dst, const CClient *src)
{
    dst->b04     = src->b04;
    dst->address = src->address;
    dst->f0c     = src->f0c;
    dst->f10     = src->f10;
    dst->f14     = src->f14;
    dst->f18     = src->f18;
    dst->f1c     = src->f1c;
}

/* 0x5733B0 (thiscall; ret 4; returns al): the client at index is removed as in Remove. The original's bounds test (index
   against count - 1, unsigned) lets an empty list through and walks off its null array; here an empty list gives false. */
bool CClientList::EraseAt(unsigned index)
{
    unsigned count = first ? (unsigned)(last - first) : 0u;
    if (index >= count)
        return false;
    for (CClient *c = first + index; c + 1 != last; c++)
        CopyClientFields(c, c + 1);
    CClient *dead = last - 1;
    ((void (CC_THISCALL *)(void *, int))dead->vtable[0])(dead, 0);
    last--;
    return true;
}

bool CC_THISCALL S4R_CClientList_EraseAt(CClientList *self, unsigned index)
{
    bool result = self->EraseAt(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x573490 (stdcall; ret 8; no result): the slot 0 of each client from first up to last, with flag 0 */
void CClientList::DestroyRange(CClient *first, CClient *last)
{
    for (CClient *c = first; c != last; c++)
        ((void (CC_THISCALL *)(void *, int))c->vtable[0])(c, 0);
}

void CC_STDCALL S4R_CClientList_DestroyRange(CClient *first, CClient *last)
{
    CClientList::DestroyRange(first, last);
    S4R_NO_TAIL_JUMP();
}

/* 0x5734C0 (stdcall; ret 0xC; returns the end of the destination): copy-constructs each client of [first, last) into dst
   through the SEH-framed helper 0x5735D0 (cdecl: dst, src; S4R_CClientList_CopyOne) */
CClient *CClientList::CopyConstructRange(const CClient *first, const CClient *last, CClient *dst)
{
    for (const CClient *src = first; src != last; src++, dst++)
        S4R_CClientList_CopyOne(dst, src);
    return dst;
}

/* 0x5735D0 (cdecl: dst, src; ret 0; no result): copy-constructs src into dst when dst is not null. The listing wraps this in an SEH
   frame whose handler only runs on unwinding; the normal path is ported here, the frame is not. */
void CC_CDECL S4R_CClientList_CopyOne(CClient *dst, const CClient *src)
{
    if (dst)
        dst->CopyConstruct(src);
    S4R_NO_TAIL_JUMP();
}

/* 0x572E20 (thiscall, no arguments; ret 0; returns this): see the header. */
CClientList *CClientList::Construct()
{
    pad4[0] = static_cast<char>(reinterpret_cast<uintptr_t>(this) >> 24);
    first        = NULL;
    last         = NULL;
    capacityEnd  = NULL;
    vtable       = reinterpret_cast<void **>(static_cast<uintptr_t>(EXE_ADDRESS(0x00603C74u)));
    return this;
}

CClientList *CC_THISCALL S4R_CClientList_Construct(CClientList *self)
{
    CClientList *const r = self->Construct();
    S4R_NO_TAIL_JUMP();
    return r;
}

CClient *CC_STDCALL S4R_CClientList_CopyConstructRange(const CClient *first, const CClient *last, CClient *dst)
{
    CClient *result = CClientList::CopyConstructRange(first, last, dst);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x573500 (stdcall; ret 0xC; no result): copy-constructs count clients from src into dst, one after the other (the helper
   0x5735D0 again, cdecl: dst, src). A count of 0 calls nothing. */
void CClientList::FillConstructRange(CClient *dst, unsigned count, const CClient *src)
{
    for (unsigned i = 0; i < count; i++, dst++)
        S4R_CClientList_CopyOne(dst, src);
}

void CC_STDCALL S4R_CClientList_FillConstructRange(CClient *dst, unsigned count, const CClient *src)
{
    CClientList::FillConstructRange(dst, count, src);
    S4R_NO_TAIL_JUMP();
}

/* 0x573530 (cdecl; ret 0; returns the end, eax): the fields of src are assigned to every client of [dst, end) */
CClient *CClientList::AssignFillRange(CClient *dst, CClient *end, const CClient *src)
{
    for (CClient *c = dst; c != end; c++)
        CopyClientFields(c, src);
    return end;
}

CClient *CC_CDECL S4R_CClientList_AssignFillRange(CClient *dst, CClient *end, const CClient *src)
{
    CClient *result = CClientList::AssignFillRange(dst, end, src);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x573580 (cdecl; ret 0; returns eax = the new begin): copies [first, last) backwards so that the copy ends at destEnd.
   The fields are copied from the last client down to the first (the vptr is not copied). */
CClient *CClientList::CopyBackward(const CClient *first, const CClient *last, CClient *destEnd)
{
    CClient *dst = destEnd;
    for (const CClient *src = last; src != first;) {
        --src;
        --dst;
        CopyClientFields(dst, src);
    }
    return dst;
}

CClient *CC_CDECL S4R_CClientList_CopyBackward(const CClient *first, const CClient *last, CClient *destEnd)
{
    CClient *result = CClientList::CopyBackward(first, last, destEnd);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x572E60 (thiscall, no arguments; ret 0): the destructor body. It stores the vtable 0x603C74, runs the slot 0 of each
   client from the first up to the end pointer with flag 0 (the client's destructor, which does not free it), frees the
   array (game_delete, 0x5AFEF6) and clears the three pointers. */
static_assert(sizeof(CClient) == 0x20, "CClient is 0x20 bytes: the destructor loop steps by 0x20 as the original");

void CClientList::DestructBody()
{
    vtable = reinterpret_cast<void **>(static_cast<uintptr_t>(EXE_ADDRESS(0x00603C74u)));
    for (CClient *c = first; c != last; c++)
        ((void (CC_THISCALL *)(void *, int))c->vtable[0])(c, 0);
    game_delete(first);
    first = nullptr;
    last = nullptr;
    capacityEnd = nullptr;
}

/* 0x572E40 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor of the vtable slot 0 */
CClientList *CClientList::ScalarDeleting(uint8_t flags)
{
    DestructBody();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

void CC_THISCALL S4R_CClientList_DestructBody(CClientList *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

CClientList *CC_THISCALL S4R_CClientList_ScalarDeleting(CClientList *self, uint8_t flags)
{
    CClientList *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5732B0 (thiscall, no arguments; ret 0; returns al): true when the flag byte at +4 of every client is set. The list starts
   at first; an empty list (a null first) gives true, as the original does. The name is a guess. */
bool CClientList::AllFlagged() const
{
    if (!first)
        return true;
    for (const CClient *c = first; c != last; c++)
        if (c->b04 == 0)
            return false;
    return true;
}

bool CC_THISCALL S4R_CClientList_AllFlagged(const CClientList *self)
{
    bool result = self->AllFlagged();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x573450 (thiscall, one argument: the index; ret 4; returns eax): the address field (+8) of the client at index. The clients are
   0x20 bytes each; the original reads first[index] without a bounds test. */
unsigned CClientList::AddressAt(unsigned index) const
{
    return first[index].address;
}

unsigned CC_THISCALL S4R_CClientList_AddressAt(const CClientList *self, unsigned index)
{
    const unsigned result = self->AddressAt(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x572EB0 (thiscall, no arguments; ret 0; returns eax): the client count. 0 when the list has no array (first is null);
   else (last - first) >> 5, a signed shift of the byte difference (a client is 0x20 bytes). */
int32_t CClientList::Count() const
{
    if (first == nullptr) {
        return 0;
    }
    const int32_t bytes = static_cast<int32_t>(reinterpret_cast<uintptr_t>(last) - reinterpret_cast<uintptr_t>(first));
    return bytes >> 5;
}

int32_t CC_THISCALL S4R_CClientList_Count(const CClientList *self)
{
    const int32_t result = self->Count();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5730C0 (thiscall, one argument: the address; ret 4; returns al): true when a client has this address. The listing walks
   the clients from first to last (a null first gives false), copy-constructs each one into a local CClient (0x572CE0) and
   compares its address (0x572D80), then destroys the local (0x572D70: the vtable only). The copy has no effect outside its
   frame and nothing in the loop throws, so the unwind action (state 0: the local's destructor) has nothing to free here. */
bool CClientList::ContainsAddress(unsigned addr) const
{
    if (first == nullptr)
        return false;
    for (const CClient *c = first; c != last; c++)
        if (c->address == addr)
            return true;
    return false;
}

bool CC_THISCALL S4R_CClientList_ContainsAddress(const CClientList *self, unsigned addr)
{
    const bool result = self->ContainsAddress(addr);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x573160 (thiscall, one argument: the address; ret 4; returns eax): the index of the first client with this address, or
   -1 when there is none. The same loop and local copy as ContainsAddress (0x5730C0). */
int32_t CClientList::IndexOfAddress(unsigned addr) const
{
    if (first == nullptr)
        return -1;
    int32_t index = 0;
    for (const CClient *c = first; c != last; c++, index++)
        if (c->address == addr)
            return index;
    return -1;
}

int32_t CC_THISCALL S4R_CClientList_IndexOfAddress(const CClientList *self, unsigned addr)
{
    const int32_t result = self->IndexOfAddress(addr);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x573200 (thiscall, two stack arguments: the address and the flag byte; ret 8): the first client with this address gets the
   flag byte at +4. The loop, the local copy and its destructor are the same as in ContainsAddress; nothing is written when no
   client matches. The flag is the byte AllFlagged (0x5732B0) reads. */
void CClientList::SetFlagByAddress(unsigned addr, uint8_t flag)
{
    if (first == nullptr)
        return;
    for (CClient *c = first; c != last; c++) {
        if (c->MatchesAddress(addr)) {
            c->b04 = flag;
            return;
        }
    }
}

void CC_THISCALL S4R_CClientList_SetFlagByAddress(CClientList *self, unsigned addr, uint8_t flag)
{
    self->SetFlagByAddress(addr, flag);
    S4R_NO_TAIL_JUMP();
}
