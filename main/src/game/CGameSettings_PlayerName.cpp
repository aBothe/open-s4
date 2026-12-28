/*
 * CGameSettings_PlayerName.cpp - 0x4F00C0 (thiscall: the settings, the result buffer, the slot; ret 8; SEH-framed).
 *
 * The player's name of a slot, written into the result (a std::wstring passed by pointer, returned in eax):
 *   - m_usePlayerName2 (+0x4AC) is 0: the result is a copy of m_playerName[slot] (+0x380).
 *   - otherwise: a temporary is built from m_playerName2[slot] (+0x410), then the wide literal at 0x65D4E0 is appended, then
 *     m_playerName[slot] (its first min(len, npos) characters), and the temporary is copied into the result and released.
 *
 * The temporary's layout was checked against the esp deltas of the listing: the allocator byte at P+0x10, _Ptr at P+0x14,
 * _Len at P+0x18, _Res at P+0x1C (P = esp after the pushes of the branch). The release of the temporary is the original's
 * inline one: the count byte before the buffer, a block that starts two bytes before the buffer (std::wstring).
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_msvcp.h"
#include "UnwindGuard.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameSettings_PlayerName.hpp"

namespace game {

namespace {

using MsvcWString = msvc6::MsvcWString;
using WStringOps = msvc6::StringOps<wchar_t>;

/* the wide literal (0x65D4E0) that the second part of the name is followed by */
const wchar_t *LiteralSuffix()
{
    return reinterpret_cast<const wchar_t *>(EXE_ADDRESS(0x0065D4E0));
}

/* the copy of 0x4C1EB0 (SaveLoader's CopyWide): n wide characters, no terminator */
void CopyWideChars(wchar_t *dst, const wchar_t *src, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
        dst[i] = src[i];
}

/* the _Eos of the library (0x5C14D4): the length and the terminator */
void SetLengthEos(MsvcWString *s, unsigned n)
{
    s->len      = n;
    s->ptr[n]   = 0;
}

/* the release inlined in the original (0x4F0268): when the buffer is not null, its count byte is decremented; a count of 0 or
 * 0xFF frees the block, which starts two bytes before the buffer */
void ReleaseWide(MsvcWString *s)
{
    if (!s->ptr)
        return;
    uint8_t *count = reinterpret_cast<uint8_t *>(s->ptr) - 1;
    if (*count != 0 && *count != 0xFF)
        --*count;
    else
        msvc6::OperatorDelete(reinterpret_cast<uint8_t *>(s->ptr) - 2);
}

/* one append of the original: when npos - len is not above n, _Xlen throws; otherwise the buffer grows to len + n (keep 0),
 * n characters of src are copied behind the old length and the length is set */
void AppendChars(MsvcWString *s, const wchar_t *src, unsigned n, unsigned npos)
{
    if (!(npos - s->len > n))
        msvcp_xlen();
    if (n == 0)
        return;
    const unsigned oldLen = s->len;
    const unsigned newLen = oldLen + n;
    if (!msvcp_wstring_grow(s, newLen, false))
        return;
    CopyWideChars(s->ptr + oldLen, src, n);
    SetLengthEos(s, newLen);
}

/* 0x4F00C0: the name of the slot into out; returns out */
MsvcWString *PlayerNameOf(CGameSettings *self, MsvcWString *out, int32_t slot)
{
    if (self->m_usePlayerName2 == 0) {
        const MsvcWString &entry = self->m_playerName[slot];
        out->allocator           = entry.allocator;
        out->ptr                 = nullptr;
        out->len                 = 0;
        out->res                 = 0;
        out->Assign(entry);
        return out;
    }

    /* the temporary: its allocator byte copied from the second name, then an empty string */
    const MsvcWString &name2 = self->m_playerName2[slot];
    MsvcWString        temp;
    temp.allocator           = name2.allocator;
    WStringOps::Tidy(&temp, false);
    msvc6::UnwindGuard onThrow([&temp] { ReleaseWide(&temp); });

    const unsigned npos = WStringOps::Npos();
    temp.Assign(name2);

    /* the literal is appended first */
    AppendChars(&temp, LiteralSuffix(), WStringOps::Length(LiteralSuffix()), npos);

    /* then the first name: min(its length, npos) characters, or the empty string when it has no buffer */
    const MsvcWString &name1 = self->m_playerName[slot];
    const unsigned     take  = (name1.len < npos) ? name1.len : npos;
    const wchar_t     *src   = name1.ptr ? name1.ptr : WStringOps::Nullstr();
    AppendChars(&temp, src, take, npos);

    out->allocator = temp.allocator;
    out->ptr       = nullptr;
    out->len       = 0;
    out->res       = 0;
    out->Assign(temp);

    ReleaseWide(&temp);
    onThrow.Dismiss();
    return out;
}

} /* namespace */

} /* namespace game */

/* 0x4F00C0 (thiscall; ret 8): the hook thunk of PlayerNameOf; the result pointer is returned in eax */
msvc6::MsvcWString *CC_THISCALL S4R_CGameSettings_PlayerName(game::CGameSettings *self, msvc6::MsvcWString *out, int32_t slot)
{
    msvc6::MsvcWString *r = game::PlayerNameOf(self, out, slot);
    S4R_NO_TAIL_JUMP();
    return r;
}
