/**
 * @file CSimpleNet.cpp
 * @brief game::net::CSimpleNet: the destructor body and the deleter.
 */

/*
 * CSimpleNet.cpp - the body (0x57F210) stores the vtable 0x6044AC, then for each receiver (count at +0xE0, pointers from
 * +0xE4) traces "Simplenet: Shutting down receiver socket %u" and calls the slots 0xA32478(socket, 2) and 0xA32470(socket).
 * It does the same for the pointer at +0x164. Then it drains the list at +0xB8 (sentinel +0xBC, count +0xC0) and the list at
 * +4 (sentinel +8, count +0xC), calls the slot 0xA32450, releases the shared block at +0xD4, and frees both sentinels.
 *
 * The original's EH frame (fs:[0] push and restore) only matters when an exception passes through; a destructor here does
 * not throw, so the frame is not reproduced. The slots 0xA32450, 0xA32470 and 0xA32478 are in .data and are filled at run
 * time, so they are called through IAT_PTR rather than named.
 *
 * The original has two more pop-and-erase loops, one on each list, placed after 0xA32450 and the shared-block release
 * (0x57F334 and 0x57F387). Each list was already drained of its nodes before that call, and nothing between the drain and
 * the loop inserts into a list, so both loops find an empty list and do nothing. The rebuild therefore runs each drain once,
 * in FreeList, which is the same effect.
 */
#include "engine/ExeImage.hpp"
#include "engine/IGuiEngine.hpp"
#include "s4.h"
#include "game/net/CSimpleNet.hpp"
#include "game/net/NetLog.hpp"
#include "io/PackedEncoder.hpp"
#include "io/PackedDecoder.hpp"
#include "msvc6_list.h"
#include "BBSupportImports.h"
#include "Win32Imports.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "game/net/SWinsockLibrary.hpp"

namespace game::net {

namespace {

/* the address that StoreAddressAndConvert keeps (0xA31C24; its use is not named) */
uint32_t &StoredAddress() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x00A31C24u)); }
/* the sockaddr that SendRecordTo fills (0xA32458): the family word, the port word and the address dword */
uint16_t &SendSockaddrFamily() { return GAME_VAR(uint16_t, EXE_ADDRESS(0x00A32458u)); }
uint16_t &SendSockaddrPort() { return GAME_VAR(uint16_t, EXE_ADDRESS(0x00A3245Au)); }
uint32_t &SendSockaddrAddress() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x00A3245Cu)); }

} /* namespace */

/* the vtable stored by the body (RTTI CSimpleNet) */
#define VTBL_CSimpleNet ((const void *)EXE_ADDRESS(0x006044AC))
/* BB_Support's trace function (level, format, ...) */
/* the runtime-filled slots: 0xA32478(s, 2) and 0xA32470(s) are called once per receiver, 0xA32450() once */
#define SIMPLENET_SLOT_A32478 ((void (CC_STDCALL *)(void *, int))IAT_PTR(EXE_ADDRESS(0x00A32478)))
#define SIMPLENET_SLOT_A32470 ((void (CC_STDCALL *)(void *))IAT_PTR(EXE_ADDRESS(0x00A32470)))
#define SIMPLENET_SLOT_A32450 ((void (CC_STDCALL *)(void))IAT_PTR(EXE_ADDRESS(0x00A32450)))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))
void CSimpleNet::EraseNode(NodeList *list, void *nodev)
{
    uint8_t *node = static_cast<uint8_t *>(nodev);
    void *next = *reinterpret_cast<void **>(node);
    void *prev = *reinterpret_cast<void **>(node + 4);
    /* unlink: prev->next = next; next->prev = prev */
    *reinterpret_cast<void **>(prev) = next;
    *reinterpret_cast<void **>(static_cast<uint8_t *>(next) + 4) = prev;
    OPERATOR_DELETE(node);
    list->count--;
}

void CSimpleNet::DrainList(NodeList *list)
{
    void *sentinel = list->sentinel;
    void *node = *reinterpret_cast<void **>(sentinel);
    while (node != sentinel) {
        void *next = *reinterpret_cast<void **>(node);
        EraseNode(list, node);
        node = next;
    }
}

void CSimpleNet::FreeList(NodeList *list)
{
    DrainList(list);
    /* the sentinel is freed without a null test in the original; operator delete takes a null pointer */
    OPERATOR_DELETE(list->sentinel);
    list->sentinel = NULL;
    list->count = 0;
}

void CSimpleNet::ReleaseShared(uint8_t *p)
{
    uint8_t c = p[-1];
    if (c == 0 || c == 0xFF)
        OPERATOR_DELETE(p - 1);
    else
        p[-1] = static_cast<uint8_t>(c - 1);
}

void CSimpleNet::DestructBody()
{
    vtable = VTBL_CSimpleNet;

    /* each receiver is traced and closed */
    for (int i = 0; i < receiverCount; i++) {
        void *s = reinterpret_cast<void *>(receiverSockets[i]);
        BBSupportTracePrintF(1, "Simplenet: Shutting down receiver socket %u", i);
        SIMPLENET_SLOT_A32478(s, 2);
        SIMPLENET_SLOT_A32470(s);
    }
    void *s164 = reinterpret_cast<void *>(senderSocket);
    SIMPLENET_SLOT_A32478(s164, 2);
    SIMPLENET_SLOT_A32470(s164);

    /* the lists: the one at +0xB8 and the one at +4 are drained (their nodes erased) */
    DrainList(&resendList);
    DrainList(&addressList);

    SIMPLENET_SLOT_A32450();

    /* the shared block of the message (its buffer at +0xD4) is released, then the pointer and two counters are cleared */
    if (message.ptr)
        ReleaseShared(reinterpret_cast<uint8_t *>(message.ptr));
    message.ptr = nullptr;
    message.len = 0;
    message.res = 0;

    /* the sentinels of both lists are freed and their heads and counts cleared */
    FreeList(&resendList);
    FreeList(&addressList);
}

void CSimpleNet::Delete()
{
    DestructBody();
    OPERATOR_DELETE(this);
}

} /* namespace game::net */

using game::net::CSimpleNet;

