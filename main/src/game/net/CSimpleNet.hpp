/* game/net/CSimpleNet.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * CSimpleNet (RTTI .?AVCSimpleNet@@, vtable 0x6044AC). Its interface ISimpleNet (RTTI, vtable 0x604518) is not a class of
 * its own here: the 18 pure slots of the interface are the first 18 virtual members below, which CSimpleNet overrides.
 * The destructor body (0x57F210) traces and closes each receiver socket, releases the shared block at +0xD4 and drains and
 * frees two intrusive lists (at +4 and at +0xB8). The deleter (0x57EBF0) runs the body and frees the object.
 *
 * The virtual members are in the original's slot order (the declaration order is the vtable order: do not reorder them).
 * Each slot's listing is noted at its declaration. Unused gaps are padding named unknownNN.
 */
#ifndef S4R_CSIMPLENET_HPP
#define S4R_CSIMPLENET_HPP

#include "game/net/SWinsockLibrary.hpp"
#include "config/ConfigVariables.hpp"
#include <stddef.h>
#include "msvc6.h"
#include "msvc6_string.h"

namespace io {
struct PackedEncoder;
struct PackedDecoder;
}

namespace game::net {
class CSimpleNet {
public:
    /* A circular list of nodes: the sentinel is a node whose next link is the first node and whose prev link is the last
     * one. The list is walked and unlinked through the node's own links (void pointers, the node types differ). */
    struct NodeList {
        uint32_t unknown0; /* +0: not read by the rebuilt code */
        void    *sentinel; /* +4: the sentinel node */
        uint32_t count;    /* +8: the number of nodes */
    };

    /* struct sockaddr_in as Winsock reads it (the family is 2 for IPv4). The address and the port are in network order. */
    struct SockAddrIn {
        uint16_t family;  /* +0 */
        uint16_t port;    /* +2 */
        uint32_t address; /* +4 */
        uint8_t  zero[8]; /* +8 */
    };

    /* The 0x812-byte record that SendPacket fills at 0xA31C28 (the global block of the original, also queued in the list at
     * +0xB8): tick, zero, arg, port (htons of the second argument), the header dword (unaligned, at +0xE: bit 0 is the queued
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

    /* the links every node of the two lists starts with */
    struct NodeLinks {
        NodeLinks *next; /* +0 */
        NodeLinks *prev; /* +4 */
    };

    /* a node of resendList (0x81C bytes): the queued packet. block.zero counts the resends and block.arg is the address. */
    struct ResendNode : NodeLinks {
        SendBlock block; /* +8 */
    };

    /* the record of one local address (0xA4 bytes; the members +0x10..+0xB3 of the class are a copy of one) */
    struct AddressRecord {
        uint32_t address;         /* +0x00 */
        char     text[0x14];      /* +0x04: the dotted address */
        void    *pointer18;       /* +0x18: set to null */
        uint32_t field1C;         /* +0x1C: set to -1 */
        uint8_t  byte20;          /* +0x20 */
        uint8_t  unknown21[0x7F];
        uint8_t  listed;          /* +0xA0: set to 1; OpenSockets opens a receiver only when set */
        uint8_t  unknownA1[3];
    };

    /* a node of addressList (0xAC bytes) */
    struct AddressNode : NodeLinks {
        AddressRecord record; /* +8 */
    };

    /* 0x57EA30 (thiscall, no stack argument; returns this): the constructor. It builds the two list sentinels, the message
     * (from the empty literal at 0x6829C4), the zeroed fields and then runs StartWinsock, CollectLocalAddresses and
     * OpenSockets in turn while each returns true. See CSimpleNet_Construct.cpp. */
    CSimpleNet();

    /* 0x57F210 (the destructor body): closes the receivers, releases the shared block at +0xD4, then drains and frees the
     * lists at +4 and +0xB8. Called by the destructor and by Delete. */
    ~CSimpleNet();

    /* ---- virtual members, in the vtable's slot order ---- */

