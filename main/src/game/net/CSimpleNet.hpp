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

    /* Vtable slot 16 at 0x57EE00 (thiscall, four stack arguments, ret 0x10; returns the inet_addr result (the Winsock
     * conversion pointer at 0xA32588) of the string text, or of the null string when text is null. Then the shared
     * buffer of text is released (ReleaseShared). The first, third and fourth arguments are not read by the original.
     * The original wraps the call in an SEH frame; the rebuild has none (inet_addr does not raise). */
    static uint32_t ConvertAddressString(uint32_t unused1, const char *text, uint32_t unused2, uint32_t unused3);

    /* Vtable slot 2 at 0x57EC20 (thiscall, one stack argument, ret 4; returns out in eax): copies the string at +0xD0 into
     * out. It clears out and copies the allocator byte, then: when out is the same string, it splits out and erases the
     * first n bytes (n is 0 there); when the source is whole and its buffer is not at the count limit 0xFE, it shares the
     * buffer (refcount + 1); otherwise it grows out and copies the bytes and writes the terminator. */
    msvc6::MsvcString *CopyBufferTo(msvc6::MsvcString *out);

    /* Vtable slot 3 at 0x57FA30 (thiscall, one stack argument, ret 4; returns out in eax; the argument is a hidden return
     * pointer to a string): constructs out from the NUL-terminated text at +0x14. It clears out, stores the low byte of
     * out's own address in the allocator byte (the original stores that stack value; it is never read), then copies the
     * text. Its length is strlen of the text (a length above 0xFFFFFFFD calls std::_Xlen). An empty text leaves out empty;
     * otherwise out takes a buffer of that length (_Copy after _Tidy), the bytes and the terminator. */
    msvc6::MsvcString *CopyEmbeddedTextTo(msvc6::MsvcString *out);

    /* Vtable slot 21 at 0x57EE80 (thiscall, two stack arguments, ret 8; the name is a guess): stores the text argument as
     * the message at +0xD0 and the bool argument at +0xCC. It builds a temporary string from the text (_Grow, then the
     * bytes and the terminator), then assigns that to the message: when the temporary has the whole length and its buffer
     * count is below 0xFE it shares the buffer (refcount + 1), otherwise it grows the message and copies the bytes. The
     * temporary's buffer is released (ReleaseShared). The original's SEH frame and its cleanup are not rebuilt. */
    void SetMessage(const char *text, bool flag);

    /* Vtable slot 22 at 0x57F050 (thiscall, no stack argument, plain ret; the name is a guess): SetMessage with the
     * string at 0x6829C4 (in the zero-filled tail of .data, beyond its raw data, so empty at load unless something
     * writes it at run time) and the flag false. The original's SEH frame is not rebuilt. */
    void SetMessageLiteral();

    /* Vtable slot 23 at 0x57F3E0 (thiscall, no stack argument, plain ret; the name is a guess): calls WSAStartup(0x101,
     * &wsadata) through the runtime slot 0xA3246C, sets an error message through vtable slot 21 for the error codes
     * 10036, 10067, 10091 and 10092 (the other codes, and 0, set nothing), traces the version and the description and
     * the status of the WSADATA, and returns 1 when the flag at +0xCC is clear, else 0. The name is a guess. */
    int StartWinsock();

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

    /* The 0x812-byte record that SendPacket fills at 0xA31C28 (the global block of the original, also queued in the list at
     * +0xBC): tick, zero, arg, port (htons of the second argument), the header dword (unaligned, at +0xE: bit 0 is the queued
     * flag, bits 2-11 the 10-bit counter, bits 12-21 the original length (packed only), bits 22-31 the stored length) and the
     * payload (0x800 bytes at +0x12). Packed, so the fields are at their byte offsets. */
    struct SendBlock {
        uint32_t tick;           /* +0: timeGetTime */
        uint32_t zero;           /* +4 */
        uint32_t arg;            /* +8: the first argument */
        uint16_t port;           /* +0xC: htons of the second argument */
        uint32_t header;         /* +0xE (unaligned) */
        uint8_t  payload[0x800]; /* +0x12 */
    } __attribute__((packed));

    /* the global send block at 0xA31C28 (the record SendPacket fills and queues, see SendBlock) */
    static SendBlock &SendBlockInstance() { return *reinterpret_cast<SendBlock *>(0x00A31C28); }
    /* the select fd set (0x57FB00): fd_set.fd_count at 0xA32480 and fd_set.fd_array at 0xA32484 */
    static uint32_t &FdCount() { return *reinterpret_cast<uint32_t *>(0x00A32480); }
    static uint32_t *FdItems() { return reinterpret_cast<uint32_t *>(0x00A32484); }

    /* Vtable slot 8 at 0x57FF80 (thiscall, six stack arguments, ret 0x18; the name is a guess): fills the record at 0xA31C28
     * with the tick, zero, arg1 and htons(arg2), then the payload: the raw bytes of src (len bytes, no cap), or, when compress
     * is set, the packed bytes of at most 0x400 of them (the encoder 0x5891C0, the block 0x5891F0 and the release 0x589210).
     * The header takes the counter at +0xC4 (which then advances, wrapping at 0x400) and the queued flag. When queued is set,
     * the record is appended to the list at +0xBC (its count at +0xC0). Then the record is passed to slot 18 (the send).
     * The bound 0x5891E0 is only a size computation with an unused result, so it is not called. */
    void SendPacket(uint32_t arg1, uint32_t arg2, const uint8_t *src, uint32_t len, uint32_t queued, uint32_t compress);

    /* Vtable slot 7 at 0x57FC00 (thiscall, two stack arguments, ret 8; returns bool; the name is a guess): receives from each
     * socket listed at +0xE4 (count at +0xE0, re-read each time) that SelectSockets (slot 6) reports ready. The out pointers
     * receive the data (the payload at +0x9A4, or the decoded buffer at +0x5A0 when the header is compressed) and its length.
     * A header with bit 1 is an ack: slot 20 gets its sequence and the call returns true at once. A header with bit 0 asks
     * for an ack, which is sent with sendto. A recvfrom or sendto failure formats WSAGetLastError and passes it to slot 21. */
    bool ReceivePacket(uint32_t *data, uint32_t *length);

    /* Vtable slot 20 at 0x57FE70 (thiscall, one stack argument, ret 4; returns bool; the name is a guess): removes the first
     * node of the list at +0xB8 whose sequence (bits 2-11 of the dword at node+0x16) equals the argument, and returns true.
     * It returns true at once when the count at +0xC0 is zero, and false when the list is not empty and nothing matches. */
    bool RemoveAcknowledged(uint32_t seq);

    /* Vtable slot 13 at 0x57FEE0 (thiscall, one stack argument, ret 4; the name is a guess): removes every node whose dword
     * at +0x10 equals the argument, restarting the scan after each removal. It then traces through 0x4F69B0 with
     * "Removed %d msgs for IP %s!" or "No msgs could be removed for IP %s!", the text coming from slot 11 (+0x2C). */
    void RemoveMessagesForAddress(uint32_t address);

    /* Vtable slot 12 at 0x57ED90 (thiscall, no arguments, plain ret; the name is a guess): returns the dword at +0x198. */
    uint32_t ReturnDword198();

    /* Vtable slot 17 at 0x57EE70 (thiscall, one stack argument, ret 4; the name is a guess): stores the argument at +0xB4. */
    void SetDwordB4(uint32_t value);

    /* Vtable slot 14 at 0x57EDA0 (thiscall, no arguments, plain ret; the name comes from its trace text): traces
     * "SimpleNet: Clearing resend list!" and, when the count at +0xC0 is not zero, drains the list at +0xB8. */
    void ClearResendList();

    /* Vtable slot 15 at 0x5805B0 (thiscall, one stack argument, ret 4; returns bool; the name is a guess): true when a node of
     * the list at +4 (count at +0xC) has the argument as its first dword, or else when the argument equals the dword at +0xB4
     * (the value that SetDwordB4 stores) and that dword is not zero. */
    bool IsListedOrCurrent(uint32_t key);

    /* Vtable slot 19 at 0x5804C0 (thiscall, one stack argument, ret 4; returns bool; the name is a guess): fills the sockaddr at
     * 0xA32458 from the record (port word at +0xC, address dword at +8), sends the record at +0xE with the length (its header
     * dword >> 22) + 4 to the socket at +0x164, and grows the counters at +0x18C and +0x190 by that length. On failure it
     * formats WSAGetLastError, passes the text to OutputDebugStringA and to slot 21, and returns false. */
    bool SendRecordTo(const uint8_t *record);

    /* Vtable slot 18 at 0x580210 (thiscall, one stack argument, ret 4; returns bool; the name comes from its "Broadcast" trace
     * texts): when the record's address dword (+8) is not -1, sends it through slot 19. When it is -1 (broadcast), for each node
     * of the list at +8 it binds the send socket to the node's address, checks the address with getsockname, then closes the
     * socket, opens a new UDP socket with SO_BROADCAST and SO_REUSEADDR, and sends the record through slot 19. Each failure is
     * formatted with WSAGetLastError and passed to slot 21. */
    bool SendBroadcastOverNodes(const uint8_t *record);

    /* Vtable slot 24 at 0x57F520 (thiscall, no stack argument; plain ret; returns bool; the name is a guess): creates a
     * temporary socket, reads the host name and its addresses (gethostname, gethostbyname), and appends a node per address
     * to the list at +8 (count at +0xC), at most 0x20 of them. See CSimpleNet.cpp. */
    bool CollectLocalAddresses();

    /* Vtable slot 25 at 0x57F760 (thiscall, no stack argument; plain ret; returns bool; the name is a guess): opens a
     * receiver socket bound to each listed address, then the sender socket (+0x164) with SO_BROADCAST and SO_REUSEADDR,
     * and reads its address back. See CSimpleNet.cpp. */
    bool OpenSockets();
};
}

