/**
 * @file CClipboard.cpp
 * @brief CClipboard (global namespace): the clipboard text functions, vtable 0x5DBF30 slots 0 to 2.
 */

/*
 * CClipboard.cpp - SetFromString (0x4E2350), SetText (0x4E22D0) and GetText (0x4E2370). The imports are the original's
 * (USER32, KERNEL32, MSVCP60, MSVCRT), called through their IAT slots as the original does.
 */
#include "s4.h"
#include "StoreVtable.hpp"
#include "CClipboard.hpp"

/* USER32 / KERNEL32 imports (IAT slots) */
#define USER_OpenClipboard     ((int32_t(CC_STDCALL *)(void *))IAT_PTR(0x005C1874))
#define USER_GetClipboardData  ((void *(CC_STDCALL *)(uint32_t))IAT_PTR(0x005C1870))
#define USER_EmptyClipboard    ((int32_t(CC_STDCALL *)())IAT_PTR(0x005C18E4))
#define USER_SetClipboardData  ((void *(CC_STDCALL *)(uint32_t, void *))IAT_PTR(0x005C18E8))
#define USER_CloseClipboard    ((int32_t(CC_STDCALL *)())IAT_PTR(0x005C18EC))
#define KERNEL_GlobalAlloc     ((void *(CC_STDCALL *)(uint32_t, uint32_t))IAT_PTR(0x005C12F8))
#define KERNEL_GlobalLock      ((void *(CC_STDCALL *)(void *))IAT_PTR(0x005C12F4))
#define KERNEL_GlobalUnlock    ((int32_t(CC_STDCALL *)(void *))IAT_PTR(0x005C12F0))
/* MSVCRT memmove (cdecl) and MSVCP60 std::string internals not in msvc6_string.h */
#define MSVCRT_memmove         ((void *(CC_CDECL *)(void *, const void *, uint32_t))IAT_PTR(0x005C1718))
#define MSVCP60_Eos            ((void(CC_THISCALL *)(msvc6::MsvcString *, uint32_t))IAT_PTR(0x005C1548))
#define MSVCP60_Xlen           ((void(CC_CDECL *)())IAT_PTR(0x005C1560))

namespace {

/* the length of a C string (the original's repne scasb) */
uint32_t CStringLength(const char *s)
{
    uint32_t n = 0;
    while (s[n] != '\0')
        ++n;
    return n;
}

} /* namespace */

/* 0x4E2350 (see the header): the string's size is tested unsigned; an empty string returns the argument itself in eax. */
int32_t CClipboard::SetFromString(const msvc6::MsvcString *text)
{
    if (text->len == 0u)
        return static_cast<int32_t>(reinterpret_cast<uintptr_t>(text));
    const char *const s = (text->ptr != nullptr) ? text->ptr : MsvcString_Nullstr;
    void *const *const vtable = *reinterpret_cast<void *const *const *>(this);
    return reinterpret_cast<int32_t(CC_THISCALL *)(CClipboard *, const char *)>(vtable[1])(this, s);
}

