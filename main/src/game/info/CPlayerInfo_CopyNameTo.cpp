/* game/info/CPlayerInfo_CopyNameTo.cpp - CPlayerInfo::CopyNameTo (0x56ACF0): the name of a player record copied into an out string.
 *
 * Listing (summary): the out string gets the allocator byte of the name (+0x18), then ptr, len and res are cleared without _Tidy,
 * then the name is assigned with (name, 0, npos) through the MSVCP60 imports, which share the buffer or copy it as the library does.
 * Bug of the original kept: when the out string is the name itself, the clearing empties the name before the assign. */
#include "msvc6.h"
#include "game/info/CPlayerInfo.hpp"

namespace game::info {

/* 0x56ACF0 (thiscall, one argument: the out string; ret 4; returns the out string in eax) */
msvc6::MsvcWString *CPlayerInfo::CopyNameTo(msvc6::MsvcWString *out) const {
    out->allocator = name.allocator;
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;
    out->Assign(name);
    return out;
}

} /* namespace game::info */

/* 0x56ACF0 (thiscall, one argument: the out string; ret 4; returns out) */
msvc6::MsvcWString *CC_THISCALL S4R_CPlayerInfo_CopyNameTo(game::info::CPlayerInfo *self, msvc6::MsvcWString *out) {
    msvc6::MsvcWString *result = self->CopyNameTo(out);
    S4R_NO_TAIL_JUMP();
    return result;
}
