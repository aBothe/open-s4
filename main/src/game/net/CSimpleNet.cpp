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
#include "s4.h"
#include "game/net/CSimpleNet.hpp"
#include "io/PackedEncoder.hpp"
#include "io/PackedDecoder.hpp"
#include "msvc6_list.h"

namespace game::net {

/* the vtable stored by the body (RTTI CSimpleNet) */
#define VTBL_CSimpleNet ((const void *)0x006044AC)
/* BB_Support's trace function (level, format, ...) */
#define SIMPLENET_TRACE ((void (CC_CDECL *)(int, const char *, ...))IAT_PTR(0x005C1064))
/* the runtime-filled slots: 0xA32478(s, 2) and 0xA32470(s) are called once per receiver, 0xA32450() once */
#define SIMPLENET_SLOT_A32478 ((void (CC_STDCALL *)(void *, int))IAT_PTR(0x00A32478))
#define SIMPLENET_SLOT_A32470 ((void (CC_STDCALL *)(void *))IAT_PTR(0x00A32470))
#define SIMPLENET_SLOT_A32450 ((void (CC_STDCALL *)(void))IAT_PTR(0x00A32450))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))
/* the field at byte offset off of a CSimpleNet, with type T */
#define SN_FIELD(T, off) (*reinterpret_cast<T *>(reinterpret_cast<uint8_t *>(this) + (off)))

void CSimpleNet::EraseNode(void *list, void *nodev)
{
    uint8_t *node = static_cast<uint8_t *>(nodev);
    void *next = *reinterpret_cast<void **>(node);
    void *prev = *reinterpret_cast<void **>(node + 4);
    /* unlink: prev->next = next; next->prev = prev */
    *reinterpret_cast<void **>(prev) = next;
    *reinterpret_cast<void **>(static_cast<uint8_t *>(next) + 4) = prev;
    OPERATOR_DELETE(node);
    (*reinterpret_cast<int *>(static_cast<uint8_t *>(list) + 8))--;
}

void CSimpleNet::DrainList(void *list)
{
    void *sentinel = *reinterpret_cast<void **>(static_cast<uint8_t *>(list) + 4);
    void *node = *reinterpret_cast<void **>(sentinel);
    while (node != sentinel) {
        void *next = *reinterpret_cast<void **>(node);
        EraseNode(list, node);
        node = next;
    }
}

void CSimpleNet::FreeList(void *list)
{
    DrainList(list);
    uint8_t *l = static_cast<uint8_t *>(list);
    /* the sentinel is freed without a null test in the original; operator delete takes a null pointer */
    OPERATOR_DELETE(*reinterpret_cast<void **>(l + 4));
    *reinterpret_cast<void **>(l + 4) = NULL;
    *reinterpret_cast<int *>(l + 8) = 0;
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
    *reinterpret_cast<const void **>(this) = VTBL_CSimpleNet;

    /* each receiver is traced and closed */
    for (int i = 0; i < SN_FIELD(int, 0xE0); i++) {
        void *s = SN_FIELD(void *, 0xE4 + 4 * i);
        SIMPLENET_TRACE(1, "Simplenet: Shutting down receiver socket %u", i);
        SIMPLENET_SLOT_A32478(s, 2);
        SIMPLENET_SLOT_A32470(s);
    }
    void *s164 = SN_FIELD(void *, 0x164);
    SIMPLENET_SLOT_A32478(s164, 2);
    SIMPLENET_SLOT_A32470(s164);

    /* the lists: the one at +0xB8 and the one at +4 are drained (their nodes erased) */
    DrainList(reinterpret_cast<uint8_t *>(this) + 0xB8);
    DrainList(reinterpret_cast<uint8_t *>(this) + 4);

    SIMPLENET_SLOT_A32450();

    /* the shared block at +0xD4 is released, then the pointer and two counters are cleared */
    void *shared = SN_FIELD(void *, 0xD4);
    if (shared)
        ReleaseShared(static_cast<uint8_t *>(shared));
    SN_FIELD(void *, 0xD4) = NULL;
    SN_FIELD(void *, 0xD8) = NULL;
    SN_FIELD(void *, 0xDC) = NULL;

    /* the sentinels of both lists are freed and their heads and counts cleared */
    FreeList(reinterpret_cast<uint8_t *>(this) + 0xB8);
    FreeList(reinterpret_cast<uint8_t *>(this) + 4);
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
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x10);
}

uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword10(CSimpleNet *self)
{
    const uint32_t result = self->ReturnDword10();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CSimpleNet::ReturnDword17C()
{
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x17C);
}

uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword17C(CSimpleNet *self)
{
    const uint32_t result = self->ReturnDword17C();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CSimpleNet::ReturnDword19C()
{
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x19C);
}

uint8_t CSimpleNet::ReturnByteCC()
{
    return *(reinterpret_cast<uint8_t *>(this) + 0xCC);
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
    *reinterpret_cast<uint32_t *>(0x00A31C24) = address;
    return reinterpret_cast<void *(CC_STDCALL *)(uint32_t)>(*reinterpret_cast<void *const *>(0x00A31C1C))(address);
}

