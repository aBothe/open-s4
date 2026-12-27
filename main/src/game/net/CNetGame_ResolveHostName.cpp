/* game/net/CNetGame_ResolveHostName.cpp - CNetGame::ResolveHostName (0x4CCC20) */
#include "game/net/CNetGame.hpp"
#include "UnwindGuard.hpp"

/* 0x4CCC20 (thiscall, the name as one argument by value; ret 0x10; returns eax). Listing: the name is an argument, so the callee
 * releases it. Its unwind action (state 0 of the frame) destroys it when a throw leaves. The text is strlen(name.c_str()) long
 * (up to a NUL), copied into a new string made with _Grow(length, keep) and a byte copy, with the terminator; a failed grow leaves
 * the new string empty. That string is passed by value to the host (this + 8, 0x4CCCF0), which releases it. Then the name is
 * released with the refcount rule (ReleaseShared), and eax (the host's result) is returned. */
uint32_t game::net::CNetGame::ResolveHostName(msvc6::MsvcString name)
{
    msvc6::UnwindGuard nameOnThrow([&name] { name.Free(); });

    msvc6::MsvcString text;
    text.allocator = 0; /* the listing's allocator byte is a stack byte with no value: the empty allocator */
    text.ptr       = nullptr;
    text.len       = 0;
    text.res       = 0;
    const unsigned length = msvc6::StringOps<char>::Length(name.CStr());
    if (msvcp_string_grow(&text, length, true)) {
        __builtin_memcpy(text.ptr, name.CStr(), length);
        text.len         = length;
        text.ptr[length] = 0;
    }

    const uint32_t result = host->ResolveNameThroughEngine(text);
    name.ReleaseShared();
    nameOnThrow.Dismiss();
    return result;
}

/* 0x4CCC20 as a hook: the thiscall thunk of CNetGame::ResolveHostName */
uint32_t CC_THISCALL S4R_CNetGame_ResolveHostName(game::net::CNetGame *self, msvc6::MsvcString name)
{
    const uint32_t result = self->ResolveHostName(name);
    S4R_NO_TAIL_JUMP();
    return result;
}
