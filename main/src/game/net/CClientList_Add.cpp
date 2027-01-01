/* CClientList_Add.cpp - CClientList::AddClient (0x572ED0), the append of a client to the session's list */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/net/CClientList.hpp"
using game::net::CClient;
using game::net::CClientList;

/* 0x572ED0 (thiscall, two stack arguments: the address and fieldAt1C, which becomes the client's f1c; ret 8; returns al, which
   is always 0). The four callers of the original (0x577808, 0x577C77, 0x57A488, 0x57A914) do not read the result.
   Nothing is added when a client has the address already. Otherwise a temporary client is built (CClient::Construct) and
   appended as the vector insert at its end does it:
   - in place when the block has a free slot: the temporary is copy-constructed at last, last moves on by one;
   - else a new block of size + max(size, 1) clients: the old clients are copy-constructed across, the temporary goes
     after them, the old clients are destroyed (their slot 0 with flag 0), the old block is freed, and the three pointers
     are set (first = the new block, last = after the new client, capacityEnd = the block's end).
   The temporary's destructor (the vtable only) runs last, on both paths. The original's SEH frame only runs on unwinding
   and is not ported. The tail copies of the original's insert are empty for an append and are left out. */
bool CClientList::AddClient(unsigned addr, unsigned fieldAt1C)
{
    if (ContainsAddress(addr))
        return false;

    CClient candidate{CClient::KeepFields{}};
    candidate.Construct(addr, fieldAt1C);

    CClient *const oldFirst = first;
    CClient *const oldLast = last;
    /* the free slots: the byte difference of capacityEnd and last, shifted as a signed value; the original's test is unsigned */
    const int32_t freeSlots = static_cast<int32_t>(reinterpret_cast<uintptr_t>(capacityEnd) - reinterpret_cast<uintptr_t>(oldLast)) >> 5;

    if (static_cast<uint32_t>(freeSlots) >= 1u) {
        FillConstructRange(oldLast, 1, &candidate);
        last = oldLast + 1;
    } else {
        const ptrdiff_t size = oldFirst ? oldLast - oldFirst : 0;
        const ptrdiff_t growth = size > 1 ? size : 1;
        const ptrdiff_t newCount = size + growth;
        CClient *const newFirst = static_cast<CClient *>(game_new(static_cast<size_t>(newCount) * sizeof(CClient)));

        CClient *const insertion = CopyConstructRange(oldFirst, oldLast, newFirst);
        FillConstructRange(insertion, 1, &candidate);
        DestroyRange(oldFirst, oldLast);
        game_delete(oldFirst);

        first = newFirst;
        capacityEnd = newFirst + newCount;
        last = newFirst + size + 1;
    }

    return false;
}

bool CC_THISCALL S4R_CClientList_AddClient(CClientList *self, unsigned addr, unsigned fieldAt1C)
{
    const bool result = self->AddClient(addr, fieldAt1C);
    S4R_NO_TAIL_JUMP();
    return result;
}