void CC_THISCALL S4R_CSimpleNet_DestructBody(CSimpleNet *self)
{
    self->DestructBody();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CSimpleNet_Delete(CSimpleNet *self)
{
    /* the original tests this for null (test esi,esi) before it runs the body and frees the object */
    if (self)
        self->Delete();
    S4R_NO_TAIL_JUMP();
}

uint32_t CSimpleNet::ReturnDword10()
{
    return localAddress;
}

uint32_t CSimpleNet::UseLocalAddressTowards(uint32_t peer)
{
    /* connect on a datagram socket sends nothing: it only binds the socket to the route's address */
    using ConnectFunction = int(CC_STDCALL *)(uint32_t, const void *, int);
    using NameFunction = int(CC_STDCALL *)(uint32_t, void *, int *);
    using SocketFunction = uint32_t(CC_STDCALL *)(int, int, int);
    using CloseFunction = int(CC_STDCALL *)(uint32_t);
    const HMODULE library = GetModuleHandleA("ws2_32.dll");
    if (library == nullptr || peer == 0)
        return 0;
    const auto openSocket = reinterpret_cast<SocketFunction>(GetProcAddress(library, "socket"));
    const auto connectSocket = reinterpret_cast<ConnectFunction>(GetProcAddress(library, "connect"));
    const auto socketName = reinterpret_cast<NameFunction>(GetProcAddress(library, "getsockname"));
    const auto closeSocket = reinterpret_cast<CloseFunction>(GetProcAddress(library, "closesocket"));

    const uint32_t socket = openSocket(2, 2, 0);
    if (socket == 0xFFFFFFFFu)
        return 0;
    /* sockaddr_in: family, port 0xC21 in network order, address, 8 zero bytes */
    uint8_t target[0x10] = {2, 0, 0x0C, 0x21};
    __builtin_memcpy(target + 4, &peer, 4);
    uint8_t name[0x10] = {};
    int nameLength = sizeof(name);
    const bool routed = connectSocket(socket, target, sizeof(target)) == 0 && socketName(socket, name, &nameLength) == 0;
    closeSocket(socket);
    if (!routed)
        return 0;

    uint32_t route = 0;
    __builtin_memcpy(&route, name + 4, 4);
    if (route == localAddress)
        return 0;
    /* only an address the game listed (it has a receiver socket); a node's record starts at +8, its address first */
    uint8_t *const sentinel = static_cast<uint8_t *>(addressList.sentinel);
    for (uint8_t *node = *reinterpret_cast<uint8_t **>(sentinel); node != sentinel; node = *reinterpret_cast<uint8_t **>(node)) {
        if (*reinterpret_cast<uint32_t *>(node + 8) != route)
            continue;
        const uint32_t previous = localAddress;
        __builtin_memcpy(&localAddress, node + 8, 0xA4);
        senderAddr.address = route;
        S4R_Trace("SimpleNet: local address %s is used to reach the other player", CallStoreAddressAndConvert(route));
        return previous;
    }
    return 0;
}

uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword10(CSimpleNet *self)
{
    const uint32_t result = self->ReturnDword10();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CSimpleNet::ReturnDword17C()
{
    return receivedFrom.address;
}

uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword17C(CSimpleNet *self)
{
    const uint32_t result = self->ReturnDword17C();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CSimpleNet::ReturnDword19C()
{
    return receivedLength;
}

uint8_t CSimpleNet::ReturnByteCC()
{
    return messageFlag;
}

uint8_t CC_THISCALL S4R_CSimpleNet_ReturnByteCC(CSimpleNet *self)
{
    const uint8_t result = self->ReturnByteCC();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword19C(CSimpleNet *self)
{
    const uint32_t result = self->ReturnDword19C();
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CSimpleNet::StoreAddressAndConvert(uint32_t address)
{
    StoredAddress() = address;
    return reinterpret_cast<void *(CC_STDCALL *)(uint32_t)>(SWinsockLibrary::InetNtoa())(address);
}

/* self (ecx) is not used by the original; the stack argument is the address */
void *CC_THISCALL S4R_CSimpleNet_StoreAddressAndConvert(void *self, uint32_t address)
{
    void *const result = CSimpleNet::StoreAddressAndConvert(address);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the Winsock inet_addr pointer (resolved at runtime; stored at 0xA32588) */
#define S4R_WINSOCK_inet_addr ((uint32_t (CC_STDCALL *)(const char *))IAT_PTR(EXE_ADDRESS(0x00A32588)))

uint32_t CSimpleNet::ConvertAddressString(uint32_t unused1, const char *text, uint32_t unused2, uint32_t unused3)
{
    (void)unused1;
    (void)unused2;
    (void)unused3;
    const char *const buffer = text ? text : MsvcString_Nullstr;
    const uint32_t result = S4R_WINSOCK_inet_addr(buffer);
    if (text)
        ReleaseShared(reinterpret_cast<uint8_t *>(const_cast<char *>(text)));
    return result;
}

/* self (ecx) is not used by the original; the stack arguments are the two ignored words, the string and the last word */
uint32_t CC_THISCALL S4R_CSimpleNet_ConvertAddressString(void *self, uint32_t unused1, const char *text, uint32_t unused2, uint32_t unused3)
{
    const uint32_t result = CSimpleNet::ConvertAddressString(unused1, text, unused2, unused3);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* MSVCP60 imports used by CopyBufferTo that msvc6_string.h does not define (names as in the library) */

msvc6::MsvcString *CSimpleNet::CopyBufferTo(msvc6::MsvcString *out)
{
    msvc6::MsvcString *const src = &message;

    /* out takes the allocator byte of the source and is cleared (this happens before the source length is read) */
    out->allocator = *reinterpret_cast<uint8_t *>(src);
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;

    const unsigned npos = MSVCP60_npos;
    const unsigned n = (npos < src->len) ? npos : src->len;

    if (out == src) {
        /* the source is now empty, so n is 0 and the erase branch below cannot run in practice */
        if (n > 0) {
            msvcp_xran();
        }
        msvcp_string_split(out);
        const unsigned rest = out->len - n;
        const unsigned count = (rest < npos) ? rest : npos;
        if (count > 0) {
            crt_memmove(out->ptr + n, out->ptr + n + count, out->len - count);
            const unsigned newLen = out->len - count;
            if (MSVCP60_Grow(out, newLen, false)) {
                msvcp_string_eos(out, newLen);
            }
        }
        msvcp_string_split(out);
        return out;
    }

    /* a whole, non-empty source whose buffer count is below 0xFE is shared (refcount + 1) */
    if (n > 0 && n == src->len) {
        const char *buffer = src->ptr ? src->ptr : MsvcString_Nullstr;
        if (static_cast<uint8_t>(buffer[-1]) < 0xFE) {
            MSVCP60_Tidy(out, true);
            buffer = src->ptr ? src->ptr : MsvcString_Nullstr;
            out->ptr = const_cast<char *>(buffer);
            out->len = src->len;
            out->res = src->res;
            ++*reinterpret_cast<uint8_t *>(const_cast<char *>(buffer) - 1);
            return out;
        }
    }

    /* otherwise out grows to n bytes and gets a copy, then the terminator */
    if (MSVCP60_Grow(out, n, true)) {
        const char *buffer = src->ptr ? src->ptr : MsvcString_Nullstr;
        crt_memmove(out->ptr, buffer, n);
        out->len = n;
        static_cast<char *>(out->ptr)[n] = 0;
    }
    return out;
}

msvc6::MsvcString *CC_THISCALL S4R_CSimpleNet_CopyBufferTo(CSimpleNet *self, msvc6::MsvcString *out)
{
    msvc6::MsvcString *const result = self->CopyBufferTo(out);
    S4R_NO_TAIL_JUMP();
    return result;
}

msvc6::MsvcString *CSimpleNet::CopyEmbeddedTextTo(msvc6::MsvcString *out)
{
    /* out's allocator byte takes the low byte of out's own address (the original stores that stack value, never read) */
    out->allocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(out));
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;

    const char *const text = localText;
    uint32_t n = 0;
    while (text[n] != 0) {
        ++n;
    }
    if (n > 0xFFFFFFFDu) {
        msvcp_xlen();
    }

    MSVCP60_Tidy(out, true);
    if (n > 0) {
        msvcp_string_copy_buffer(out, n);
        crt_memmove(out->ptr, text, n);
        out->len = n;
        static_cast<char *>(out->ptr)[n] = 0;
    }
    return out;
}

msvc6::MsvcString *CC_THISCALL S4R_CSimpleNet_CopyEmbeddedTextTo(CSimpleNet *self, msvc6::MsvcString *out)
{
    msvc6::MsvcString *const result = self->CopyEmbeddedTextTo(out);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CSimpleNet::SetMessage(const char *text, bool flag)
{
    /* the temporary string holds a copy of the text */
    msvc6::MsvcString tmp;
    tmp.allocator = 0;
    tmp.ptr = nullptr;
    tmp.len = 0;
    tmp.res = 0;
    uint32_t n = 0;
    while (text[n] != 0) {
        ++n;
    }
    if (MSVCP60_Grow(&tmp, n, true)) {
        crt_memmove(tmp.ptr, text, n);
        tmp.len = n;
        static_cast<char *>(tmp.ptr)[n] = 0;
    }

    /* the message (+0xD0) takes the temporary: the first min(npos, length) bytes */
    const uint32_t npos = MSVCP60_npos;
    const uint32_t m = (npos < tmp.len) ? npos : tmp.len;
    msvc6::MsvcString *const out = &message;
    const char *const buffer = tmp.ptr ? tmp.ptr : MsvcString_Nullstr;
    if (m > 0 && m == tmp.len && static_cast<uint8_t>(buffer[-1]) < 0xFE) {
        MSVCP60_Tidy(out, true);
        const char *const shared = tmp.ptr ? tmp.ptr : MsvcString_Nullstr;
        out->ptr = const_cast<char *>(shared);
        out->len = tmp.len;
        out->res = tmp.res;
        ++*reinterpret_cast<uint8_t *>(const_cast<char *>(shared) - 1);
    } else if (MSVCP60_Grow(out, m, true)) {
        const char *const src = tmp.ptr ? tmp.ptr : MsvcString_Nullstr;
        crt_memmove(out->ptr, src, m);
        msvcp_string_eos(out, m);
    }

    if (tmp.ptr) {
        ReleaseShared(reinterpret_cast<uint8_t *>(tmp.ptr));
    }
    messageFlag = flag ? 1 : 0;
}

void CC_THISCALL S4R_CSimpleNet_SetMessage(CSimpleNet *self, const char *text, bool flag)
{
    self->SetMessage(text, flag);
    S4R_NO_TAIL_JUMP();
}

void CSimpleNet::SetMessageLiteral()
{
    SetMessage(engine::IGuiEngine::EmptyText(), false);
}

void CC_THISCALL S4R_CSimpleNet_SetMessageLiteral(CSimpleNet *self)
{
    self->SetMessageLiteral();
    S4R_NO_TAIL_JUMP();
}

/* WSAStartup, through the runtime-filled slot 0xA3246C (stdcall, two arguments) */
#define SIMPLENET_WSASTARTUP ((int (CC_STDCALL *)(uint32_t, void *))IAT_PTR(EXE_ADDRESS(0x00A3246C)))

/* SetMessage through vtable slot 21 (0x6044AC + 0x54), as the original calls it */
static void SimpleNetSetMessageSlot21(CSimpleNet *self, const char *text, bool flag)
{
    void *const fn = (*reinterpret_cast<void *const *const *>(self))[21];
    reinterpret_cast<void (CC_THISCALL *)(CSimpleNet *, const char *, bool)>(fn)(self, text, flag);
}

int CSimpleNet::StartWinsock()
{
    uint8_t wsadata[0x190];
    BBSupportTracePrintF(1, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664F60)), 1, 1);
    const int err = SIMPLENET_WSASTARTUP(0x101, wsadata);

    /* WSAEINPROGRESS 10036, WSAEPROCLIM 10067, WSASYSNOTREADY 10091, WSAVERNOTSUPPORTED 10092 */
    const uint32_t index = static_cast<uint32_t>(err) - 10036u;
    if (index == 0) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664EB8)), true);
    } else if (index == 31) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664ED4)), true);
    } else if (index == 55) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664F4C)), true);
    } else if (index == 56) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664F20)), true);
    }

    /* the version bytes: the high byte is the first vararg, as the original pushes it first */
    BBSupportTracePrintF(1, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664E90)), static_cast<int>(wsadata[1]), static_cast<int>(wsadata[0]));
    BBSupportTracePrintF(1, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664E7C)), reinterpret_cast<const char *>(&wsadata[4]));
    BBSupportTracePrintF(1, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664E7C)), reinterpret_cast<const char *>(&wsadata[0x105]));
    return messageFlag == 0 ? 1 : 0;
}

