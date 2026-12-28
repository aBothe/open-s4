/* game/net/CClientList.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCLIENTLIST_HPP
#define S4R_CCLIENTLIST_HPP

#include "msvc6.h"
#include "game/net/CClient.hpp"
#include "WrapperTrace.hpp"

/* CClientList.cpp */

/* the clients of the session (RTTI CClientList, vtable 0x603C74): a std::vector<CClient> in +8 / +0xC */
namespace game::net {
struct CClientList {
    void    **vtable;   /* +0x00: the vtable 0x603C74; the destructor body stores it */
    char     pad4[4];   /* +0x04..+0x07 */
    CClient *first, *last; /* +0x08 and +0x0C: the clients (0x20 bytes each) */
    void    *capacityEnd;  /* +0x10: the end of the allocated block (the vector's capacity end); not read by Remove */

    bool     Remove(unsigned addr); /* 0x5732f0 (ret 4): false when the client is not in the list */
    /* 0x5733B0 (thiscall; ret 4; returns al): removes the client at this index (the same shifting and destruction as Remove).
       false when the index is not below the count. An empty list gives false here; the original walks off the null array. */
    bool     EraseAt(unsigned index);
    /* 0x573490 (stdcall; ret 8; no result): runs the slot 0 of each client from first up to last with flag 0 */
    static void DestroyRange(CClient *first, CClient *last);
    /* 0x5734C0 (stdcall; ret 0xC; returns the end of the destination): copy-constructs the clients of [first, last) into dst
       through the helper at 0x5735D0 */
    static CClient *CopyConstructRange(const CClient *first, const CClient *last, CClient *dst);
    /* 0x573500 (stdcall; ret 0xC; no result): copy-constructs count clients from src into dst, one after the other */
    static void FillConstructRange(CClient *dst, unsigned count, const CClient *src);
    /* 0x573530 (cdecl; ret 0; returns the end): assigns the fields of src to every client of [dst, end) */
    static CClient *AssignFillRange(CClient *dst, CClient *end, const CClient *src);
    /* 0x573580 (cdecl; ret 0; returns the new begin): copies [first, last) backwards so that it ends at destEnd */
    static CClient *CopyBackward(const CClient *first, const CClient *last, CClient *destEnd);

    /* 0x572E60 (thiscall, no arguments; ret 0): the destructor body. It stores the vtable, runs the slot 0 of every client
       with flag 0 (the client's destructor without its delete), frees the array and clears the three pointers. */
    void DestructBody();
    /* 0x572E40 (thiscall, one argument: the flags; ret 4; returns this): slot 0 of the vtable 0x603C74, the scalar deleting
       destructor: DestructBody (0x572E60), then game_delete when bit 0 of the flags is set. */
    __attribute__((noinline)) CClientList *ScalarDeleting(uint8_t flags);
    /* vtable slot 0 (thiscall, one argument: the flags; ret 4): ScalarDeleting */
    void CallScalarDeleting(uint32_t flags) /* slot 0: the only body; result unused */
    {
        S4R_COUNT_WRAPPER(CClientList_ScalarDeleting);
        if (S4R_WRAPPER_VIRTUAL(CClientList_ScalarDeleting))
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 0))(this, flags);
        else
            ScalarDeleting(static_cast<uint8_t>(flags));
    }
    /* 0x5732B0 (thiscall, no arguments; ret 0; returns al): true when the flag byte at +4 of every client is set, and true for
       an empty list. The name is a guess: the byte is read as a flag and nothing else is named yet. */
    bool AllFlagged() const;
    /* 0x573450 (thiscall, one argument: the index; ret 4; returns eax): the address field (+8) of the client at index. */
    unsigned AddressAt(unsigned index) const;
    /* 0x572EB0 (thiscall, no arguments; ret 0; returns eax): the client count, 0 when first is null, else (last - first) >> 5 */
    int32_t Count() const;
    /* 0x572E20 (thiscall, no arguments; ret 0; returns this): the constructor body. The listing stores byte 3 of the saved ecx
       (the high byte of this) at +4, it reads no argument; then the three pointers are zeroed and the vtable 0x603C74 is stored. */
    CClientList *Construct();

    /* 0x5730C0 (thiscall, one argument: the address; ret 4; returns al): true when a client of the list has this address.
       The original copy-constructs each client into a temporary CClient and compares its address field; the copy has no
       effect outside its own frame, so the rebuild compares the client's address directly. */
    bool ContainsAddress(unsigned addr) const;
    /* 0x573160 (thiscall, one argument: the address; ret 4; returns eax): the index of the first client with this address,
       or -1 (0xFFFFFFFF) when none has it. Same loop and temporary as ContainsAddress. */
    int32_t IndexOfAddress(unsigned addr) const;
    /* 0x573200 (thiscall, two stack arguments: the address and a flag byte; ret 8): stores the flag byte at +4 (the byte
       AllFlagged reads) of the first client with this address. The name is a guess: the byte is written and nothing else
       is named yet. Nothing is stored when no client has the address. */
    void SetFlagByAddress(unsigned addr, uint8_t flag);
    /* 0x572ED0 (thiscall, two stack arguments: the address and fieldAt1C, the client's f1c; ret 8; returns al, always 0): appends a
       client unless one has the address already; CClientList_Add.cpp says how the block grows */
    bool AddClient(unsigned addr, unsigned fieldAt1C);
};
static_assert(offsetof(CClientList, vtable) == 0x00, "vtable");
static_assert(offsetof(CClientList, first) == 0x08, "first");
static_assert(offsetof(CClientList, last) == 0x0C, "last");
static_assert(offsetof(CClientList, capacityEnd) == 0x10, "capacityEnd");
}

