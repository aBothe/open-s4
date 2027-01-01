/* game/script/SLuaHolderDoString.cpp - the thunk of SLuaHolder::DoString (0x47F3A0 of S4_Main.exe) */

#include "msvc6.h"
#include "game/script/SLuaHolder.hpp"

/* 0x47F3A0 (thiscall, one argument: the chunk's text; ret 4; the result is 0 or 1 in eax): the thunk of SLuaHolder::DoString */
int CC_THISCALL game::script::S4R_SLuaHolder_DoString(SLuaHolder *self, const char *s)
{
    return self->DoString(s);
}