int CC_THISCALL S4R_CSimpleNet_StartWinsock(CSimpleNet *self)
{
    const int result = self->StartWinsock();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x580170 (vtable slot 5), see CSimpleNet.hpp */

bool CSimpleNet::PollNodes()
{
    typedef bool (CC_THISCALL *CheckFn)(void *, uint32_t *);
    typedef void *(CC_THISCALL *ConvertFn)(void *, uint32_t);

    if (resendList.count == 0) {
        return true;
    }
    const uint32_t now = winapi::winmm::timeGetTime();
    uint8_t *head = static_cast<uint8_t *>(resendList.sentinel);
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(head);
    if (node == head) {
        return true;
    }
    for (;;) {
        uint32_t *const stamp = reinterpret_cast<uint32_t *>(node + 8);
        if (static_cast<uint32_t>(*stamp + ResendNodeDelay()) < now) {
            *reinterpret_cast<uint32_t *>(node + 0xC) += 1;
            *stamp = now;
            const CheckFn check = reinterpret_cast<CheckFn>((*reinterpret_cast<void *const *const *>(this))[0x48 / 4]);
            if (!check(this, stamp)) {
                return false;
            }
            const uint32_t count = *reinterpret_cast<uint32_t *>(node + 0xC);
            const ConvertFn convert = reinterpret_cast<ConvertFn>((*reinterpret_cast<void *const *const *>(this))[0x2C / 4]);
            const char *const text = static_cast<const char *>(convert(this, *reinterpret_cast<uint32_t *>(node + 0x10)));
            const uint32_t bits = (*reinterpret_cast<uint32_t *>(node + 0x16) >> 2) & 0x3FF;
            const uint32_t word = *reinterpret_cast<uint16_t *>(node + 0x1A);
            S4R_Trace(reinterpret_cast<const char *>(EXE_ADDRESS(0x006652CC)), bits, word, text, count);
        }
        node = *reinterpret_cast<uint8_t *const *>(node);
        head = static_cast<uint8_t *>(resendList.sentinel);
        if (node == head) {
            return true;
        }
    }
}

bool CC_THISCALL S4R_CSimpleNet_PollNodes(game::net::CSimpleNet *self)
{
    const bool result = self->PollNodes();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x57FB00 (vtable slot 6), see CSimpleNet.hpp */
#define S4R_WINSOCK_select ((int (CC_STDCALL *)(int, void *, void *, void *, void *))IAT_PTR(EXE_ADDRESS(0x00A3244C)))
#define S4R_SIMPLENET_WSAGetLastError ((int (CC_STDCALL *)(void))IAT_PTR(EXE_ADDRESS(0x00A31C20)))

bool CSimpleNet::SelectSockets(int which)
{
    winapi::winmm::timeGetTime();   /* called by the original, result unused */

    FdCount() = 0;
    if (which == -1) {
        const int n = receiverCount;
        for (int i = 0; i < n; ++i) {
            const uint32_t socket = receiverSockets[i];
            uint32_t k = 0;
            while (k < FdCount() && FdItems()[k] != socket) {
                ++k;
            }
            if (k == FdCount() && FdCount() < 0x40) {
                FdItems()[k] = socket;
                FdCount() += 1;
            }
        }
    } else {
        FdItems()[0] = receiverSockets[which];
        FdCount() = 1;
    }

    /* struct timeval { 0, 0 }: a zero timeout */
    int timeout[2] = {0, 0};
    const int result = S4R_WINSOCK_select(0, &FdCount(), 0, 0, timeout);
    if (result == -1) {
        char *const buf = textBuffer;
        const int error = S4R_SIMPLENET_WSAGetLastError();
        crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x006651F0)), error);
        ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(this))[0x54 / 4]))(this, buf, 1);
        return false;
    }
    winapi::winmm::timeGetTime();
    return result != 0;
}