void CC_THISCALL S4R_CSimpleNet_DestructBody(game::net::CSimpleNet *self); /* 0x57F210 */
/* 0x5806B0 and 0x580700 (thiscall; two stack arguments; ret 8): the list is ecx, out receives the node's next link, node is unlinked and freed */
uint32_t *CC_THISCALL S4R_CSimpleNet_EraseNodeOut(void *list, uint32_t *out, void *node);
void CC_THISCALL S4R_CSimpleNet_Delete(game::net::CSimpleNet *self);       /* 0x57EBF0 */
uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword10(game::net::CSimpleNet *self); /* 0x57ED60 */
uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword17C(game::net::CSimpleNet *self); /* 0x57ED70 */
uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword19C(game::net::CSimpleNet *self); /* 0x57ED80 */
uint8_t CC_THISCALL S4R_CSimpleNet_ReturnByteCC(game::net::CSimpleNet *self); /* 0x57EC10 */
uint32_t CC_THISCALL S4R_CSimpleNet_ConvertAddressString(void *self, uint32_t unused1, const char *text, uint32_t unused2, uint32_t unused3); /* 0x57EE00; self is unused */
void *CC_THISCALL S4R_CSimpleNet_StoreAddressAndConvert(void *self, uint32_t address); /* 0x580590; self is unused */
msvc6::MsvcString *CC_THISCALL S4R_CSimpleNet_CopyBufferTo(game::net::CSimpleNet *self, msvc6::MsvcString *out); /* 0x57EC20 */
msvc6::MsvcString *CC_THISCALL S4R_CSimpleNet_CopyEmbeddedTextTo(game::net::CSimpleNet *self, msvc6::MsvcString *out); /* 0x57FA30 */
void CC_THISCALL S4R_CSimpleNet_SetMessage(game::net::CSimpleNet *self, const char *text, bool flag); /* 0x57EE80 */
void CC_THISCALL S4R_CSimpleNet_SetMessageLiteral(game::net::CSimpleNet *self); /* 0x57F050 */
int CC_THISCALL S4R_CSimpleNet_StartWinsock(game::net::CSimpleNet *self); /* 0x57F3E0 */
bool CC_THISCALL S4R_CSimpleNet_PollNodes(game::net::CSimpleNet *self); /* 0x580170 */
bool CC_THISCALL S4R_CSimpleNet_SelectSockets(game::net::CSimpleNet *self, int which); /* 0x57FB00 */
void CC_THISCALL S4R_CSimpleNet_SendPacket(game::net::CSimpleNet *self, uint32_t arg1, uint32_t arg2, const uint8_t *src, uint32_t len, uint32_t queued, uint32_t compress); /* 0x57FF80 */
bool CC_THISCALL S4R_CSimpleNet_ReceivePacket(game::net::CSimpleNet *self, uint32_t *data, uint32_t *length); /* 0x57FC00 */
bool CC_THISCALL S4R_CSimpleNet_RemoveAcknowledged(game::net::CSimpleNet *self, uint32_t seq); /* 0x57FE70 */
void CC_THISCALL S4R_CSimpleNet_RemoveMessagesForAddress(game::net::CSimpleNet *self, uint32_t address); /* 0x57FEE0 */
uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword198(game::net::CSimpleNet *self); /* 0x57ED90 */
void CC_THISCALL S4R_CSimpleNet_SetDwordB4(game::net::CSimpleNet *self, uint32_t value); /* 0x57EE70 */
void CC_THISCALL S4R_CSimpleNet_ClearResendList(game::net::CSimpleNet *self); /* 0x57EDA0 */
bool CC_THISCALL S4R_CSimpleNet_IsListedOrCurrent(game::net::CSimpleNet *self, uint32_t key); /* 0x5805B0 */
bool CC_THISCALL S4R_CSimpleNet_SendRecordTo(game::net::CSimpleNet *self, const uint8_t *record); /* 0x5804C0 */
bool CC_THISCALL S4R_CSimpleNet_SendBroadcastOverNodes(game::net::CSimpleNet *self, const uint8_t *record); /* 0x580210 */
bool CC_THISCALL S4R_CSimpleNet_CollectLocalAddresses(game::net::CSimpleNet *self); /* 0x57F520 */
bool CC_THISCALL S4R_CSimpleNet_OpenSockets(game::net::CSimpleNet *self); /* 0x57F760 */

static_assert(sizeof(game::net::CSimpleNet::SendBlock) == 0x812, "CSimpleNet::SendBlock is 0x812 bytes");

#endif