    /* slot 0 at 0x57EBF0 (thiscall, no stack argument; ret): runs the destructor body and frees the object */
    virtual void Delete();
    /* slot 1 at 0x57EC10 (thiscall, no stack argument; ret; returns al): the byte at +0xCC */
    virtual uint8_t ReturnByteCC();
    /* slot 2 at 0x57EC20 (thiscall, one stack argument, ret 4; returns out in eax): copies the string at +0xD0 into out. It
     * clears out and copies the allocator byte, then: when out is the same string, it splits out and erases the first n bytes
     * (n is 0 there); when the source is whole and its buffer is not at the count limit 0xFE, it shares the buffer (refcount
     * + 1); otherwise it grows out and copies the bytes and writes the terminator. */
    virtual msvc6::MsvcString *CopyBufferTo(msvc6::MsvcString *out);
    /* slot 3 at 0x57FA30 (thiscall, one stack argument, ret 4; returns out in eax; the argument is a hidden return pointer to
     * a string): constructs out from the NUL-terminated text at +0x14. It clears out, stores the low byte of out's own address
     * in the allocator byte (the original stores that stack value; it is never read), then copies the text. Its length is
     * strlen of the text (a length above 0xFFFFFFFD calls std::_Xlen). An empty text leaves out empty; otherwise out takes a
     * buffer of that length (_Copy after _Tidy), the bytes and the terminator. */
    virtual msvc6::MsvcString *CopyEmbeddedTextTo(msvc6::MsvcString *out);
    /* slot 4 at 0x57ED60 (thiscall, no stack argument; ret; returns the dword): the dword at +0x10 */
    virtual uint32_t ReturnDword10();
    /* slot 5 at 0x580170 (thiscall, no stack argument; returns al): walks the circular list whose sentinel is pointed to by
     * +0xBC, but only when +0xC0 is set. For each node whose stamp at +8 plus the timeout at 0xA31B70 is older than
     * timeGetTime, it increments the count at +0xC, stamps the time, sends the node's record through slot 18 with the stamp
     * address, and returns false when that fails. Otherwise it logs the count, the slot 11 string of +0x10, the bits from +0x16
     * and the word at +0x1A through 0x4F69B0. Returns true when the walk is complete. The name is a guess from the behaviour. */
    virtual bool PollNodes();
    /* slot 6 at 0x57FB00 (thiscall, one stack argument, ret 4; returns bool): with which equal to -1 it fills the select fd set
     * (count at 0xA32480, sockets from 0xA32484) with the unique sockets listed at +0xE4 (count at +0xE0, at most 0x40);
     * otherwise it sets the set to the single socket listed at index which. It then calls select with a zero timeout. On
     * SOCKET_ERROR it formats WSAGetLastError into the buffer at +0x1A0 and passes it to slot 21 (trace), then returns false;
     * otherwise it returns whether select found any socket. The name is a guess from the behaviour. */
    virtual bool SelectSockets(int which);
    /* slot 7 at 0x57FC00 (thiscall, two stack arguments, ret 8; returns bool; the name is a guess): receives from each socket
     * listed at +0xE4 (count at +0xE0, re-read each time) that SelectSockets (slot 6) reports ready. The out pointers receive
     * the data (the payload at +0x9A4, or the decoded buffer at +0x5A0 when the header is compressed) and its length. A header
     * with bit 1 is an ack: slot 20 gets its sequence and the call returns true at once. A header with bit 0 asks for an ack,
     * which is sent with sendto. A recvfrom or sendto failure formats WSAGetLastError and passes it to slot 21. */
    virtual bool ReceivePacket(uint32_t *data, uint32_t *length);
    /* slot 8 at 0x57FF80 (thiscall, six stack arguments, ret 0x18; the name is a guess): fills the record at 0xA31C28 with the
     * tick, zero, argument and htons(port), then the payload: the raw bytes of src (len bytes, no cap), or, when compress is
     * set, the packed bytes of at most 0x400 of them (the encoder 0x5891C0, the block 0x5891F0 and the release 0x589210). The
     * header takes the counter at +0xC4 (which then advances, wrapping at 0x400) and the queued flag. When queued is set, the
     * record is appended to the list at +0xB8 (its count at +0xC0). Then the record is passed to slot 18 (the send). The bound
     * 0x5891E0 is only a size computation with an unused result, so it is not called. */
    virtual void SendPacket(uint32_t argument, uint32_t port, const void *src, uint32_t len, uint32_t queued, uint32_t compress);
    /* slot 9 at 0x57ED70 (thiscall, no stack argument; ret): the dword at +0x17C (the address of the last receive) */
    virtual uint32_t ReturnDword17C();
    /* slot 10 at 0x57ED80 (thiscall, no stack argument; ret): the dword at +0x19C (the length of the last received payload) */
    virtual uint32_t ReturnDword19C();
    /* slot 11 at 0x580590 (thiscall, one stack argument, ret 4; the object is not used by the original): stores the argument
     * at 0xA31C24, then returns the result of the Winsock conversion pointer at 0xA31C1C (inet_ntoa) called with the argument.
     * The name is a guess from the Winsock call. */
    virtual const char *StoreAddressAndConvert(uint32_t address);
    /* slot 12 at 0x57ED90 (thiscall, no arguments, plain ret; the name is a guess): returns the dword at +0x198 */
    virtual uint32_t ReturnDword198();
    /* slot 13 at 0x57FEE0 (thiscall, one stack argument, ret 4; the name is a guess): removes every node whose dword at +0x10
     * equals the argument, restarting the scan after each removal. It then traces through 0x4F69B0 with "Removed %d msgs for
     * IP %s!" or "No msgs could be removed for IP %s!", the text coming from slot 11 (+0x2C). */
    virtual void RemoveMessagesForAddress(uint32_t address);
    /* slot 14 at 0x57EDA0 (thiscall, no arguments, plain ret; the name comes from its trace text): traces "SimpleNet: Clearing
     * resend list!" and, when the count at +0xC0 is not zero, drains the list at +0xB8. */
    virtual void ClearResendList();
    /* slot 15 at 0x5805B0 (thiscall, one stack argument, ret 4; returns bool; the name is a guess): true when a node of the list
     * at +4 (count at +0xC) has the argument as its first dword, or else when the argument equals the dword at +0xB4 (the value
     * that SetDwordB4 stores) and that dword is not zero. */
    virtual bool IsListedOrCurrent(uint32_t key);
    /* slot 16 at 0x57EE00 (thiscall, four stack arguments, ret 0x10; the object is not used): returns the inet_addr result (the
     * Winsock conversion pointer at 0xA32588) of the string text, or of the null string when text is null. Then the shared
     * buffer of text is released (ReleaseShared). The first, third and fourth arguments are not read by the original. The
     * original wraps the call in an SEH frame; the rebuild has none (inet_addr does not raise). */
    virtual uint32_t ConvertAddressString(uint32_t unused1, const char *text, uint32_t unused2, uint32_t unused3);
    /* slot 17 at 0x57EE70 (thiscall, one stack argument, ret 4; the name is a guess): stores the argument at +0xB4 */
    virtual void SetDwordB4(uint32_t value);
    /* slot 18 at 0x580210 (thiscall, one stack argument, ret 4; returns bool; the name comes from its "Broadcast" trace texts):
     * when the record's address dword (+8) is not -1, sends it through slot 19. When it is -1 (broadcast), for each node of the
     * list at +8 it binds the send socket to the node's address, checks the address with getsockname, then closes the socket,
     * opens a new UDP socket with SO_BROADCAST and SO_REUSEADDR, and sends the record through slot 19. Each failure is formatted
     * with WSAGetLastError and passed to slot 21. */
    virtual bool SendBroadcastOverNodes(const uint8_t *record);
    /* slot 19 at 0x5804C0 (thiscall, one stack argument, ret 4; returns bool; the name is a guess): fills the sockaddr at
     * 0xA32458 from the record (port word at +0xC, address dword at +8), sends the record at +0xE with the length (its header
     * dword >> 22) + 4 to the socket at +0x164, and grows the counters at +0x18C and +0x190 by that length. On failure it formats
     * WSAGetLastError, passes the text to OutputDebugStringA and to slot 21, and returns false. */
    virtual bool SendRecordTo(const uint8_t *record);
    /* slot 20 at 0x57FE70 (thiscall, one stack argument, ret 4; returns bool; the name is a guess): removes the first node of
     * the list at +0xB8 whose sequence (bits 2-11 of the dword at node+0x16) equals the argument, and returns true. It returns
     * true at once when the count at +0xC0 is zero, and false when the list is not empty and nothing matches. */
    virtual bool RemoveAcknowledged(uint32_t seq);
    /* slot 21 at 0x57EE80 (thiscall, two stack arguments, ret 8; the name is a guess): stores the text argument as the message
     * at +0xD0 and the bool argument at +0xCC. It builds a temporary string from the text (_Grow, then the bytes and the
     * terminator), then assigns that to the message: when the temporary has the whole length and its buffer count is below
     * 0xFE it shares the buffer (refcount + 1), otherwise it grows the message and copies the bytes. The temporary's buffer is
     * released (ReleaseShared). The original's SEH frame and its cleanup are not rebuilt. */
    virtual void SetMessage(const char *text, bool flag);
    /* slot 22 at 0x57F050 (thiscall, no stack argument, plain ret; the name is a guess): SetMessage with the string at 0x6829C4
     * (in the zero-filled tail of .data, beyond its raw data, so empty at load unless something writes it at run time) and the
     * flag false. The original's SEH frame is not rebuilt. */
    virtual void SetMessageLiteral();
    /* slot 23 at 0x57F3E0 (thiscall, no stack argument, plain ret; the name is a guess): calls WSAStartup(0x101, &wsadata)
     * through the runtime slot 0xA3246C, sets an error message through slot 21 for the error codes 10036, 10067, 10091 and
     * 10092 (the other codes, and 0, set nothing), traces the version and the description and the status of the WSADATA, and
     * returns 1 when the flag at +0xCC is clear, else 0. The name is a guess. */
    virtual int StartWinsock();
    /* slot 24 at 0x57F520 (thiscall, no stack argument; plain ret; returns bool; the name is a guess): creates a temporary
     * socket, reads the host name and its addresses (gethostname, gethostbyname), and appends a node per address to the list
     * at +8 (count at +0xC), at most 0x20 of them. See CSimpleNet.cpp. */
    virtual bool CollectLocalAddresses();
    /* slot 25 at 0x57F760 (thiscall, no stack argument; plain ret; returns bool; the name is a guess): opens a receiver socket
     * bound to each listed address, then the sender socket (+0x164) with SO_BROADCAST and SO_REUSEADDR, and reads its address
     * back. See CSimpleNet.cpp. */
    virtual bool OpenSockets();

