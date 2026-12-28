/* game/CScriptManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSCRIPTMANAGER_HPP
#define S4R_CSCRIPTMANAGER_HPP

#include "msvc6.h"
#include "game/script/CGameScriptManager.hpp"

/* CScriptManager (RTTI, vtable 0x5D6724; the object is also the SScriptRefs of CGameScriptManager, whose refs
 * start at +0x0C): it registers the script functions. The script calls reg_func(f) (a C function of the game,
 * registered with the Lua state at the construction); each function is kept as a Lua reference in refs[], and
 * the event handlers of CGameScriptManager call them. The register flag (+0x10C) is set once the scripts are
 * loaded; it is 0 while they are read. The current manager is the global 0x7792EC. */
namespace game::script {
class CScriptManager {
public:
    /* the current manager (0x7792EC), set by the constructor, cleared by the destructor: a pointer, not the object */
    static CScriptManager *&Current() { return GAME_VAR(CScriptManager *, EXE_ADDRESS(0x007792EC)); }
    /* the name the C function S4R_ScriptRegFunc is registered under: "reg_func" (0x5D6714) */
    static const char *RegName() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x005D6714)); }
    explicit CScriptManager(SLuaHolder *holder);      /* 0x487c60 */
    ~CScriptManager() noexcept(false);                                /* 0x487cd0 (deleting: 0x487cb0) */
    int  FindRef(int value);                          /* 0x487cf0: index of the registered function equal to value, -1 */
    void Register();                                  /* 0x487d50: the argument 1 of the script call is registered */

    const void *vtable;                               /* +0x00 */
    SLuaHolder *holder;                               /* +0x04 */
    int         count;                                /* +0x08: number of registered functions (at most 0x40) */
    int         refs[0x40];                           /* +0x0C: Lua references of the registered functions */
    uint8_t     enabled;                              /* +0x10C */
};
}

static_assert(offsetof(game::script::CScriptManager, refs) == 0x0C, "CScriptManager layout");
static_assert(offsetof(game::script::CScriptManager, enabled) == 0x10C, "CScriptManager layout");

/* the C function the scripts call as reg_func(f) (0x487de0) */
void CC_CDECL S4R_ScriptRegFunc();

/* hook entry points on the original members (qualified calls, with `this` in ECX) */
game::script::CScriptManager *CC_THISCALL S4R_CScriptManager_ctor(game::script::CScriptManager *self, game::script::SLuaHolder *holder);
game::script::CScriptManager *CC_THISCALL S4R_CScriptManager_DeletingDtor(game::script::CScriptManager *self, int flags);
void CC_THISCALL S4R_CScriptManager_dtor(game::script::CScriptManager *self);
int  CC_THISCALL S4R_CScriptManager_FindRef(game::script::CScriptManager *self, int value);
void CC_THISCALL S4R_CScriptManager_Register(game::script::CScriptManager *self);

#endif