bool CC_THISCALL S4R_CSimpleNet_SelectSockets(game::net::CSimpleNet *self, int which)
{
    const bool result = self->SelectSockets(which);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x57FF80 (vtable slot 8), see CSimpleNet.hpp */
#define S4R_WINSOCK_htons ((uint16_t (CC_STDCALL *)(uint32_t))IAT_PTR(EXE_ADDRESS(0x00A31C18)))
#define S4R_SIMPLENET_NEW(bytes) static_cast<uint8_t *>(msvc6::OperatorNew(bytes)) /* the game's operator new */

void CSimpleNet::SendPacket(uint32_t argument, uint32_t port, const uint8_t *src, uint32_t len, uint32_t queued, uint32_t compress)
{
    typedef void (CC_THISCALL *SendFn)(void *, void *);
    typedef msvc6::ListNode<SendBlock> Node;

    SendBlock &block = SendBlockInstance();

    block.tick = winapi::winmm::timeGetTime();
    block.zero = 0;
    block.arg = argument;
    block.port = S4R_WINSOCK_htons(port);

    /* the sequence counter goes into the header before it advances; it wraps at 0x400 */
    uint16_t &counter = sendSequence;
    uint32_t header = (static_cast<uint32_t>(counter) & 0x3FFu) << 2;
    const uint32_t queuedFlag = static_cast<uint8_t>(queued) != 0 ? 1u : 0u;
    header |= queuedFlag;
    counter = static_cast<uint16_t>(counter + 1);
    if (counter == 0x400) {
        counter = 0;
    }

    if (static_cast<uint8_t>(compress) != 0) {
        /* the packed path: at most 0x400 bytes, through a buffer with 0x20 zero bytes after them (the encoder may read on) */
        const uint32_t n = len > 0x400 ? 0x400 : len;
        uint8_t buf[0x420];
        crt_memmove(buf, src, n);
        for (uint32_t i = 0; i < 0x20; ++i) {
            buf[n + i] = 0;
        }
        io::PackedEncoder *const ctx = io::S4R_PackedEncoder_New();
        packedEncoder = ctx;
        for (uint32_t i = 0; i < 0x800; ++i) {
            block.payload[i] = 0;
        }
        const unsigned packed = ctx->Block(block.payload, buf, n);
        io::S4R_PackedEncoder_Delete(ctx);
        header |= ((n & 0x3FFu) << 12) | ((packed & 0x3FFu) << 22);
    } else {
        /* the raw path: len bytes with no cap, and the stored length is len modulo 0x400 */
        crt_memmove(block.payload, src, len);
        header |= (len & 0x3FFu) << 22;
    }
    block.header = header;
    NetLog::Queued(argument, header, src, len);

    if (queuedFlag != 0) {
        Node *const head = reinterpret_cast<Node *>(resendList.sentinel);
        Node *const prev = head->prev;
        Node *const node = reinterpret_cast<Node *>(S4R_SIMPLENET_NEW(0x81C));
        node->next = head != nullptr ? head : node;
        node->prev = prev != nullptr ? prev : node;
        head->prev = node;
        Node *const back = node->prev;
        back->next = node;
        crt_memmove(&node->value, &block, sizeof(SendBlock));
        resendList.count += 1;
    }

    const SendFn send = reinterpret_cast<SendFn>((*reinterpret_cast<void *const *const *>(this))[0x48 / 4]);
    send(this, &block);
}

void CC_THISCALL S4R_CSimpleNet_SendPacket(game::net::CSimpleNet *self, uint32_t argument, uint32_t port, const uint8_t *src, uint32_t len, uint32_t queued, uint32_t compress)
{
    self->SendPacket(argument, port, src, len, queued, compress);
    S4R_NO_TAIL_JUMP();
}

/* the receive and the decoder: recvfrom (IAT 0xA32468, stdcall, six arguments) and sendto (IAT 0xA32590, stdcall, six arguments);
   the decoder 0x589230 creates its context (no arguments), 0x589250 decodes (five cdecl arguments), 0x589270 deletes it */
#define S4R_WINSOCK_recvfrom ((int (CC_STDCALL *)(uint32_t, void *, int, int, void *, int *))IAT_PTR(EXE_ADDRESS(0x00A32468)))
#define S4R_WINSOCK_sendto   ((int (CC_STDCALL *)(uint32_t, const void *, int, int, const void *, int))IAT_PTR(EXE_ADDRESS(0x00A32590)))

/* 0x57FC00 (thiscall, two stack arguments: the out pointers; ret 8; virtual slot 7; returns bool): see the header. The name is a guess.
   The ack word is 2 | (header & 0xFFC); the original's upper bits come from an uninitialized local and are not read by the receiver. */
bool CSimpleNet::ReceivePacket(uint32_t *data, uint32_t *length)
{
    *data = 0;
    *length = 0;

    for (int i = 0; i < receiverCount; ++i) {
        /* slot 6 (SelectSockets, 0x57FB00) with the index: the socket is ready when it returns true */
        const bool ready = ((bool (CC_THISCALL *)(void *, int))((*reinterpret_cast<void *const *const *>(this))[0x18 / 4]))(this, i);
        if (!ready)
            continue;

        const uint32_t sock = receiverSockets[i];
        int fromLen = 0x10;
        const int received = S4R_WINSOCK_recvfrom(sock, &receiveHeader, 0x804, 0, &receivedFrom, &fromLen);
        if (received == 0 || received == -1) {
            char *const buf = textBuffer;
            crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665218)), S4R_SIMPLENET_WSAGetLastError());
            ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(this))[0x54 / 4]))(this, buf, 1);
            return false;
        }

        const uint32_t header = receiveHeader;
        if ((header & 2u) != 0) {
            /* an ack packet: slot 20 gets its sequence, and the receive is done */
            NetLog::Ack("from", receivedFrom.address, header);
            ((void (CC_THISCALL *)(void *, uint32_t))((*reinterpret_cast<void *const *const *>(this))[0x50 / 4]))(this, (header >> 2) & 0x3FFu);
            return true;
        }

        if ((header & 0x3FF000u) != 0) {
            /* compressed: the length (bits 12-21) and the packed length (the receive minus the header) go to the decoder */
            const uint32_t n = (header >> 12) & 0x3FFu;
            uint32_t packedLen = static_cast<uint32_t>(received) - 4u;
            receivedLength = n;
            io::PackedDecoder *const ctx = S4R_PackedDecoder_New();
            packedDecoder = ctx;
            uint32_t *const out = decodedWords;
            for (int k = 0; k < 0x100; ++k)
                out[k] = 0;
            uint32_t nLocal = n;
            S4R_PackedDecoder_Core(ctx, reinterpret_cast<uint8_t *>(decodedWords), reinterpret_cast<int *>(&nLocal), receivePayload, reinterpret_cast<int *>(&packedLen));
            S4R_PackedDecoder_Delete(ctx);
            *data = reinterpret_cast<uint32_t>(decodedWords);
            *length = n;
        } else {
            /* raw: the payload, the length is the receive minus the header */
            *data = reinterpret_cast<uint32_t>(receivePayload);
            *length = static_cast<uint32_t>(received) - 4u;
            receivedLength = static_cast<uint32_t>(received) - 4u;
        }

        NetLog::Received(receivedFrom.address, header, reinterpret_cast<const uint8_t *>(*data), *length);

        if ((header & 1u) != 0) {
            /* the sender asked for an ack: a 2-byte word with the sequence bits, sent to the sender address */
            uint32_t ackWord = 2u | (header & 0xFFCu);
            senderAddr.port = S4R_WINSOCK_htons(0xC21);
            senderAddr.address = ((uint32_t (CC_THISCALL *)(void *))((*reinterpret_cast<void *const *const *>(this))[0x24 / 4]))(this);
            const int sent = S4R_WINSOCK_sendto(senderSocket, &ackWord, 2, 0, &senderAddr, 0x10);
            if (sent == -1) {
                char *const buf = textBuffer;
                crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665240)), S4R_SIMPLENET_WSAGetLastError());
                ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(this))[0x54 / 4]))(this, buf, 1);
                return false;
            }
            NetLog::Ack("to", senderAddr.address, header);
            /* two byte counters grow by the 2 bytes of the ack */
            sentCount18C += 2;
            sentCount190 += 2;
        }
    }
    return true;
}