bool CC_THISCALL S4R_CClientList_Remove(game::net::CClientList *self, unsigned addr);
bool CC_THISCALL S4R_CClientList_EraseAt(game::net::CClientList *self, unsigned index); /* 0x5733B0 (ret 4) */
void CC_STDCALL S4R_CClientList_DestroyRange(game::net::CClient *first, game::net::CClient *last); /* 0x573490 (ret 8) */
game::net::CClient *CC_STDCALL S4R_CClientList_CopyConstructRange(const game::net::CClient *first, const game::net::CClient *last, game::net::CClient *dst); /* 0x5734C0 (ret 0xC) */
void CC_STDCALL S4R_CClientList_FillConstructRange(game::net::CClient *dst, unsigned count, const game::net::CClient *src); /* 0x573500 (ret 0xC) */
game::net::CClient *CC_CDECL S4R_CClientList_AssignFillRange(game::net::CClient *dst, game::net::CClient *end, const game::net::CClient *src); /* 0x573530 (ret 0) */
game::net::CClient *CC_CDECL S4R_CClientList_CopyBackward(const game::net::CClient *first, const game::net::CClient *last, game::net::CClient *destEnd); /* 0x573580 (ret 0) */
void CC_THISCALL S4R_CClientList_DestructBody(game::net::CClientList *self); /* 0x572E60 (ret 0) */
game::net::CClientList *CC_THISCALL S4R_CClientList_ScalarDeleting(game::net::CClientList *self, uint8_t flags); /* 0x572E40 (ret 4) */
bool CC_THISCALL S4R_CClientList_AllFlagged(const game::net::CClientList *self); /* 0x5732B0 (ret 0) */
unsigned CC_THISCALL S4R_CClientList_AddressAt(const game::net::CClientList *self, unsigned index); /* 0x573450 (ret 4) */
int32_t CC_THISCALL S4R_CClientList_Count(const game::net::CClientList *self); /* 0x572EB0 (ret 0) */
game::net::CClientList *CC_THISCALL S4R_CClientList_Construct(game::net::CClientList *self); /* 0x572E20 (ret 0; returns this) */
void CC_CDECL S4R_CClientList_CopyOne(game::net::CClient *dst, const game::net::CClient *src); /* 0x5735D0 (cdecl; ret 0) */
bool CC_THISCALL S4R_CClientList_ContainsAddress(const game::net::CClientList *self, unsigned addr); /* 0x5730C0 (ret 4) */
int32_t CC_THISCALL S4R_CClientList_IndexOfAddress(const game::net::CClientList *self, unsigned addr); /* 0x573160 (ret 4) */
bool CC_THISCALL S4R_CClientList_AddClient(game::net::CClientList *self, unsigned addr, unsigned fieldAt1C); /* 0x572ED0 (ret 8) */
void CC_THISCALL S4R_CClientList_SetFlagByAddress(game::net::CClientList *self, unsigned addr, uint8_t flag); /* 0x573200 (ret 8) */

#endif