/* self (ecx) is not used by the original; the stack argument is the address */
void *CC_THISCALL S4R_CSimpleNet_StoreAddressAndConvert(void *self, uint32_t address)
{
    void *const result = CSimpleNet::StoreAddressAndConvert(address);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the Winsock inet_addr pointer (resolved at runtime; stored at 0xA32588) */
#define S4R_WINSOCK_inet_addr ((uint32_t (CC_STDCALL *)(const char *))IAT_PTR(0x00A32588))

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
#define S4R_MSVCP60_Split ((void (CC_THISCALL *)(msvc6::MsvcString *))IAT_PTR(0x005C1550))  /* _Split() */
#define S4R_MSVCP60_Eos   ((void (CC_THISCALL *)(msvc6::MsvcString *, unsigned))IAT_PTR(0x005C1548))  /* _Eos(n) */
#define S4R_MSVCP60_Xran  ((void (CC_CDECL *)(void))IAT_PTR(0x005C14A4))  /* std::_Xran() */
#define S4R_MSVCP60_Xlen  ((void (CC_CDECL *)(void))IAT_PTR(0x005C1560))  /* std::_Xlen() */
#define S4R_MSVCP60_Copy  ((void (CC_THISCALL *)(msvc6::MsvcString *, unsigned))IAT_PTR(0x005C155C))  /* _Copy(n) */
#define S4R_MSVCRT_memmove ((void *(CC_CDECL *)(void *, const void *, size_t))IAT_PTR(0x005C1718))

msvc6::MsvcString *CSimpleNet::CopyBufferTo(msvc6::MsvcString *out)
{
    msvc6::MsvcString *const src = reinterpret_cast<msvc6::MsvcString *>(reinterpret_cast<uint8_t *>(this) + 0xD0);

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
            S4R_MSVCP60_Xran();
        }
        S4R_MSVCP60_Split(out);
        const unsigned rest = out->len - n;
        const unsigned count = (rest < npos) ? rest : npos;
        if (count > 0) {
            S4R_MSVCRT_memmove(out->ptr + n, out->ptr + n + count, out->len - count);
            const unsigned newLen = out->len - count;
            if (MSVCP60_Grow(out, newLen, false)) {
                S4R_MSVCP60_Eos(out, newLen);
            }
        }
        S4R_MSVCP60_Split(out);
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
        S4R_MSVCRT_memmove(out->ptr, buffer, n);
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

    const char *const text = reinterpret_cast<const char *>(reinterpret_cast<uint8_t *>(this) + 0x14);
    uint32_t n = 0;
    while (text[n] != 0) {
        ++n;
    }
    if (n > 0xFFFFFFFDu) {
        S4R_MSVCP60_Xlen();
    }

    MSVCP60_Tidy(out, true);
    if (n > 0) {
        S4R_MSVCP60_Copy(out, n);
        S4R_MSVCRT_memmove(out->ptr, text, n);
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
        S4R_MSVCRT_memmove(tmp.ptr, text, n);
        tmp.len = n;
        static_cast<char *>(tmp.ptr)[n] = 0;
    }

    /* the message (+0xD0) takes the temporary: the first min(npos, length) bytes */
    const uint32_t npos = MSVCP60_npos;
    const uint32_t m = (npos < tmp.len) ? npos : tmp.len;
    msvc6::MsvcString *const out = reinterpret_cast<msvc6::MsvcString *>(reinterpret_cast<uint8_t *>(this) + 0xD0);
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
        S4R_MSVCRT_memmove(out->ptr, src, m);
        S4R_MSVCP60_Eos(out, m);
    }

    if (tmp.ptr) {
        ReleaseShared(reinterpret_cast<uint8_t *>(tmp.ptr));
    }
    *reinterpret_cast<uint8_t *>(reinterpret_cast<uint8_t *>(this) + 0xCC) = flag ? 1 : 0;
}

void CC_THISCALL S4R_CSimpleNet_SetMessage(CSimpleNet *self, const char *text, bool flag)
{
    self->SetMessage(text, flag);
    S4R_NO_TAIL_JUMP();
}

void CSimpleNet::SetMessageLiteral()
{
    SetMessage(reinterpret_cast<const char *>(0x006829C4), false);
}

void CC_THISCALL S4R_CSimpleNet_SetMessageLiteral(CSimpleNet *self)
{
    self->SetMessageLiteral();
    S4R_NO_TAIL_JUMP();
}

/* WSAStartup, through the runtime-filled slot 0xA3246C (stdcall, two arguments) */
#define SIMPLENET_WSASTARTUP ((int (CC_STDCALL *)(uint32_t, void *))IAT_PTR(0x00A3246C))

/* SetMessage through vtable slot 21 (0x6044AC + 0x54), as the original calls it */
static void SimpleNetSetMessageSlot21(CSimpleNet *self, const char *text, bool flag)
{
    void *const fn = (*reinterpret_cast<void *const *const *>(self))[21];
    reinterpret_cast<void (CC_THISCALL *)(CSimpleNet *, const char *, bool)>(fn)(self, text, flag);
}

int CSimpleNet::StartWinsock()
{
    uint8_t wsadata[0x190];
    SIMPLENET_TRACE(1, reinterpret_cast<const char *>(0x00664F60), 1, 1);
    const int err = SIMPLENET_WSASTARTUP(0x101, wsadata);

    /* WSAEINPROGRESS 10036, WSAEPROCLIM 10067, WSASYSNOTREADY 10091, WSAVERNOTSUPPORTED 10092 */
    const uint32_t index = static_cast<uint32_t>(err) - 10036u;
    if (index == 0) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x00664EB8), true);
    } else if (index == 31) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x00664ED4), true);
    } else if (index == 55) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x00664F4C), true);
    } else if (index == 56) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x00664F20), true);
    }

    /* the version bytes: the high byte is the first vararg, as the original pushes it first */
    SIMPLENET_TRACE(1, reinterpret_cast<const char *>(0x00664E90), static_cast<int>(wsadata[1]), static_cast<int>(wsadata[0]));
    SIMPLENET_TRACE(1, reinterpret_cast<const char *>(0x00664E7C), reinterpret_cast<const char *>(&wsadata[4]));
    SIMPLENET_TRACE(1, reinterpret_cast<const char *>(0x00664E7C), reinterpret_cast<const char *>(&wsadata[0x105]));
    return SN_FIELD(uint8_t, 0xCC) == 0 ? 1 : 0;
}

