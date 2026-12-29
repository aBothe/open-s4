/* game/net/CGameHost_ResolveNameThroughEngine.cpp - CGameHost::ResolveNameThroughEngine (0x4CCCF0) */
#include "game/net/CGameHost.hpp"
#include "game/net/CSimpleNet.hpp"
#include "UnwindGuard.hpp"

/* 0x4CCCF0 (thiscall, the name as one argument by value; ret 0x10; returns eax). Listing: the name is an argument, so the callee
 * releases it; its unwind action destroys it when a throw leaves. The text is a new string: when the name is whole (its length is
 * min(length, npos) = length), not empty, and its buffer count is below 0xFE, the buffer is shared (Tidy(true), the pointer, length
 * and capacity copied, the count incremented). Otherwise _Grow(count, keep) and a copy of count bytes from the name's text, with
 * _Eos(count) (a failed grow leaves it empty). The engine's slot 16 (vtable offset 0x40, the network engine at +0xC4) takes that text
 * by value and releases it; then the name is released with the refcount rule, and the slot's eax is returned. The listing's
 * self-assignment branch (text == name) cannot run: the text is a local. */
uint32_t game::net::CGameHost::ResolveNameThroughEngine(msvc6::MsvcString name)
{
    msvc6::UnwindGuard nameOnThrow([&name] { name.Free(); });

    msvc6::MsvcString text;
    text.allocator = 0; /* the stack byte of the listing has no value: the empty allocator */
    text.ptr       = nullptr;
    text.len       = 0;
    text.res       = 0;

    unsigned count = name.len;
    if (msvc6::StringOps<char>::Npos() < count)
        count = msvc6::StringOps<char>::Npos();

    const uint8_t sharedCount = count != 0 && count == name.len ? static_cast<uint8_t>(name.ptr[-1]) : 0xFF;
    if (count != 0 && count == name.len && sharedCount < 0xFE) {
        msvcp_string_tidy(&text, true);
        text.ptr = name.ptr;
        text.len = name.len;
        text.res = name.res;
        ++*reinterpret_cast<uint8_t *>(name.ptr - 1);
    } else if (msvcp_string_grow(&text, count, true)) {
        __builtin_memcpy(text.ptr, name.CStr(), count);
        msvcp_string_eos(&text, count);
    }

    const uint32_t result = static_cast<game::net::CSimpleNet *>(engine)->ConvertAddressString(text.allocator, text.ptr, text.len, text.res);
    name.ReleaseShared();
    nameOnThrow.Dismiss();
    return result;
}

/* 0x4CCCF0 as a hook: the thiscall thunk of CGameHost::ResolveNameThroughEngine */
uint32_t CC_THISCALL S4R_CGameHost_ResolveNameThroughEngine(game::net::CGameHost *self, msvc6::MsvcString name)
{
    const uint32_t result = self->ResolveNameThroughEngine(name);
    S4R_NO_TAIL_JUMP();
    return result;
}