int32_t CC_THISCALL S4R_CClipboard_SetFromString(CClipboard *self, const msvc6::MsvcString *text)
{
    const int32_t r = self->SetFromString(text);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4E22D0 (see the header): the text is copied with its terminating zero (len + 1 bytes) into a GMEM_MOVEABLE block. */
int32_t CClipboard::SetText(const char *text)
{
    const uint32_t len = CStringLength(text);
    const int32_t n = static_cast<int32_t>(len);
    if (n <= 0 || n > 0x4000)
        return 0;
    if (USER_OpenClipboard(nullptr) == 0)
        return 0;
    USER_EmptyClipboard();
    const uint32_t size = len + 1u;
    void *const handle = KERNEL_GlobalAlloc(0x0002u, size);  /* GMEM_MOVEABLE */
    if (handle != nullptr) {
        void *const block = KERNEL_GlobalLock(handle);
        __builtin_memcpy(block, text, size);
        KERNEL_GlobalUnlock(handle);
        USER_SetClipboardData(1u, handle);  /* CF_TEXT */
    }
    return USER_CloseClipboard();
}

int32_t CC_THISCALL S4R_CClipboard_SetText(CClipboard *self, const char *text)
{
    const int32_t r = self->SetText(text);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4E2370 (see the header). The original keeps the string's length in a local (count), and the clipboard handle in another.
 * The paths follow the original: an empty out first (Grow to 0, keep); then, when the text is longer than maxLen, the count
 * is maxLen; when out is shorter than count, it grows and gets zeros; otherwise its shared buffer (a reference count byte in
 * front of it, 0 and 0xFF mean unique) is detached and the string is cut to count. Then each character is copied, and the
 * buffer's reference byte becomes 0xFF. The result is the CloseClipboard result, or 0 when the clipboard does not open. */
int32_t CClipboard::GetText(msvc6::MsvcString *out, int32_t maxLen)
{
    if (maxLen < 0 || maxLen > 0x4000)
        maxLen = 0x4000;
    /* out = "" (Grow to 0, keep the buffer) */
    if (MSVCP60_Grow(out, 0u, true)) {
        out->len = 0;
        out->ptr[0] = '\0';
    }
    if (USER_OpenClipboard(nullptr) == 0)
        return 0;
    const char *const text = reinterpret_cast<const char *>(USER_GetClipboardData(1u));  /* CF_TEXT */
    if (text == nullptr)
        return USER_CloseClipboard();

    const int32_t textLen = static_cast<int32_t>(CStringLength(text));
    int32_t n = textLen;
    if (maxLen >= 0 && textLen > maxLen)
        n = maxLen;
    const uint32_t count = static_cast<uint32_t>(n);

    if (out->len < count) {
        /* out is shorter: grow it to count and zero the new characters */
        const uint32_t npos = MSVCP60_npos;
        const uint32_t room = npos - out->len;
        const uint32_t need = count - out->len;
        if (!(room > need))
            MSVCP60_Xlen();  /* does not return */
        if (need != 0u && MSVCP60_Grow(out, count, false)) {
            __builtin_memset(out->ptr + out->len, 0, need);
            MSVCP60_Eos(out, count);
        }
    } else {
        /* out is at least as long: detach its shared buffer, then cut it to count */
        char *const shared = out->ptr;
        if (shared != nullptr) {
            const uint8_t refs = static_cast<uint8_t>(shared[-1]);
            if (refs != 0 && refs != 0xFF) {
                MSVCP60_Tidy(out, true);
                MSVCP60_Assign(out, shared, CStringLength(shared));
            }
        }
        const uint32_t npos = MSVCP60_npos;
        uint32_t rest = out->len - count;
        if (rest >= npos)
            rest = npos;
        if (rest != 0u) {
            char *const ptr = out->ptr;
            MSVCRT_memmove(ptr + count, ptr + rest + count, out->len - rest - count);
            const uint32_t newLen = out->len - rest;
            if (MSVCP60_Grow(out, newLen, false))
                MSVCP60_Eos(out, newLen);
        }
    }

    if (n > 0) {
        uint32_t i = 0;
        do {
            char *dst;
            if (out->len < i || out->ptr == nullptr) {
                dst = const_cast<char *>(MsvcString_Nullstr);
            } else {
                const uint8_t refs = static_cast<uint8_t>(out->ptr[-1]);
                if (refs != 0 && refs != 0xFF)
                    MSVCP60_Grow(out, out->len, false);
                if (out->ptr != nullptr)
                    out->ptr[-1] = static_cast<char>(0xFF);
                dst = out->ptr + i;
            }
            ++i;
            *dst = text[i - 1];
        } while (i < count);
    }
    return USER_CloseClipboard();
}

int32_t CC_THISCALL S4R_CClipboard_GetText(CClipboard *self, msvc6::MsvcString *out, int32_t maxLen)
{
    const int32_t r = self->GetText(out, maxLen);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4E2590 (see the header): one store of the vptr at the global object, nothing else (no return value) */
void CClipboard::SetVtableOnly()
{
    StoreVtable<kVtable>(reinterpret_cast<void *>(kInstance));
}

void CC_CDECL S4R_CClipboard_SetVtableOnly()
{
    CClipboard::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