int CC_THISCALL S4R_CSimpleNet_StartWinsock(CSimpleNet *self)
{
    const int result = self->StartWinsock();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x580170 (vtable slot 5), see CSimpleNet.hpp */
#define S4R_WINMM_timeGetTime ((uint32_t (CC_STDCALL *)(void))IAT_PTR(0x005C194C))  /* WINMM timeGetTime */
#define S4R_SIMPLENET_TIMEOUT (*reinterpret_cast<const uint32_t *>(0x00A31B70))

bool CSimpleNet::PollNodes()
{
    typedef bool (CC_THISCALL *CheckFn)(void *, uint32_t *);
    typedef void *(CC_THISCALL *ConvertFn)(void *, uint32_t);

    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    if (*reinterpret_cast<const uint32_t *>(self + 0xC0) == 0) {
        return true;
    }
    const uint32_t now = S4R_WINMM_timeGetTime();
    uint8_t *head = *reinterpret_cast<uint8_t *const *>(self + 0xBC);
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(head);
    if (node == head) {
        return true;
    }
    for (;;) {
        uint32_t *const stamp = reinterpret_cast<uint32_t *>(node + 8);
        if (static_cast<uint32_t>(*stamp + S4R_SIMPLENET_TIMEOUT) < now) {
            *reinterpret_cast<uint32_t *>(node + 0xC) += 1;
            *stamp = now;
            const CheckFn check = reinterpret_cast<CheckFn>((*reinterpret_cast<void *const *const *>(self))[0x48 / 4]);
            if (!check(self, stamp)) {
                return false;
            }
            const uint32_t count = *reinterpret_cast<uint32_t *>(node + 0xC);
            const ConvertFn convert = reinterpret_cast<ConvertFn>((*reinterpret_cast<void *const *const *>(self))[0x2C / 4]);
            const char *const text = static_cast<const char *>(convert(self, *reinterpret_cast<uint32_t *>(node + 0x10)));
            const uint32_t bits = (*reinterpret_cast<uint32_t *>(node + 0x16) >> 2) & 0x3FF;
            const uint32_t word = *reinterpret_cast<uint16_t *>(node + 0x1A);
            ((void (CC_CDECL *)(const char *, ...))0x004F69B0)(reinterpret_cast<const char *>(0x006652CC), bits, word, text, count);
        }
        node = *reinterpret_cast<uint8_t *const *>(node);
        head = *reinterpret_cast<uint8_t *const *>(self + 0xBC);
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
#define S4R_SIMPLENET_FD_COUNT (*reinterpret_cast<uint32_t *>(0x00A32480))  /* fd_set.fd_count */
#define S4R_SIMPLENET_FD_ITEMS (reinterpret_cast<uint32_t *>(0x00A32484))   /* fd_set.fd_array */
#define S4R_WINSOCK_select ((int (CC_STDCALL *)(int, void *, void *, void *, void *))IAT_PTR(0x00A3244C))
#define S4R_SIMPLENET_WSAGetLastError ((int (CC_STDCALL *)(void))IAT_PTR(0x00A31C20))
#define S4R_MSVCRT_sprintf ((int (CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x005C1780))

bool CSimpleNet::SelectSockets(int which)
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    S4R_WINMM_timeGetTime();   /* called by the original, result unused */

    S4R_SIMPLENET_FD_COUNT = 0;
    if (which == -1) {
        const int n = *reinterpret_cast<int *>(self + 0xE0);
        uint32_t *const list = reinterpret_cast<uint32_t *>(self + 0xE4);
        for (int i = 0; i < n; ++i) {
            const uint32_t socket = list[i];
            uint32_t k = 0;
            while (k < S4R_SIMPLENET_FD_COUNT && S4R_SIMPLENET_FD_ITEMS[k] != socket) {
                ++k;
            }
            if (k == S4R_SIMPLENET_FD_COUNT && S4R_SIMPLENET_FD_COUNT < 0x40) {
                S4R_SIMPLENET_FD_ITEMS[k] = socket;
                S4R_SIMPLENET_FD_COUNT += 1;
            }
        }
    } else {
        S4R_SIMPLENET_FD_ITEMS[0] = reinterpret_cast<uint32_t *>(self + 0xE4)[which];
        S4R_SIMPLENET_FD_COUNT = 1;
    }

    /* struct timeval { 0, 0 }: a zero timeout */
    int timeout[2] = {0, 0};
    const int result = S4R_WINSOCK_select(0, reinterpret_cast<void *>(0x00A32480), 0, 0, timeout);
    if (result == -1) {
        char *const buf = reinterpret_cast<char *>(self + 0x1A0);
        const int error = S4R_SIMPLENET_WSAGetLastError();
        S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x006651F0), error);
        ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(self))[0x54 / 4]))(self, buf, 1);
        return false;
    }
    S4R_WINMM_timeGetTime();
    return result != 0;
}

