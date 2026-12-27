/* config/CConfigManager_Delimited.cpp - CConfigManager::LookupDelimitedValue (0x597DC0; thiscall, one stack argument: the name, a
 * std::string & that the function changes; ret 4; returns eax). Its direct callers are 0x5973B2 and 0x597CCE (not rebuilt).
 *
 * The original (listing reference):
 *   pos = the first '>' in the name (memchr over the name's text), or none;
 *   name = name.substr(1, pos - 1) when there is a '>' (pos is its index), otherwise name.substr(1, npos - 1);
 *   return this->LookupValue(name's text, or "" when it has no buffer)   (virtual slot 8, 0x597EF0).
 * The substr of an empty name throws (the position 1 is past its end), as the library's substr does here.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"

using config::CConfigManager;
using msvc6::MsvcString;

/* 0x597DC0 (thiscall, one stack argument: the name (std::string &); ret 4; returns eax) */
int32_t CConfigManager::LookupDelimitedValue(MsvcString *name)
{
    /* the count of the piece: up to the first '>' (exclusive), or to the end when there is none */
    uint32_t count = MSVCP60_npos - 1;
    for (uint32_t index = 0; index < name->len; ++index) {
        if (name->ptr[index] == '>') {
            count = index - 1;
            break;
        }
    }

    /* name = name.substr(1, count): the piece is a temporary, released after the assign (a refcount release, as the original does) */
    MsvcString piece;
    msvcp_string_substr(name, &piece, 1, count);
    msvc6::UnwindGuard releasePiece([&piece] { piece.ReleaseShared(); });
    name->Assign(piece);
    releasePiece.Dismiss();
    piece.ReleaseShared();

    /* the name's text, or the empty text when the string has no buffer: LookupValue (virtual slot 8) */
    const char *text = name->CStr();
    const int32_t value = ((int32_t (CC_THISCALL *)(CConfigManager *, const char *))VFUNC(this, 8))(this, text);
    return value;
}

/* hook thunk (thiscall, one stack argument, ret 4; returns eax) */
int32_t CC_THISCALL S4R_CConfigManager_LookupDelimitedValue(CConfigManager *self, MsvcString *name)
{
    const int32_t value = self->LookupDelimitedValue(name);
    S4R_NO_TAIL_JUMP();
    return value;
}
