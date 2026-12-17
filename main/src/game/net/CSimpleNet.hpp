/* game/net/CSimpleNet.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * CSimpleNet (RTTI .?AVCSimpleNet@@, vtable 0x6044AC). Its destructor body (0x57F210) traces and closes each receiver
 * socket (the slots 0xA32478 and 0xA32470, filled at runtime), releases the shared block at +0xD4, and drains and frees
 * two intrusive lists (at +4 and at +0xB8). The deleter (0x57EBF0) runs the body and frees the object.
 */
#ifndef S4R_CSIMPLENET_HPP
#define S4R_CSIMPLENET_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game::net {
class CSimpleNet {
public:
    /* 0x57F210 (thiscall, no stack argument; ret): stores the vtable, closes the receivers, releases the shared block at
     * +0xD4, then drains and frees the lists at +4 and +0xB8. */
    void DestructBody();

    /* 0x57EBF0 (thiscall, no stack argument; ret): when this is set, runs DestructBody and frees the object. */
    void Delete();

    /* Vtable slot 4 at 0x57ED60 (thiscall, no stack argument; ret): returns the dword at +0x10. The whole function is
     * `mov eax, [ecx+0x10]; ret`. */
    uint32_t ReturnDword10();

    /* Vtable slot 9 at 0x57ED70 (thiscall, no stack argument; ret): returns the dword at +0x17C. The whole function is
     * `mov eax, [ecx+0x17C]; ret`. */
    uint32_t ReturnDword17C();

    /* Vtable slot 10 at 0x57ED80 (thiscall, no stack argument; ret): returns the dword at +0x19C. The whole function is
     * `mov eax, [ecx+0x19C]; ret`. */
    uint32_t ReturnDword19C();

    /* Vtable slot 1 at 0x57EC10 (thiscall, no stack argument; ret): returns the byte at +0xCC. The whole function is
     * `mov al, [ecx+0xCC]; ret`. */
    uint8_t ReturnByteCC();

    /* Unlinks node from the circular list whose count is at list+8, frees the node, and decrements the count. The two
     * helpers 0x580700 and 0x5806B0 do exactly this (the original also writes the next node through an out pointer, which
     * the body does not use). */
    static void EraseNode(void *list, void *node);

    /* Erases every node of the circular list (sentinel at list+4) until it is empty. */
    static void DrainList(void *list);

    /* Drains the list, then frees its sentinel and zeroes the head and count (the tail of the body, for the lists at +4
     * and +0xB8). */
    static void FreeList(void *list);

    /* The shared block at p: the byte before p counts the holders, 0 or 0xFF frees the block (at p-1), otherwise it is
     * decremented. */
    static void ReleaseShared(uint8_t *p);

    /* Vtable slot 11 at 0x580590 (thiscall, one stack argument, ret 4; the object is not used): stores the argument
     * at 0xA31C24, then returns the result of the Winsock conversion pointer at 0xA31C1C (inet_ntoa) called with the
     * argument (stdcall, one argument; eax is passed out). The name is a guess from the Winsock call. */
    static void *StoreAddressAndConvert(uint32_t address);

    /* Vtable slot 2 at 0x57EC20 (thiscall, one stack argument, ret 4; returns out in eax): copies the string at +0xD0 into
     * out. It clears out and copies the allocator byte, then: when out is the same string, it splits out and erases the
     * first n bytes (n is 0 there); when the source is whole and its buffer is not at the count limit 0xFE, it shares the
     * buffer (refcount + 1); otherwise it grows out and copies the bytes and writes the terminator. */
    msvc6::MsvcString *CopyBufferTo(msvc6::MsvcString *out);

    /* Vtable slot 5 at 0x580170 (thiscall, no stack argument; returns al): walks the circular list whose sentinel is
     * pointed to by +0xBC, but only when +0xC0 is set. For each node whose stamp at +8 plus the timeout at 0xA31B70 is
     * older than timeGetTime, it increments the count at +0xC, stamps the time, calls the slot 18 predicate with the
     * stamp address, and returns false when the predicate fails. Otherwise it logs the count, the slot 11 string of
     * +0x10, the bits from +0x16 and the word at +0x1A through 0x4F69B0. Returns true when the walk is complete.
     * The name is a guess from the behaviour. */
    bool PollNodes();

    /* Vtable slot 6 at 0x57FB00 (thiscall, one stack argument, ret 4; returns bool): with which equal to -1 it fills the
     * select fd set (count at 0xA32480, sockets from 0xA32484) with the unique sockets listed at +0xE4 (count at +0xE0,
     * at most 0x40); otherwise it sets the set to the single socket listed at index which. It then calls select with a
     * zero timeout. On SOCKET_ERROR it formats WSAGetLastError into the buffer at +0x1A0 and passes it to slot 21 (trace),
     * then returns false; otherwise it returns whether select found any socket. The name is a guess from the behaviour. */
    bool SelectSockets(int which);
};
}

void CC_THISCALL S4R_CSimpleNet_DestructBody(game::net::CSimpleNet *self); /* 0x57F210 */
void CC_THISCALL S4R_CSimpleNet_Delete(game::net::CSimpleNet *self);       /* 0x57EBF0 */
uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword10(game::net::CSimpleNet *self); /* 0x57ED60 */
uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword17C(game::net::CSimpleNet *self); /* 0x57ED70 */
uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword19C(game::net::CSimpleNet *self); /* 0x57ED80 */
uint8_t CC_THISCALL S4R_CSimpleNet_ReturnByteCC(game::net::CSimpleNet *self); /* 0x57EC10 */
void *CC_THISCALL S4R_CSimpleNet_StoreAddressAndConvert(void *self, uint32_t address); /* 0x580590; self is unused */
msvc6::MsvcString *CC_THISCALL S4R_CSimpleNet_CopyBufferTo(game::net::CSimpleNet *self, msvc6::MsvcString *out); /* 0x57EC20 */
bool CC_THISCALL S4R_CSimpleNet_PollNodes(game::net::CSimpleNet *self); /* 0x580170 */
bool CC_THISCALL S4R_CSimpleNet_SelectSockets(game::net::CSimpleNet *self, int which); /* 0x57FB00 */

#endif