bool CC_THISCALL S4R_CSimpleNet_SelectSockets(game::net::CSimpleNet *self, int which)
{
    const bool result = self->SelectSockets(which);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x57FF80 (vtable slot 8), see CSimpleNet.hpp */
#define S4R_WINSOCK_htons ((uint16_t (CC_STDCALL *)(uint32_t))IAT_PTR(0x00A31C18))
#define S4R_SIMPLENET_SEND_BLOCK (*reinterpret_cast<game::net::CSimpleNet::SendBlock *>(0x00A31C28))
#define S4R_SIMPLENET_NEW ((uint8_t *(CC_CDECL *)(uint32_t))0x005B0242)  /* the game's operator new */

void CSimpleNet::SendPacket(uint32_t arg1, uint32_t arg2, const uint8_t *src, uint32_t len, uint32_t queued, uint32_t compress)
{
    typedef void (CC_THISCALL *SendFn)(void *, void *);
    typedef msvc6::ListNode<SendBlock> Node;

    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    SendBlock &block = S4R_SIMPLENET_SEND_BLOCK;

    block.tick = S4R_WINMM_timeGetTime();
    block.zero = 0;
    block.arg = arg1;
    block.port = S4R_WINSOCK_htons(arg2);

    /* the counter at +0xC4 goes into the header before it advances; it wraps at 0x400 */
    uint16_t &counter = *reinterpret_cast<uint16_t *>(self + 0xC4);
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
        S4R_MSVCRT_memmove(buf, src, n);
        for (uint32_t i = 0; i < 0x20; ++i) {
            buf[n + i] = 0;
        }
        io::PackedEncoder *const ctx = io::S4R_PackedEncoder_New();
        *reinterpret_cast<io::PackedEncoder **>(self + 0x11A4) = ctx;
        for (uint32_t i = 0; i < 0x800; ++i) {
            block.payload[i] = 0;
        }
        const unsigned packed = ctx->Block(block.payload, buf, n);
        io::S4R_PackedEncoder_Delete(ctx);
        header |= ((n & 0x3FFu) << 12) | ((packed & 0x3FFu) << 22);
    } else {
        /* the raw path: len bytes with no cap, and the stored length is len modulo 0x400 */
        S4R_MSVCRT_memmove(block.payload, src, len);
        header |= (len & 0x3FFu) << 22;
    }
    block.header = header;

    if (queuedFlag != 0) {
        Node *const head = *reinterpret_cast<Node **>(self + 0xBC);
        Node *const prev = head->prev;
        Node *const node = reinterpret_cast<Node *>(S4R_SIMPLENET_NEW(0x81C));
        node->next = head != nullptr ? head : node;
        node->prev = prev != nullptr ? prev : node;
        head->prev = node;
        Node *const back = node->prev;
        back->next = node;
        S4R_MSVCRT_memmove(&node->value, &block, sizeof(SendBlock));
        *reinterpret_cast<uint32_t *>(self + 0xC0) += 1;
    }

    const SendFn send = reinterpret_cast<SendFn>((*reinterpret_cast<void *const *const *>(self))[0x48 / 4]);
    send(self, &block);
}

void CC_THISCALL S4R_CSimpleNet_SendPacket(game::net::CSimpleNet *self, uint32_t arg1, uint32_t arg2, const uint8_t *src, uint32_t len, uint32_t queued, uint32_t compress)
{
    self->SendPacket(arg1, arg2, src, len, queued, compress);
    S4R_NO_TAIL_JUMP();
}

/* the receive and the decoder: recvfrom (IAT 0xA32468, stdcall, six arguments) and sendto (IAT 0xA32590, stdcall, six arguments);
   the decoder 0x589230 creates its context (no arguments), 0x589250 decodes (five cdecl arguments), 0x589270 deletes it */
#define S4R_WINSOCK_recvfrom ((int (CC_STDCALL *)(uint32_t, void *, int, int, void *, int *))IAT_PTR(0x00A32468))
#define S4R_WINSOCK_sendto   ((int (CC_STDCALL *)(uint32_t, const void *, int, int, const void *, int))IAT_PTR(0x00A32590))

/* 0x57FC00 (thiscall, two stack arguments: the out pointers; ret 8; virtual slot 7; returns bool): see the header. The name is a guess.
   The ack word is 2 | (header & 0xFFC); the original's upper bits come from an uninitialized local and are not read by the receiver. */