    /* ---- not virtual ---- */

    /* 0x57F210 (the destructor body, without the vtable store): closes the receivers, releases the shared block at +0xD4, then
     * drains and frees the lists at +4 and +0xB8. Called by the destructor and by the hook of 0x57F210. */
    void DestructBody();

    /* not part of the original: of the listed local addresses, takes the one Windows would send from to reach the peer as the
       local address (the original takes the last listed one, which may be on another network). Returns the address that was
       replaced, or 0 when nothing changed. */
    uint32_t UseLocalAddressTowards(uint32_t peer);

    /* Unlinks node from the circular list, frees the node, and decrements the count. The two helpers 0x580700 and 0x5806B0 do
     * exactly this (the original also writes the next node through an out pointer, which the body does not use). */
    static void EraseNode(NodeList *list, void *node);

    /* Erases every node of the circular list until it is empty. */
    static void DrainList(NodeList *list);

    /* Drains the list, then frees its sentinel and zeroes the head and count (the tail of the body, for the lists at +4 and
     * +0xB8). */
    static void FreeList(NodeList *list);

    /* The shared block at p: the byte before p counts the holders, 0 or 0xFF frees the block (at p-1), otherwise it is
     * decremented. */
    static void ReleaseShared(uint8_t *p);

    /* the global send block at 0xA31C28 (the record SendPacket fills and queues, see SendBlock) */
    static SendBlock &SendBlockInstance() { return reinterpret_cast<SendBlock &>(SWinsockLibrary::State().sendBlock); }
    /* 0x00A31B70: the timeout in ms that PollNodes adds to a node's stamp before the node is sent again */
    static uint32_t ResendNodeDelay() { return reinterpret_cast<const uint32_t &>(::config::ConfigVariables::Value(::config::ConfigVariable::NETWORK_ResendTimeout)); }