bool CC_THISCALL S4R_CSimpleNet_ReceivePacket(game::net::CSimpleNet *self, uint32_t *data, uint32_t *length)
{
    const bool result = self->ReceivePacket(data, length);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4F69B0 (cdecl: the format, then its two arguments): S4R_Trace, the trace used by the message removal */
#define S4R_SIMPLENET_TRACE_MSG S4R_Trace
/* the same trace with only the text (the original pushes two arguments on this branch) */
#define S4R_SIMPLENET_TRACE_MSG_NONE S4R_Trace
/* the same trace with the format only */
#define S4R_SIMPLENET_TRACE_PLAIN S4R_Trace

/* 0x57FE70 (thiscall, one stack argument; ret 4; virtual slot 20; returns bool; the name is a guess) */
bool CSimpleNet::RemoveAcknowledged(uint32_t seq)
{
    if (resendList.count == 0)
        return true;

    uint8_t *const sentinel = static_cast<uint8_t *>(resendList.sentinel);
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(sentinel);
    const uint32_t want = seq & 0xFFFFu;
    while (node != sentinel) {
        /* the sequence is bits 2-11 of the dword at node+0x16 (inside the SendBlock header) */
        const uint32_t got = (*reinterpret_cast<const uint32_t *>(node + 0x16) >> 2) & 0x3FFu;
        if (got == want) {
            EraseNode(&resendList, node);
            return true;
        }
        node = *reinterpret_cast<uint8_t *const *>(node);
    }
    return false;
}

/* 0x57FEE0 (thiscall, one stack argument; ret 4; virtual slot 13; the name is a guess) */
void CSimpleNet::RemoveMessagesForAddress(uint32_t address)
{
    uint32_t removed = 0;
    if (resendList.count != 0) {
        uint8_t *const sentinel = static_cast<uint8_t *>(resendList.sentinel);
        uint8_t *node = *reinterpret_cast<uint8_t *const *>(sentinel);
        while (node != sentinel) {
            if (*reinterpret_cast<const uint32_t *>(node + 0x10) == address) {
                EraseNode(&resendList, node);
                ++removed;
                if (resendList.count == 0)
                    break;
                /* after a removal the scan starts again from the first node */
                node = *reinterpret_cast<uint8_t *const *>(sentinel);
            } else {
                node = *reinterpret_cast<uint8_t *const *>(node);
            }
        }
    }

    /* the text comes from slot 11 (+0x2C) with the address */
    const char *const text = ((const char *(CC_THISCALL *)(void *, uint32_t))((*reinterpret_cast<void *const *const *>(this))[0x2C / 4]))(this, address);
    if (removed != 0)
        S4R_SIMPLENET_TRACE_MSG("SimpleNet.cpp: Removed %d msgs for IP %s!", static_cast<int>(removed), text);
    else
        S4R_SIMPLENET_TRACE_MSG_NONE("SimpleNet.cpp: No msgs could be removed for IP %s!", text);
}

bool CC_THISCALL S4R_CSimpleNet_RemoveAcknowledged(game::net::CSimpleNet *self, uint32_t seq)
{
    const bool result = self->RemoveAcknowledged(seq);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CSimpleNet_RemoveMessagesForAddress(game::net::CSimpleNet *self, uint32_t address)
{
    self->RemoveMessagesForAddress(address);
    S4R_NO_TAIL_JUMP();
}

/* 0x57ED90 (thiscall, no arguments; virtual slot 12; the name is a guess): a getter of the dword at +0x198 */
uint32_t CSimpleNet::ReturnDword198()
{
    return dword198;
}

uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword198(game::net::CSimpleNet *self)
{
    const uint32_t r = self->ReturnDword198();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x57EE70 (thiscall, one stack argument; ret 4; virtual slot 17; the name is a guess): a setter of the dword at +0xB4 */
void CSimpleNet::SetDwordB4(uint32_t value)
{
    currentKey = value;
}

void CC_THISCALL S4R_CSimpleNet_SetDwordB4(game::net::CSimpleNet *self, uint32_t value)
{
    self->SetDwordB4(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x57EDA0 (thiscall, no arguments; plain ret; virtual slot 14; the name comes from the trace text) */
void CSimpleNet::ClearResendList()
{
    S4R_SIMPLENET_TRACE_PLAIN(reinterpret_cast<const char *>(EXE_ADDRESS(0x00664E2C)));
    if (resendList.count != 0)
        DrainList(&resendList);
}

void CC_THISCALL S4R_CSimpleNet_ClearResendList(game::net::CSimpleNet *self)
{
    self->ClearResendList();
    S4R_NO_TAIL_JUMP();
}

/* 0x5805B0 (thiscall, one stack argument; ret 4; virtual slot 15; the name is a guess) */
bool CSimpleNet::IsListedOrCurrent(uint32_t key)
{
    if (addressList.count != 0) {
        uint8_t *const sentinel = static_cast<uint8_t *>(addressList.sentinel);
        uint8_t *node = *reinterpret_cast<uint8_t *const *>(sentinel);
        while (node != sentinel) {
            if (*reinterpret_cast<const uint32_t *>(node + 0x8) == key)
                return true;
            node = *reinterpret_cast<uint8_t *const *>(node);
        }
    }
    return currentKey != 0 && key == currentKey;
}

bool CC_THISCALL S4R_CSimpleNet_IsListedOrCurrent(game::net::CSimpleNet *self, uint32_t key)
{
    const bool result = self->IsListedOrCurrent(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* KERNEL32 OutputDebugStringA (IAT 0x5C138C, stdcall, one argument) */

/* 0x5804C0 (thiscall, one stack argument; ret 4; virtual slot 19; returns bool; the name is a guess) */
bool CSimpleNet::SendRecordTo(const uint8_t *record)
{
    /* the sockaddr at 0xA32458: family 2, the port word of the record (stored as it is), the address dword of the record */
    SendSockaddrFamily() = 2;
    SendSockaddrPort() = *reinterpret_cast<const uint16_t *>(record + 0xC);
    SendSockaddrAddress() = *reinterpret_cast<const uint32_t *>(record + 8);

    const uint32_t header = *reinterpret_cast<const uint32_t *>(record + 0xE);
    const uint32_t len = (header >> 22) + 4u;
    const int sent = S4R_WINSOCK_sendto(senderSocket, record + 0xE, static_cast<int>(len), 0,
                                        static_cast<const void *>(&SendSockaddrFamily()), 0x10);
    NetLog::Wire(*reinterpret_cast<const uint32_t *>(record + 8), header, len, sent);
    if (sent == -1) {
        char *const buf = textBuffer;
        crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x006654D0)), S4R_SIMPLENET_WSAGetLastError());
        winapi::kernel32::OutputDebugStringA(buf);
        ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(this))[0x54 / 4]))(this, buf, 1);
        return false;
    }

    /* the counter at +0x190 grows by the length; +0x18C grows by it too, and a compressed header adjusts it */
    sentCount190 += len;
    uint32_t c18C = sentCount18C + len;
    if ((header & 0x3FF000u) != 0)
        c18C = ((header >> 12) & 0x3FFu) - (header >> 22) + c18C;
    sentCount18C = c18C;
    return true;
}

bool CC_THISCALL S4R_CSimpleNet_SendRecordTo(game::net::CSimpleNet *self, const uint8_t *record)
{
    const bool result = self->SendRecordTo(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the imports of the broadcast path (stdcall): bind (IAT 0xA31C10), getsockname (0xA32448), setsockopt (0xA32444), socket
   (0xA32594), shutdown (0xA32478), closesocket (0xA32470) */
#define S4R_WINSOCK_bind ((int (CC_STDCALL *)(uint32_t, const void *, int))IAT_PTR(EXE_ADDRESS(0x00A31C10)))
#define S4R_WINSOCK_getsockname ((int (CC_STDCALL *)(uint32_t, void *, int *))IAT_PTR(EXE_ADDRESS(0x00A32448)))
#define S4R_WINSOCK_setsockopt ((int (CC_STDCALL *)(uint32_t, int, int, const void *, int))IAT_PTR(EXE_ADDRESS(0x00A32444)))
#define S4R_WINSOCK_socket ((uint32_t (CC_STDCALL *)(int, int, int))IAT_PTR(EXE_ADDRESS(0x00A32594)))
#define S4R_WINSOCK_shutdown ((int (CC_STDCALL *)(uint32_t, int))IAT_PTR(EXE_ADDRESS(0x00A32478)))
#define S4R_WINSOCK_closesocket ((int (CC_STDCALL *)(uint32_t))IAT_PTR(EXE_ADDRESS(0x00A32470)))
/* the trace (fmt, text) and the slot calls used by the broadcast path */
#define S4R_SN_SLOT19_CALL(self, rec) ((bool (CC_THISCALL *)(void *, const uint8_t *))((*reinterpret_cast<void *const *const *>(self))[0x4C / 4]))((self), (rec))
#define S4R_SN_SLOT21_CALL(self, text) ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(self))[0x54 / 4]))((self), (text), 1)

/* 0x580210 (thiscall, one stack argument; ret 4; virtual slot 18; returns bool; the name is from its "Broadcast" texts) */
bool CSimpleNet::SendBroadcastOverNodes(const uint8_t *record)
{
    senderAddr.family = 2;
    senderAddr.port = 0;
    if (*reinterpret_cast<const uint32_t *>(record + 8) != 0xFFFFFFFFu)
        return S4R_SN_SLOT19_CALL(this, record);

    bool ok = true;
    uint8_t *const sentinel = static_cast<uint8_t *>(addressList.sentinel);
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(sentinel);
    if (node == sentinel)
        return ok;
    char *const buf = textBuffer;
    for (;;) {
        const uint32_t nodeAddr = *reinterpret_cast<const uint32_t *>(node + 0x8);
        const char *const nodeText = reinterpret_cast<const char *>(node + 0xC);
        senderAddr.address = nodeAddr;
        if (S4R_WINSOCK_bind(senderSocket, &senderAddr, 0x10) == -1) {
            crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x0066549C)), nodeText, S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(this, buf);
            ok = false;
        }
        int addrLen = 0x10;
        if (S4R_WINSOCK_getsockname(senderSocket, &senderAddr, &addrLen) == -1) {
            crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665460)), nodeText, S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(this, buf);
        }
        const uint32_t boundAddr = senderAddr.address;
        S4R_SIMPLENET_TRACE_MSG_NONE(reinterpret_cast<const char *>(boundAddr != nodeAddr ? EXE_ADDRESS(0x006653DC) : EXE_ADDRESS(0x00665424)), nodeText);

        if (!S4R_SN_SLOT19_CALL(this, record))
            ok = false;
        if (!ok)
            S4R_SIMPLENET_TRACE_MSG_NONE(reinterpret_cast<const char *>(EXE_ADDRESS(0x006653A0)), nodeText);

        if (S4R_WINSOCK_shutdown(senderSocket, 2) == -1) {
            crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665368)), nodeText, S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(this, buf);
            ok = false;
        }
        S4R_WINSOCK_closesocket(senderSocket);
        const uint32_t newSock = S4R_WINSOCK_socket(2, 2, 0);
        senderSocket = newSock;
        if (static_cast<int>(newSock) == -1) {
            crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665338)), nodeText, S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(this, buf);
            ok = false;
        }

        int one = 1;
        if (S4R_WINSOCK_setsockopt(senderSocket, 0xFFFF, 0x20, &one, 4) == -1) {
            crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x0066530C)), S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(this, buf);
            return false;
        }
        int one2 = 1;
        if (S4R_WINSOCK_setsockopt(senderSocket, 0xFFFF, 4, &one2, 4) == -1) {
            crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x0066530C)), S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(this, buf);
            return false;
        }

        node = *reinterpret_cast<uint8_t *const *>(node);
        if (node == sentinel)
            return ok;
    }
}

