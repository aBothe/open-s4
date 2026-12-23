/* game/net/CClientList.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCLIENTLIST_HPP
#define S4R_CCLIENTLIST_HPP

#include "msvc6.h"
#include "game/net/CClient.hpp"

/* CClientList.cpp */

/* the clients of the session (RTTI CClientList, vtable 0x603C74): a std::vector<CClient> in +8 / +0xC */
namespace game::net {
struct CClientList {
    void    **vtable;   /* +0x00: the vtable 0x603C74; the destructor body stores it */
    char     pad4[4];   /* +0x04..+0x07 */
    CClient *first, *last; /* +0x08 and +0x0C: the clients (0x20 bytes each) */
    void    *capacityEnd;  /* +0x10: the end of the allocated block (the vector's capacity end); not read by Remove */

    bool     Remove(unsigned addr); /* 0x5732f0 (ret 4): false when the client is not in the list */

    /* 0x572E60 (thiscall, no arguments; ret 0): the destructor body. It stores the vtable, runs the slot 0 of every client
       with flag 0 (the client's destructor without its delete), frees the array and clears the three pointers. */
    void DestructBody();
    /* 0x572E40 (thiscall, one argument: the flags; ret 4; returns this): slot 0 of the vtable 0x603C74, the scalar deleting
       destructor: DestructBody (0x572E60), then game_delete when bit 0 of the flags is set. */
    CClientList *ScalarDeleting(uint8_t flags);
    /* 0x5732B0 (thiscall, no arguments; ret 0; returns al): true when the flag byte at +4 of every client is set, and true for
       an empty list. The name is a guess: the byte is read as a flag and nothing else is named yet. */
    bool AllFlagged() const;
};
static_assert(offsetof(CClientList, vtable) == 0x00, "vtable");
static_assert(offsetof(CClientList, first) == 0x08, "first");
static_assert(offsetof(CClientList, last) == 0x0C, "last");
static_assert(offsetof(CClientList, capacityEnd) == 0x10, "capacityEnd");
}

bool CC_THISCALL S4R_CClientList_Remove(game::net::CClientList *self, unsigned addr);
void CC_THISCALL S4R_CClientList_DestructBody(game::net::CClientList *self); /* 0x572E60 (ret 0) */
game::net::CClientList *CC_THISCALL S4R_CClientList_ScalarDeleting(game::net::CClientList *self, uint8_t flags); /* 0x572E40 (ret 4) */
bool CC_THISCALL S4R_CClientList_AllFlagged(const game::net::CClientList *self); /* 0x5732B0 (ret 0) */

#endif