    /* the select fd set (0x57FB00): fd_set.fd_count at 0xA32480 and fd_set.fd_array at 0xA32484 */
    static uint32_t &FdCount() { return SWinsockLibrary::State().fdCount; }
    static uint32_t *FdItems() { return SWinsockLibrary::State().fdItems; }

    /* ---- data members: the offsets are the ones the original uses (each one is pinned by a static_assert below) ---- */

    NodeList    addressList;          /* +0x04: the list of the local addresses (CollectLocalAddresses appends, the walks read it) */
    uint32_t    localAddress;         /* +0x10: the address of the record copied from the last listed local address (ReturnDword10) */
    char        localText[0x9C];      /* +0x14: the text of that record (the dotted address), up to the flag */
    uint8_t     localFlag;            /* +0xB0: the flag byte of that record (node+0xA8 in its list node), set to 1 */
    uint8_t     unknownB1[3];
    uint32_t    currentKey;           /* +0xB4: stored by SetDwordB4, checked by IsListedOrCurrent */
    NodeList    resendList;           /* +0xB8: the queued packets awaiting an ack (SendPacket appends, the walks read it) */
    uint16_t    sendSequence;         /* +0xC4: the 10-bit sequence counter of SendPacket (wraps at 0x400) */
    uint8_t     unknownC6[2];
    uint32_t    localAddressCount;    /* +0xC8: the number of local addresses (CollectLocalAddresses, the last value stored) */
    uint8_t     messageFlag;          /* +0xCC: the flag of the message, stored by SetMessage (ReturnByteCC, StartWinsock) */
    uint8_t     unknownCD[3];
    msvc6::MsvcString message;        /* +0xD0: the message text (SetMessage stores it, CopyBufferTo copies it); ptr at +0xD4 */
    int         receiverCount;        /* +0xE0: the number of receiver sockets (OpenSockets stops at 0x20) */
    uint32_t    receiverSockets[0x20]; /* +0xE4: the receiver sockets */
    uint32_t    senderSocket;         /* +0x164: the sender socket */
    SockAddrIn  senderAddr;           /* +0x168: the sockaddr of the sender (bind, sendto, the ack target) */
    SockAddrIn  receivedFrom;         /* +0x178: the source of the last receive (recvfrom); ReturnDword17C reads its address */
    uint8_t     unknown188[4];
    uint32_t    sentCount18C;         /* +0x18C: a byte counter, grown by SendRecordTo and by the acks (its name is not known) */
    uint32_t    sentCount190;         /* +0x190: a byte counter, grown by SendRecordTo and by the acks (its name is not known) */
    uint8_t     unknown194[4];
    uint32_t    dword198;             /* +0x198: returned by ReturnDword198 (its use is not known) */
    uint32_t    receivedLength;       /* +0x19C: the length of the last received payload (ReturnDword19C) */
    char        textBuffer[0x400];    /* +0x1A0: the text buffer of the formatted errors and traces; its size runs up to +0x5A0 */
    uint32_t    decodedWords[0x100];  /* +0x5A0: the decoded payload of a compressed receive (the decoder writes bytes into it) */
    uint32_t    receiveHeader;        /* +0x9A0: the header dword of the received packet */
    uint8_t     receivePayload[0x800]; /* +0x9A4: the payload of the received packet */
    io::PackedEncoder *packedEncoder; /* +0x11A4: the encoder of the last compressed send */
    io::PackedDecoder *packedDecoder; /* +0x11A8: the decoder of the last compressed receive */
};
}