bool CC_THISCALL S4R_CSimpleNet_SendBroadcastOverNodes(game::net::CSimpleNet *self, const uint8_t *record)
{
    const bool result = self->SendBroadcastOverNodes(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the imports of the local address setup (stdcall): gethostname (IAT 0xA32474) and gethostbyname (IAT 0xA31C14), and
   _mbscmp (MSVCRT, cdecl, IAT 0x5C16E4). closesocket, bind, socket, setsockopt, getsockname are defined above */
#define S4R_WINSOCK_gethostname   ((int (CC_STDCALL *)(char *, int))IAT_PTR(EXE_ADDRESS(0x00A32474)))
#define S4R_WINSOCK_gethostbyname ((uint8_t *(CC_STDCALL *)(const char *))IAT_PTR(EXE_ADDRESS(0x00A31C14)))

/* 0x57F520 (vtable slot 24; thiscall, no stack argument; plain ret; returns bool; the name is a guess). Creates a temporary
   UDP socket, reads the host name and its addresses, and appends one node per address to the list at +8 (count at +0xC),
   at most 0x20 addresses. A node is 0xAC bytes: the next and previous pointers, then the 0xA4-byte record (the address at
   +0, its text at +4, the byte 1 at +0xA0). The record is also copied to this+0x10 and the sender address to +0x16C.
   The original's other record bytes are stack garbage; here they are zero.
   bug of the original kept: the temporary socket is not closed on the two error returns after it was created. */
bool CSimpleNet::CollectLocalAddresses()
{
    char *const buf = textBuffer;

    const uint32_t tempSocket = S4R_WINSOCK_socket(2, 2, 0);
    if (tempSocket == 0xFFFFFFFFu) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665018)), true); /* Unable to create temporary socket! */
        return false;
    }
    char hostName[0x100];
    if (S4R_WINSOCK_gethostname(hostName, 0x100) == -1) {
        crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664FEC)), S4R_SIMPLENET_WSAGetLastError());
        SimpleNetSetMessageSlot21(this, buf, true);
        return false;
    }
    uint8_t *const hostEntry = S4R_WINSOCK_gethostbyname(hostName);
    if (hostEntry == nullptr) {
        crt_sprintf(buf, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664FC0)), S4R_SIMPLENET_WSAGetLastError());
        SimpleNetSetMessageSlot21(this, buf, true);
        return false;
    }
    /* struct hostent: h_addr_list is at +0xC */
    char **const addrList = *reinterpret_cast<char ***>(hostEntry + 0xC);

    uint32_t i = 0;
    for (; i < 0x20; ++i) {
        if (addrList[i] == nullptr)
            break;
        uint8_t record[0xA4] = {};
        const uint32_t ip = *reinterpret_cast<const uint32_t *>(addrList[i]);
        *reinterpret_cast<uint32_t *>(record) = ip;
        *reinterpret_cast<void **>(record + 0x18) = nullptr;
        *reinterpret_cast<uint32_t *>(record + 0x1C) = 0xFFFFFFFFu;
        record[0x20] = 0;
        record[0xA0] = 1;

        /* the text is copied with its terminator into record+4 */
        const char *const text = CallStoreAddressAndConvert(ip);
        uint32_t n = 0;
        while (text[n] != 0)
            ++n;
        __builtin_memcpy(record + 4, text, n + 1);

        /* the original converts the address a second time for the trace */
        BBSupportTracePrintF(1, reinterpret_cast<const char *>(EXE_ADDRESS(0x00664F9C)), CallStoreAddressAndConvert(ip)); /* Found local IP %s! */
        if (record[0xA0] == 0 || ip == 0 ||
            crt_mbscmp(reinterpret_cast<const char *>(record + 4), reinterpret_cast<const char *>(EXE_ADDRESS(0x00664F90))) == 0)
            continue; /* "127.0.0.1" is not listed */

        uint8_t *const sentinel = static_cast<uint8_t *>(addressList.sentinel);
        uint8_t *const tail = *reinterpret_cast<uint8_t **>(sentinel + 4);
        uint8_t *const node = static_cast<uint8_t *>(S4R_SIMPLENET_NEW(0xAC));
        uint8_t *const first = sentinel != nullptr ? sentinel : node;
        uint8_t *const last = tail != nullptr ? tail : node;
        *reinterpret_cast<uint8_t **>(node) = first;
        *reinterpret_cast<uint8_t **>(node + 4) = last;
        *reinterpret_cast<uint8_t **>(sentinel + 4) = node;
        uint8_t *const prev = *reinterpret_cast<uint8_t **>(node + 4);
        *reinterpret_cast<uint8_t **>(prev) = node;
        __builtin_memcpy(node + 8, record, 0xA4);
        addressList.count += 1;
        localAddressCount += 1; /* overwritten with i below */

        if (ip != 0x0100001Fu) {
            senderAddr.family = 2;
            senderAddr.address = ip;
            const uint16_t port = S4R_WINSOCK_htons(0xC21);
            senderAddr.port = port;
            __builtin_memcpy(&localAddress, record, 0xA4);
        }
    }
    S4R_WINSOCK_closesocket(tempSocket);
    localAddressCount = i;
    return messageFlag == 0;
}