bool CSimpleNet::ReceivePacket(uint32_t *data, uint32_t *length)
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    *data = 0;
    *length = 0;

    for (int i = 0; i < *reinterpret_cast<const int *>(self + 0xE0); ++i) {
        /* slot 6 (SelectSockets, 0x57FB00) with the index: the socket is ready when it returns true */
        const bool ready = ((bool (CC_THISCALL *)(void *, int))((*reinterpret_cast<void *const *const *>(self))[0x18 / 4]))(self, i);
        if (!ready)
            continue;

        const uint32_t sock = reinterpret_cast<const uint32_t *>(self + 0xE4)[i];
        int fromLen = 0x10;
        const int received = S4R_WINSOCK_recvfrom(sock, self + 0x9A0, 0x804, 0, self + 0x178, &fromLen);
        if (received == 0 || received == -1) {
            char *const buf = reinterpret_cast<char *>(self + 0x1A0);
            S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x00665218), S4R_SIMPLENET_WSAGetLastError());
            ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(self))[0x54 / 4]))(self, buf, 1);
            return false;
        }

        const uint32_t header = *reinterpret_cast<const uint32_t *>(self + 0x9A0);
        if ((header & 2u) != 0) {
            /* an ack packet: slot 20 gets its sequence, and the receive is done */
            ((void (CC_THISCALL *)(void *, uint32_t))((*reinterpret_cast<void *const *const *>(self))[0x50 / 4]))(self, (header >> 2) & 0x3FFu);
            return true;
        }

        if ((header & 0x3FF000u) != 0) {
            /* compressed: the length (bits 12-21) and the packed length (the receive minus the header) go to the decoder */
            const uint32_t n = (header >> 12) & 0x3FFu;
            uint32_t packedLen = static_cast<uint32_t>(received) - 4u;
            *reinterpret_cast<uint32_t *>(self + 0x19C) = n;
            io::PackedDecoder *const ctx = S4R_PackedDecoder_New();
            *reinterpret_cast<void **>(self + 0x11A8) = ctx;
            uint32_t *const out = reinterpret_cast<uint32_t *>(self + 0x5A0);
            for (int k = 0; k < 0x100; ++k)
                out[k] = 0;
            uint32_t nLocal = n;
            S4R_PackedDecoder_Core(ctx, self + 0x5A0, reinterpret_cast<int *>(&nLocal), self + 0x9A4, reinterpret_cast<int *>(&packedLen));
            S4R_PackedDecoder_Delete(ctx);
            *data = reinterpret_cast<uint32_t>(self + 0x5A0);
            *length = n;
        } else {
            /* raw: the payload at +0x9A4, the length is the receive minus the header */
            *data = reinterpret_cast<uint32_t>(self + 0x9A4);
            *length = static_cast<uint32_t>(received) - 4u;
            *reinterpret_cast<uint32_t *>(self + 0x19C) = static_cast<uint32_t>(received) - 4u;
        }

        if ((header & 1u) != 0) {
            /* the sender asked for an ack: a 2-byte word with the sequence bits, sent to the address at +0x168 */
            uint32_t ackWord = 2u | (header & 0xFFCu);
            *reinterpret_cast<uint16_t *>(self + 0x16A) = S4R_WINSOCK_htons(0xC21);
            *reinterpret_cast<uint32_t *>(self + 0x16C) = ((uint32_t (CC_THISCALL *)(void *))((*reinterpret_cast<void *const *const *>(self))[0x24 / 4]))(self);
            const int sent = S4R_WINSOCK_sendto(*reinterpret_cast<const uint32_t *>(self + 0x164), &ackWord, 2, 0, self + 0x168, 0x10);
            if (sent == -1) {
                char *const buf = reinterpret_cast<char *>(self + 0x1A0);
                S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x00665240), S4R_SIMPLENET_WSAGetLastError());
                ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(self))[0x54 / 4]))(self, buf, 1);
                return false;
            }
            /* two counters at +0x18C and +0x190 (their names are not known) grow by the 2 bytes */
            *reinterpret_cast<uint32_t *>(self + 0x18C) += 2;
            *reinterpret_cast<uint32_t *>(self + 0x190) += 2;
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

/* 0x4F69B0 (cdecl: the format, then its two arguments): the trace used by the message removal */
#define S4R_SIMPLENET_TRACE_MSG ((void (CC_CDECL *)(const char *, int, const char *))0x004F69B0)
/* the same trace with only the text (the original pushes two arguments on this branch) */
#define S4R_SIMPLENET_TRACE_MSG_NONE ((void (CC_CDECL *)(const char *, const char *))0x004F69B0)
/* the same trace with the format only */
#define S4R_SIMPLENET_TRACE_PLAIN ((void (CC_CDECL *)(const char *))0x004F69B0)

/* 0x57FE70 (thiscall, one stack argument; ret 4; virtual slot 20; returns bool; the name is a guess) */
bool CSimpleNet::RemoveAcknowledged(uint32_t seq)
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    if (*reinterpret_cast<const uint32_t *>(self + 0xC0) == 0)
        return true;

    uint8_t *const sentinel = *reinterpret_cast<uint8_t *const *>(self + 0xBC);
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(sentinel);
    const uint32_t want = seq & 0xFFFFu;
    while (node != sentinel) {
        /* the sequence is bits 2-11 of the dword at node+0x16 (inside the SendBlock header) */
        const uint32_t got = (*reinterpret_cast<const uint32_t *>(node + 0x16) >> 2) & 0x3FFu;
        if (got == want) {
            EraseNode(self + 0xB8, node);
            return true;
        }
        node = *reinterpret_cast<uint8_t *const *>(node);
    }
    return false;
}

/* 0x57FEE0 (thiscall, one stack argument; ret 4; virtual slot 13; the name is a guess) */
void CSimpleNet::RemoveMessagesForAddress(uint32_t address)
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    uint32_t removed = 0;
    if (*reinterpret_cast<const uint32_t *>(self + 0xC0) != 0) {
        uint8_t *const sentinel = *reinterpret_cast<uint8_t *const *>(self + 0xBC);
        uint8_t *node = *reinterpret_cast<uint8_t *const *>(sentinel);
        while (node != sentinel) {
            if (*reinterpret_cast<const uint32_t *>(node + 0x10) == address) {
                EraseNode(self + 0xB8, node);
                ++removed;
                if (*reinterpret_cast<const uint32_t *>(self + 0xC0) == 0)
                    break;
                /* after a removal the scan starts again from the first node */
                node = *reinterpret_cast<uint8_t *const *>(sentinel);
            } else {
                node = *reinterpret_cast<uint8_t *const *>(node);
            }
        }
    }

    /* the text comes from slot 11 (+0x2C) with the address */
    const char *const text = ((const char *(CC_THISCALL *)(void *, uint32_t))((*reinterpret_cast<void *const *const *>(self))[0x2C / 4]))(self, address);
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
    return *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + 0x198);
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
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xB4) = value;
}