/* the thunks of the original's addresses (hooks). The slots 11 and 16 do not use their object: the thunk takes it as void *. */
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
void CC_THISCALL S4R_CSimpleNet_SendPacket(game::net::CSimpleNet *self, uint32_t argument, uint32_t port, const uint8_t *src, uint32_t len, uint32_t queued, uint32_t compress); /* 0x57FF80 */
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
void *CC_THISCALL S4R_CSimpleNet_Construct(game::net::CSimpleNet *self); /* 0x57EA30: placement new of the constructor, returns this */

static_assert(sizeof(game::net::CSimpleNet::SendBlock) == 0x812, "CSimpleNet::SendBlock is 0x812 bytes");
static_assert(offsetof(game::net::CSimpleNet::ResendNode, block) == 8, "ResendNode::block at +8");
static_assert(sizeof(game::net::CSimpleNet::AddressRecord) == 0xA4, "CSimpleNet::AddressRecord is 0xA4 bytes");
static_assert(offsetof(game::net::CSimpleNet::AddressRecord, listed) == 0xA0, "AddressRecord::listed at +0xA0");
static_assert(sizeof(game::net::CSimpleNet::AddressNode) == 0xAC, "CSimpleNet::AddressNode is 0xAC bytes");
static_assert(sizeof(game::net::CSimpleNet::NodeList) == 0xC, "CSimpleNet::NodeList is 0xC bytes");
static_assert(sizeof(game::net::CSimpleNet::SockAddrIn) == 0x10, "CSimpleNet::SockAddrIn is 0x10 bytes");
static_assert(sizeof(msvc6::MsvcString) == 0x10, "msvc6::MsvcString is 0x10 bytes");
static_assert(sizeof(game::net::CSimpleNet) == 0x11AC, "CSimpleNet: the block of CreateEngine is 0x11AC bytes");