bool CC_THISCALL S4R_CSimpleNet_CollectLocalAddresses(game::net::CSimpleNet *self)
{
    const bool result = self->CollectLocalAddresses();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x57F760 (vtable slot 25; thiscall, no stack argument; plain ret; returns bool; the name is a guess). For each node of the
   list at +8 whose flag byte (+0xA8) is set, it opens a socket into the receiver array at +0xE4 (count at +0xE0), binds it
   to the node's address on port 0xC21 and counts it. Then it opens the sender socket (+0x164) with SO_BROADCAST and
   SO_REUSEADDR and reads its address back.
   bug of the original kept: at a count of 0x20 the original jumps to the sentinel and then takes its next node, so the scan
   would start again from the first node (an endless loop). The list of CollectLocalAddresses holds at most 0x20 nodes, so
   that case cannot come up; the rebuild keeps the same jump. */
bool CSimpleNet::OpenSockets()
{
    receiverCount = 0;
    uint8_t *const sentinel = static_cast<uint8_t *>(addressList.sentinel);
    for (uint8_t *node = *reinterpret_cast<uint8_t **>(sentinel); node != sentinel; node = *reinterpret_cast<uint8_t **>(node)) {
        const uint32_t count = receiverCount;
        if (count == 0x20) {
            node = sentinel;
            continue;
        }
        if (node[0xA8] == 0)
            continue;

        const uint32_t receiver = S4R_WINSOCK_socket(2, 2, 0);
        receiverSockets[count] = receiver;
        if (receiver == 0xFFFFFFFFu) {
            SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x006651D4)), true); /* Unable to create socket! */
            BBSupportTracePrintF(3, reinterpret_cast<const char *>(EXE_ADDRESS(0x006651D4)));
            continue;
        }

        senderAddr.family = 2;
        senderAddr.port = S4R_WINSOCK_htons(0xC21);
        senderAddr.address = *reinterpret_cast<uint32_t *>(node + 8);
        if (S4R_WINSOCK_bind(receiver, &senderAddr, 0x10) == -1) {
            char *const failText = textBuffer;
            crt_sprintf(failText, reinterpret_cast<const char *>(EXE_ADDRESS(0x006651A0)),
                               reinterpret_cast<const char *>(node + 0xC), S4R_SIMPLENET_WSAGetLastError());
            SimpleNetSetMessageSlot21(this, failText, true);
            BBSupportTracePrintF(3, failText); /* the buffer is the format of the original's trace */
            continue;
        }

        const uint16_t portHost = S4R_WINSOCK_htons(senderAddr.port);
        const char *const text = CallStoreAddressAndConvert(senderAddr.address);
        BBSupportTracePrintF(1, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665170)), count, text, static_cast<int>(portHost));
        receiverCount = count + 1;
    }

    if (receiverCount == 0) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665140)), true); /* No Receiver socket ... */
        return false;
    }
    const uint32_t sender = S4R_WINSOCK_socket(2, 2, 0);
    senderSocket = sender;
    if (sender == 0xFFFFFFFFu) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665120)), true); /* Unable to create sender socket! */
        return false;
    }
    int one = 1;
    int one2 = 1;
    if (S4R_WINSOCK_setsockopt(sender, 0xFFFF, 0x20, &one, 4) == -1) { /* SO_BROADCAST */
        BBSupportTracePrintF(3, reinterpret_cast<const char *>(EXE_ADDRESS(0x006650E8)), S4R_SIMPLENET_WSAGetLastError());
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x006650D4)), true); /* SetSockOpt() failed */
    }
    if (S4R_WINSOCK_setsockopt(senderSocket, 0xFFFF, 4, &one2, 4) == -1) { /* SO_REUSEADDR */
        BBSupportTracePrintF(3, reinterpret_cast<const char *>(EXE_ADDRESS(0x0066509C)), S4R_SIMPLENET_WSAGetLastError());
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(EXE_ADDRESS(0x006650D4)), true);
    }

    senderAddr.port = S4R_WINSOCK_htons(0xC21);
    senderAddr.address = localAddress;
    /* the sockaddr of getsockname: family at +0, port at +2, address at +4, then 8 zero bytes */
    uint8_t name[0x10] = {};
    int nameLen = 0x10;
    if (S4R_WINSOCK_getsockname(senderSocket, name, &nameLen) == -1)
        BBSupportTracePrintF(3, reinterpret_cast<const char *>(EXE_ADDRESS(0x00665064)), S4R_SIMPLENET_WSAGetLastError());
    const uint16_t namePort = *reinterpret_cast<uint16_t *>(name + 2);
    const uint32_t nameAddr = *reinterpret_cast<uint32_t *>(name + 4);
    const uint16_t namePortHost = S4R_WINSOCK_htons(namePort);
    const char *const text = CallStoreAddressAndConvert(nameAddr);
    BBSupportTracePrintF(1, reinterpret_cast<const char *>(EXE_ADDRESS(0x0066503C)), text, static_cast<int>(namePortHost));
    return messageFlag == 0;
}

bool CC_THISCALL S4R_CSimpleNet_OpenSockets(game::net::CSimpleNet *self)
{
    const bool result = self->OpenSockets();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5806B0 and 0x580700 (thiscall; two stack arguments; ret 8): reads the node's next link into *out, then unlinks and frees
 * the node through EraseNode. The original writes the link through out after the free, as here. */
uint32_t *CC_THISCALL S4R_CSimpleNet_EraseNodeOut(void *list, uint32_t *out, void *node)
{
    const uint32_t next = *static_cast<uint32_t *>(node);
    game::net::CSimpleNet::EraseNode(static_cast<CSimpleNet::NodeList *>(list), node);
    *out = next;
    S4R_NO_TAIL_JUMP();
    return out;
}
