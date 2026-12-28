/* game/states/lobby/SLobbyPlayerSlot_Construct.cpp - the element constructor of SLobbyPlayerSlot (0x4D0550) */
#include "engine/ExeImage.hpp"
#include "game/states/lobby/SLobbyPlayerSlot.hpp"
#include "UnwindGuard.hpp"

namespace {

/* the text the name is assigned from: the empty wide literal L"" in .data (0x7B76D0, zero bytes in the exe) */
const uintptr_t kRecordNameTextAddress = EXE_ADDRESS(0x007B76D0);
/* the longest length the listing accepts before it calls _Xlen (npos - 2 of the wide string) */
constexpr unsigned kLargestWideTextLength = 0x7FFFFFFD;

/* the reference count byte of a wide buffer: the byte before the buffer (the listing reads [ecx - 1]) */
uint8_t &WideBufferCount(msvc6::MsvcWString &name)
{
    return reinterpret_cast<uint8_t *>(name.ptr)[-1];
}

} /* namespace */

namespace game::states::lobby {

/* 0x4D0550 (thiscall, no arguments; plain ret; returns this). Listing: the element's name is the wide string at +8. Its allocator
 * byte is a stack byte with no value (the empty allocator). The name is then assigned the text at kRecordNameTextAddress: the
 * branches follow the listing of basic_string::assign (shared buffer with a count not 0 or 0xFF: _Copy, or with an empty text the
 * count is decremented and _Tidy(false); otherwise an empty text is _Tidy(true), and a buffer smaller than the text or above 0x1F
 * is _Tidy(true) and _Copy). The branches that take an empty text jump past the length and terminator writes. Then the fields
 * from +0x18 to +0x34 are zeroed. The name is an argument-less member: its unwind action destroys it when a throw leaves. */
SLobbyPlayerSlot *SLobbyPlayerSlot::Construct()
{
    name.allocator = 0;
    name.ptr       = nullptr;
    name.len       = 0;
    name.res       = 0;
    closed         = 1;
    team           = 0;

    msvc6::UnwindGuard nameOnThrow([this] { name.Free(); });

    const wchar_t *text   = reinterpret_cast<const wchar_t *>(kRecordNameTextAddress);
    const unsigned length = static_cast<unsigned>(crt_wcslen(text));
    if (length > kLargestWideTextLength)
        msvcp_xlen();

    bool copyText = true;
    if (name.ptr != nullptr && WideBufferCount(name) != 0 && WideBufferCount(name) != 0xFF) {
        if (length == 0) {
            --WideBufferCount(name);
            msvcp_wstring_tidy(&name, false);
            copyText = false;
        } else {
            msvcp_wstring_copy(&name, length);
        }
    } else if (length == 0) {
        msvcp_wstring_tidy(&name, true);
        copyText = false;
    } else if (name.res > 0x1F || name.res < length) {
        msvcp_wstring_tidy(&name, true);
        msvcp_wstring_copy(&name, length);
    }

    if (copyText) {
        if (length > 0)
            __builtin_memcpy(name.ptr, text, length * sizeof(wchar_t));
        name.len         = length;
        name.ptr[length] = 0;
    }

    startSlot = 0;
    race      = 0;
    logo      = 0;
    displayedNumber = 0;
    state28   = 0;
    choiceValue = 0;
    playerType = 0;
    isLocal    = 0;

    nameOnThrow.Dismiss();
    return this;
}

} /* namespace game::states::lobby */

/* 0x4D0550 as a hook: the thiscall thunk of SLobbyPlayerSlot::Construct (returns this) */
void *CC_THISCALL S4R_SLobbyPlayerSlot_Construct(game::states::lobby::SLobbyPlayerSlot *self)
{
    game::states::lobby::SLobbyPlayerSlot *constructed = self->Construct();
    S4R_NO_TAIL_JUMP();
    return constructed;
}