static_assert(offsetof(game::net::CSimpleNet, addressList) == 0x04, "CSimpleNet::addressList at +0x04");
static_assert(offsetof(game::net::CSimpleNet, localAddress) == 0x10, "CSimpleNet::localAddress at +0x10");
static_assert(offsetof(game::net::CSimpleNet, localText) == 0x14, "CSimpleNet::localText at +0x14");
static_assert(offsetof(game::net::CSimpleNet, localFlag) == 0xB0, "CSimpleNet::localFlag at +0xB0");
static_assert(offsetof(game::net::CSimpleNet, currentKey) == 0xB4, "CSimpleNet::currentKey at +0xB4");
static_assert(offsetof(game::net::CSimpleNet, resendList) == 0xB8, "CSimpleNet::resendList at +0xB8");
static_assert(offsetof(game::net::CSimpleNet, sendSequence) == 0xC4, "CSimpleNet::sendSequence at +0xC4");
static_assert(offsetof(game::net::CSimpleNet, localAddressCount) == 0xC8, "CSimpleNet::localAddressCount at +0xC8");
static_assert(offsetof(game::net::CSimpleNet, messageFlag) == 0xCC, "CSimpleNet::messageFlag at +0xCC");
static_assert(offsetof(game::net::CSimpleNet, message) == 0xD0, "CSimpleNet::message at +0xD0");
static_assert(offsetof(game::net::CSimpleNet, receiverCount) == 0xE0, "CSimpleNet::receiverCount at +0xE0");
static_assert(offsetof(game::net::CSimpleNet, receiverSockets) == 0xE4, "CSimpleNet::receiverSockets at +0xE4");
static_assert(offsetof(game::net::CSimpleNet, senderSocket) == 0x164, "CSimpleNet::senderSocket at +0x164");
static_assert(offsetof(game::net::CSimpleNet, senderAddr) == 0x168, "CSimpleNet::senderAddr at +0x168");
static_assert(offsetof(game::net::CSimpleNet, receivedFrom) == 0x178, "CSimpleNet::receivedFrom at +0x178");
static_assert(offsetof(game::net::CSimpleNet, sentCount18C) == 0x18C, "CSimpleNet::sentCount18C at +0x18C");
static_assert(offsetof(game::net::CSimpleNet, sentCount190) == 0x190, "CSimpleNet::sentCount190 at +0x190");
static_assert(offsetof(game::net::CSimpleNet, dword198) == 0x198, "CSimpleNet::dword198 at +0x198");
static_assert(offsetof(game::net::CSimpleNet, receivedLength) == 0x19C, "CSimpleNet::receivedLength at +0x19C");
static_assert(offsetof(game::net::CSimpleNet, textBuffer) == 0x1A0, "CSimpleNet::textBuffer at +0x1A0");
static_assert(offsetof(game::net::CSimpleNet, decodedWords) == 0x5A0, "CSimpleNet::decodedWords at +0x5A0");
static_assert(offsetof(game::net::CSimpleNet, receiveHeader) == 0x9A0, "CSimpleNet::receiveHeader at +0x9A0");
static_assert(offsetof(game::net::CSimpleNet, receivePayload) == 0x9A4, "CSimpleNet::receivePayload at +0x9A4");
static_assert(offsetof(game::net::CSimpleNet, packedEncoder) == 0x11A4, "CSimpleNet::packedEncoder at +0x11A4");
static_assert(offsetof(game::net::CSimpleNet, packedDecoder) == 0x11A8, "CSimpleNet::packedDecoder at +0x11A8");

#endif
