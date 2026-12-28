/* game/script/SLuaHolder.hpp - SLuaHolder */
#ifndef S4R_GAME_SCRIPT_SLUAHOLDER_HPP
#define S4R_GAME_SCRIPT_SLUAHOLDER_HPP

#include "msvc6.h"
#include "lua/LuaCore.hpp"

namespace game::script {

/* the Lua state the script manager works with (a pointer to a holder of the lua_State, as the original keeps it) */
struct SLuaHolder {
    void *L;

    /* the current state of the linked Lua (0xA340E4): every lua_* call works on it */
    static void *&CurrentState() { return lua::State(); }
    /* 0x47F3A0 (thiscall, one argument; ret 4; the result is 0 or 1 in eax): selects the holder, then runs the text as a chunk
       (lua::DoString, 0x5A7580). Returns 1 when the status is 0, as DoBuffer does. */
    int DoString(const char *s) const { Select(); return lua::DoString(s) == 0 ? 1 : 0; }
    /* makes this holder's state the current one */
    void Select() const { CurrentState() = L; }
    /* 0x47F870 body (see SLuaHolderForEachCount.cpp): foreach over a global table, returns the callback's call count */
    int ForEachGlobalCount(const char *name) const;
    /* 0x47F100 (stdcall, three arguments; ret 0xC; the result is 0 or 1 in eax): lua_doBuffer(data, size, name) (0x5A75A0),
       returns 1 when the status is 0, else 0. The holder is not used; the original's callers load it into ecx anyway. */
    static int DoBuffer(const void *data, unsigned size, const char *name)
    {
        return lua::DoBuffer(data, size, name) == 0 ? 1 : 0; /* neg, sbb, inc: 1 on success */
    }
};

/* the thunk of SLuaHolder::DoBuffer (defined in CGameScriptManager.cpp) */
int CC_STDCALL S4R_SLuaHolder_DoBuffer(const void *data, unsigned size, const char *name); /* 0x47F100 */
int CC_THISCALL S4R_SLuaHolder_DoString(SLuaHolder *self, const char *s); /* 0x47F3A0 */
void CC_THISCALL S4R_SLuaHolder_ForEachGlobal(SLuaHolder *self, const char *name); /* 0x47F900: foreach over a global table (ret 4) */
void CC_CDECL S4R_SLuaHolder_ForEachCallback(void); /* 0x47F990: the C closure of foreach (Lua C function, plain ret) */
int CC_THISCALL S4R_SLuaHolder_ForEachGlobalCount(SLuaHolder *self, const char *name); /* 0x47F870: foreach that returns the count (ret 4) */

void CC_CDECL S4R_LuaForEachCount(void); /* 0x47F9E0: the counting closure of ForEachGlobalCount */

} /* namespace game::script */

#endif