void CC_THISCALL S4R_CSimpleNet_SetDwordB4(game::net::CSimpleNet *self, uint32_t value)
{
    self->SetDwordB4(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x57EDA0 (thiscall, no arguments; plain ret; virtual slot 14; the name comes from the trace text) */
void CSimpleNet::ClearResendList()
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    S4R_SIMPLENET_TRACE_PLAIN(reinterpret_cast<const char *>(0x00664E2C));
    if (*reinterpret_cast<const uint32_t *>(self + 0xC0) != 0)
        DrainList(self + 0xB8);
}

void CC_THISCALL S4R_CSimpleNet_ClearResendList(game::net::CSimpleNet *self)
{
    self->ClearResendList();
    S4R_NO_TAIL_JUMP();
}

/* 0x5805B0 (thiscall, one stack argument; ret 4; virtual slot 15; the name is a guess) */
bool CSimpleNet::IsListedOrCurrent(uint32_t key)
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    if (*reinterpret_cast<const uint32_t *>(self + 0xC) != 0) {
        uint8_t *const sentinel = *reinterpret_cast<uint8_t *const *>(self + 0x8);
        uint8_t *node = *reinterpret_cast<uint8_t *const *>(sentinel);
        while (node != sentinel) {
            if (*reinterpret_cast<const uint32_t *>(node + 0x8) == key)
                return true;
            node = *reinterpret_cast<uint8_t *const *>(node);
        }
    }
    const uint32_t current = *reinterpret_cast<const uint32_t *>(self + 0xB4);
    return current != 0 && key == current;
}

bool CC_THISCALL S4R_CSimpleNet_IsListedOrCurrent(game::net::CSimpleNet *self, uint32_t key)
{
    const bool result = self->IsListedOrCurrent(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* KERNEL32 OutputDebugStringA (IAT 0x5C138C, stdcall, one argument) */
#define S4R_KERNEL32_OutputDebugStringA ((void (CC_STDCALL *)(const char *))IAT_PTR(0x005C138C))

/* 0x5804C0 (thiscall, one stack argument; ret 4; virtual slot 19; returns bool; the name is a guess) */
bool CSimpleNet::SendRecordTo(const uint8_t *record)
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    /* the sockaddr at 0xA32458: family 2, the port word of the record (stored as it is), the address dword of the record */
    *reinterpret_cast<uint16_t *>(0x00A32458) = 2;
    *reinterpret_cast<uint16_t *>(0x00A3245A) = *reinterpret_cast<const uint16_t *>(record + 0xC);
    *reinterpret_cast<uint32_t *>(0x00A3245C) = *reinterpret_cast<const uint32_t *>(record + 8);

    const uint32_t header = *reinterpret_cast<const uint32_t *>(record + 0xE);
    const uint32_t len = (header >> 22) + 4u;
    const int sent = S4R_WINSOCK_sendto(*reinterpret_cast<const uint32_t *>(self + 0x164), record + 0xE, static_cast<int>(len), 0,
                                        reinterpret_cast<const void *>(0x00A32458), 0x10);
    if (sent == -1) {
        char *const buf = reinterpret_cast<char *>(self + 0x1A0);
        S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x006654D0), S4R_SIMPLENET_WSAGetLastError());
        S4R_KERNEL32_OutputDebugStringA(buf);
        ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(self))[0x54 / 4]))(self, buf, 1);
        return false;
    }

    /* the counter at +0x190 grows by the length; +0x18C grows by it too, and a compressed header adjusts it */
    *reinterpret_cast<uint32_t *>(self + 0x190) += len;
    uint32_t c18C = *reinterpret_cast<const uint32_t *>(self + 0x18C) + len;
    if ((header & 0x3FF000u) != 0)
        c18C = ((header >> 12) & 0x3FFu) - (header >> 22) + c18C;
    *reinterpret_cast<uint32_t *>(self + 0x18C) = c18C;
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
#define S4R_WINSOCK_bind ((int (CC_STDCALL *)(uint32_t, const void *, int))IAT_PTR(0x00A31C10))
#define S4R_WINSOCK_getsockname ((int (CC_STDCALL *)(uint32_t, void *, int *))IAT_PTR(0x00A32448))
#define S4R_WINSOCK_setsockopt ((int (CC_STDCALL *)(uint32_t, int, int, const void *, int))IAT_PTR(0x00A32444))
#define S4R_WINSOCK_socket ((uint32_t (CC_STDCALL *)(int, int, int))IAT_PTR(0x00A32594))
#define S4R_WINSOCK_shutdown ((int (CC_STDCALL *)(uint32_t, int))IAT_PTR(0x00A32478))
#define S4R_WINSOCK_closesocket ((int (CC_STDCALL *)(uint32_t))IAT_PTR(0x00A32470))
/* the trace (fmt, text) and the slot calls used by the broadcast path */
#define S4R_SN_SLOT19_CALL(self, rec) ((bool (CC_THISCALL *)(void *, const uint8_t *))((*reinterpret_cast<void *const *const *>(self))[0x4C / 4]))((self), (rec))
#define S4R_SN_SLOT21_CALL(self, text) ((void (CC_THISCALL *)(void *, const char *, int))((*reinterpret_cast<void *const *const *>(self))[0x54 / 4]))((self), (text), 1)

/* 0x580210 (thiscall, one stack argument; ret 4; virtual slot 18; returns bool; the name is from its "Broadcast" texts) */
bool CSimpleNet::SendBroadcastOverNodes(const uint8_t *record)
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uint16_t *>(self + 0x168) = 2;
    *reinterpret_cast<uint16_t *>(self + 0x16A) = 0;
    if (*reinterpret_cast<const uint32_t *>(record + 8) != 0xFFFFFFFFu)
        return S4R_SN_SLOT19_CALL(self, record);

    bool ok = true;
    uint8_t *const sentinel = *reinterpret_cast<uint8_t *const *>(self + 0x8);
    uint8_t *node = *reinterpret_cast<uint8_t *const *>(sentinel);
    if (node == sentinel)
        return ok;
    char *const buf = reinterpret_cast<char *>(self + 0x1A0);
    for (;;) {
        const uint32_t nodeAddr = *reinterpret_cast<const uint32_t *>(node + 0x8);
        const char *const nodeText = reinterpret_cast<const char *>(node + 0xC);
        *reinterpret_cast<uint32_t *>(self + 0x16C) = nodeAddr;
        if (S4R_WINSOCK_bind(*reinterpret_cast<const uint32_t *>(self + 0x164), self + 0x168, 0x10) == -1) {
            S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x0066549C), nodeText, S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(self, buf);
            ok = false;
        }
        int addrLen = 0x10;
        if (S4R_WINSOCK_getsockname(*reinterpret_cast<const uint32_t *>(self + 0x164), self + 0x168, &addrLen) == -1) {
            S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x00665460), nodeText, S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(self, buf);
        }
        const uint32_t boundAddr = *reinterpret_cast<const uint32_t *>(self + 0x16C);
        S4R_SIMPLENET_TRACE_MSG_NONE(reinterpret_cast<const char *>(boundAddr != nodeAddr ? 0x006653DC : 0x00665424), nodeText);

        if (!S4R_SN_SLOT19_CALL(self, record))
            ok = false;
        if (!ok)
            S4R_SIMPLENET_TRACE_MSG_NONE(reinterpret_cast<const char *>(0x006653A0), nodeText);

        if (S4R_WINSOCK_shutdown(*reinterpret_cast<const uint32_t *>(self + 0x164), 2) == -1) {
            S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x00665368), nodeText, S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(self, buf);
            ok = false;
        }
        S4R_WINSOCK_closesocket(*reinterpret_cast<const uint32_t *>(self + 0x164));
        const uint32_t newSock = S4R_WINSOCK_socket(2, 2, 0);
        *reinterpret_cast<uint32_t *>(self + 0x164) = newSock;
        if (static_cast<int>(newSock) == -1) {
            S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x00665338), nodeText, S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(self, buf);
            ok = false;
        }

        int one = 1;
        if (S4R_WINSOCK_setsockopt(*reinterpret_cast<const uint32_t *>(self + 0x164), 0xFFFF, 0x20, &one, 4) == -1) {
            S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x0066530C), S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(self, buf);
            return false;
        }
        int one2 = 1;
        if (S4R_WINSOCK_setsockopt(*reinterpret_cast<const uint32_t *>(self + 0x164), 0xFFFF, 4, &one2, 4) == -1) {
            S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x0066530C), S4R_SIMPLENET_WSAGetLastError());
            S4R_SN_SLOT21_CALL(self, buf);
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
#define S4R_WINSOCK_gethostname   ((int (CC_STDCALL *)(char *, int))IAT_PTR(0x00A32474))
#define S4R_WINSOCK_gethostbyname ((uint8_t *(CC_STDCALL *)(const char *))IAT_PTR(0x00A31C14))
#define S4R_MSVCRT_mbscmp         ((int (CC_CDECL *)(const char *, const char *))IAT_PTR(0x005C16E4))
/* vtable slot 11 (0x2C): an address to its text. The original calls it through the vtable, so the rebuild does too */
#define S4R_SN_SLOT11_TEXT(self, addr) ((const char *(CC_THISCALL *)(void *, uint32_t))VFUNC((self), 11))((self), (addr))

/* 0x57F520 (vtable slot 24; thiscall, no stack argument; plain ret; returns bool; the name is a guess). Creates a temporary
   UDP socket, reads the host name and its addresses, and appends one node per address to the list at +8 (count at +0xC),
   at most 0x20 addresses. A node is 0xAC bytes: the next and previous pointers, then the 0xA4-byte record (the address at
   +0, its text at +4, the byte 1 at +0xA0). The record is also copied to this+0x10 and the sender address to +0x16C.
   The original's other record bytes are stack garbage; here they are zero.
   bug of the original kept: the temporary socket is not closed on the two error returns after it was created. */
bool CSimpleNet::CollectLocalAddresses()
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    char *const buf = reinterpret_cast<char *>(self + 0x1A0);

    const uint32_t tempSocket = S4R_WINSOCK_socket(2, 2, 0);
    if (tempSocket == 0xFFFFFFFFu) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x00665018), true); /* Unable to create temporary socket! */
        return false;
    }
    char hostName[0x100];
    if (S4R_WINSOCK_gethostname(hostName, 0x100) == -1) {
        S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x00664FEC), S4R_SIMPLENET_WSAGetLastError());
        SimpleNetSetMessageSlot21(this, buf, true);
        return false;
    }
    uint8_t *const hostEntry = S4R_WINSOCK_gethostbyname(hostName);
    if (hostEntry == nullptr) {
        S4R_MSVCRT_sprintf(buf, reinterpret_cast<const char *>(0x00664FC0), S4R_SIMPLENET_WSAGetLastError());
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
        const char *const text = S4R_SN_SLOT11_TEXT(self, ip);
        uint32_t n = 0;
        while (text[n] != 0)
            ++n;
        __builtin_memcpy(record + 4, text, n + 1);

        /* the original converts the address a second time for the trace */
        SIMPLENET_TRACE(1, reinterpret_cast<const char *>(0x00664F9C), S4R_SN_SLOT11_TEXT(self, ip)); /* Found local IP %s! */
        if (record[0xA0] == 0 || ip == 0 ||
            S4R_MSVCRT_mbscmp(reinterpret_cast<const char *>(record + 4), reinterpret_cast<const char *>(0x00664F90)) == 0)
            continue; /* "127.0.0.1" is not listed */

        uint8_t *const sentinel = *reinterpret_cast<uint8_t **>(self + 8);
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
        *reinterpret_cast<uint32_t *>(self + 0xC) += 1;
        *reinterpret_cast<uint32_t *>(self + 0xC8) += 1; /* overwritten with i below */

        if (ip != 0x0100001Fu) {
            *reinterpret_cast<uint16_t *>(self + 0x168) = 2;
            *reinterpret_cast<uint32_t *>(self + 0x16C) = ip;
            const uint16_t port = S4R_WINSOCK_htons(0xC21);
            *reinterpret_cast<uint16_t *>(self + 0x16A) = port;
            __builtin_memcpy(self + 0x10, record, 0xA4);
        }
    }
    S4R_WINSOCK_closesocket(tempSocket);
    *reinterpret_cast<uint32_t *>(self + 0xC8) = i;
    return self[0xCC] == 0;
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
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uint32_t *>(self + 0xE0) = 0;
    uint8_t *const sentinel = *reinterpret_cast<uint8_t **>(self + 8);
    for (uint8_t *node = *reinterpret_cast<uint8_t **>(sentinel); node != sentinel; node = *reinterpret_cast<uint8_t **>(node)) {
        const uint32_t count = *reinterpret_cast<uint32_t *>(self + 0xE0);
        if (count == 0x20) {
            node = sentinel;
            continue;
        }
        if (node[0xA8] == 0)
            continue;

        const uint32_t receiver = S4R_WINSOCK_socket(2, 2, 0);
        *reinterpret_cast<uint32_t *>(self + 0xE4 + count * 4) = receiver;
        if (receiver == 0xFFFFFFFFu) {
            SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x006651D4), true); /* Unable to create socket! */
            SIMPLENET_TRACE(3, reinterpret_cast<const char *>(0x006651D4));
            continue;
        }

        *reinterpret_cast<uint16_t *>(self + 0x168) = 2;
        *reinterpret_cast<uint16_t *>(self + 0x16A) = S4R_WINSOCK_htons(0xC21);
        *reinterpret_cast<uint32_t *>(self + 0x16C) = *reinterpret_cast<uint32_t *>(node + 8);
        if (S4R_WINSOCK_bind(receiver, self + 0x168, 0x10) == -1) {
            char *const failText = reinterpret_cast<char *>(self + 0x1A0);
            S4R_MSVCRT_sprintf(failText, reinterpret_cast<const char *>(0x006651A0),
                               reinterpret_cast<const char *>(node + 0xC), S4R_SIMPLENET_WSAGetLastError());
            SimpleNetSetMessageSlot21(this, failText, true);
            SIMPLENET_TRACE(3, failText); /* the buffer is the format of the original's trace */
            continue;
        }

        const uint16_t portHost = S4R_WINSOCK_htons(*reinterpret_cast<uint16_t *>(self + 0x16A));
        const char *const text = S4R_SN_SLOT11_TEXT(self, *reinterpret_cast<uint32_t *>(self + 0x16C));
        SIMPLENET_TRACE(1, reinterpret_cast<const char *>(0x00665170), count, text, static_cast<int>(portHost));
        *reinterpret_cast<uint32_t *>(self + 0xE0) = count + 1;
    }

    if (*reinterpret_cast<uint32_t *>(self + 0xE0) == 0) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x00665140), true); /* No Receiver socket ... */
        return false;
    }
    const uint32_t sender = S4R_WINSOCK_socket(2, 2, 0);
    *reinterpret_cast<uint32_t *>(self + 0x164) = sender;
    if (sender == 0xFFFFFFFFu) {
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x00665120), true); /* Unable to create sender socket! */
        return false;
    }
    int one = 1;
    int one2 = 1;
    if (S4R_WINSOCK_setsockopt(sender, 0xFFFF, 0x20, &one, 4) == -1) { /* SO_BROADCAST */
        SIMPLENET_TRACE(3, reinterpret_cast<const char *>(0x006650E8), S4R_SIMPLENET_WSAGetLastError());
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x006650D4), true); /* SetSockOpt() failed */
    }
    if (S4R_WINSOCK_setsockopt(*reinterpret_cast<uint32_t *>(self + 0x164), 0xFFFF, 4, &one2, 4) == -1) { /* SO_REUSEADDR */
        SIMPLENET_TRACE(3, reinterpret_cast<const char *>(0x0066509C), S4R_SIMPLENET_WSAGetLastError());
        SimpleNetSetMessageSlot21(this, reinterpret_cast<const char *>(0x006650D4), true);
    }

    *reinterpret_cast<uint16_t *>(self + 0x16A) = S4R_WINSOCK_htons(0xC21);
    *reinterpret_cast<uint32_t *>(self + 0x16C) = *reinterpret_cast<uint32_t *>(self + 0x10);
    /* the sockaddr of getsockname: family at +0, port at +2, address at +4, then 8 zero bytes */
    uint8_t name[0x10] = {};
    int nameLen = 0x10;
    if (S4R_WINSOCK_getsockname(*reinterpret_cast<uint32_t *>(self + 0x164), name, &nameLen) == -1)
        SIMPLENET_TRACE(3, reinterpret_cast<const char *>(0x00665064), S4R_SIMPLENET_WSAGetLastError());
    const uint16_t namePort = *reinterpret_cast<uint16_t *>(name + 2);
    const uint32_t nameAddr = *reinterpret_cast<uint32_t *>(name + 4);
    const uint16_t namePortHost = S4R_WINSOCK_htons(namePort);
    const char *const text = S4R_SN_SLOT11_TEXT(self, nameAddr);
    SIMPLENET_TRACE(1, reinterpret_cast<const char *>(0x0066503C), text, static_cast<int>(namePortHost));
    return self[0xCC] == 0;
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
    game::net::CSimpleNet::EraseNode(list, node);
    *out = next;
    S4R_NO_TAIL_JUMP();
    return out;
}
