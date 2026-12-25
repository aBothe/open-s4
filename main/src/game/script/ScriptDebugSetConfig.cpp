/**
 * @file ScriptDebugSetConfig.cpp
 * @brief the Lua command "scv" of the debug library dbg of S4_Main.exe (0x484670; namespace game::script)
 * @details
 *   dbg.scv(section, key, value [, index]). The configuration manager (g_pConfig, 0xA32A34) is asked for the variable of
 *   the section and key; when it has the key and a variable, the value is written:
 *     - without index: the variable's virtual slot 8 (SetValue: CStaticConfigVarInt stores the dword at +8, CConfigVarArray
 *       does nothing);
 *     - with index, when the variable is an array (type byte +5 == 2): the cell at index is set when 0 <= index < count
 *       (count byte +6), the cell pointer comes from virtual slot 4 (CConfigVarArray returns +8) and is skipped when null;
 *     - with index and any other type: nothing is written.
 *   Argument 1 (section) and 2 (key) are checked strings (LuaCheckArg, lua_tostring); argument 3 is lua_tonumber truncated
 *   like _ftol; argument 4 is read only when lua_getparam(4) gives an index (then it is checked and truncated the same way).
 *
 *   The two strings are std::string objects of MSVCP60 (msvc6::MsvcString). They are released by the destructor's _Tidy
 *   (Free) on the paths that return from the type test, and by the refcount release (ReleaseShared) on the common exit, as
 *   the original does. The config calls are the virtual functions of CConfigManager: slot 11 (0x598F30: bool, the section
 *   and key are known), slot 6 (0x596790: the CConfigVar pointer or null).
 *
 *   The original keeps an allocator byte in each string that copies a stack byte (uninitialised); the rebuilt strings clear it.
 *   The allocator byte is not read by any code, so this is not visible.
 *
 *   Listing of the original (0x484670 to its ret at 0x484851; the others at 0x4848CF and 0x484934 are the same epilogue):
 *   484670  push -1 / push 0x5B4A82 / fs:[0] frame (unwind states of the two strings)
 *   484685  sub esp, 0x24
 *   484688  eax = OfGameRun(); esi = eax->lua (+0x0C); ebp = 0; bl = 0 (the index flag)
 *   48469E  S1.Tidy(false)                  ; std::string S1 (the section), empty
 *   4846B6  S2.Tidy(false)                  ; std::string S2 (the key), empty
 *   4846D2  Select(holder); LuaCheckArg(holder, 1)
 *   4846D7  s = ToString(GetParam(1)); if s != 0 then S1.append(s, strlen(s))
 *   484705  Select; LuaCheckArg(holder, 2); s = ToString(GetParam(2)); if s != 0 then S2.append(s, strlen(s))
 *   484744  Select; LuaCheckArg(holder, 3); edi = _ftol(ToNumber(GetParam(3)))
 *   484769  Select; if GetParam(4) != 0 { Select; LuaCheckArg(holder, 4); ebp = _ftol(ToNumber(GetParam(4))); bl = 1 }
 *   4847A8  sec = S1 ([esp+0x28]) and key = S2 ([esp+0x18]) as c strings (the empty string when no buffer); g_pConfig
 *   4847C4  if (!g_pConfig->vslot11(sec, key)) goto tail       ; bool in al
 *   4847F3  var = g_pConfig->vslot6(sec, key); if (!var) goto tail
 *   48480C  if (!bl) { var->vslot8(edi); goto tail }
 *   484814  if (var->type != 2) { S2.Tidy(true); S1.Tidy(true); return }
 *   484852  if (0 <= ebp && ebp < var->count) { cells = var->vslot4(); if (cells) cells[ebp] = edi; }
 *   48486D  (out of range) the same as the tail
 *   tail (4848DA):  S2.ReleaseShared; S1.ReleaseShared; return
 */

#include "s4.h"
#include "lua/LuaCore.hpp"
#include "msvc6_string.h"
#include "config/CConfigManager.hpp"
#include "config/CConfigVar.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptDebugSetConfig.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/SLuaHolder.hpp"
#include "UnwindGuard.hpp"

namespace game::script {

namespace {

const uint8_t kArrayVarType = 2; /* the type byte (+5) of CConfigVarArray; the other variables have 1 */

/* the text of a Lua string argument appended to an empty std::string (msvcp append, 0x5C13BC); a null text is skipped */
void AppendText(msvc6::MsvcString &s, const char *text)
{
    if (text != nullptr)
        msvcp_string_append(&s, text, static_cast<unsigned>(strlen(text)));
}

/* the config manager's slot 11 (0x598F30): true when the section has the key (bool in al) */
bool HasConfigKey(config::CConfigManager *manager, const char *section, const char *key)
{
    return ((bool (CC_THISCALL *)(config::CConfigManager *, const char *, const char *))VFUNC(manager, 11))(manager, section, key);
}

/* the config manager's slot 6 (0x596790): the variable of the section and key, or null */
config::CConfigVar *FindConfigVar(config::CConfigManager *manager, const char *section, const char *key)
{
    return ((config::CConfigVar * (CC_THISCALL *)(config::CConfigManager *, const char *, const char *))VFUNC(manager, 6))(manager, section, key);
}

/* the variable's slot 8 (SetValue, 0x4312B0 for CStaticConfigVarInt; a no-op for CConfigVarArray at 0x431330) */
void SetConfigVarValue(config::CConfigVar *var, int32_t value)
{
    ((void (CC_THISCALL *)(config::CConfigVar *, int32_t))VFUNC(var, 8))(var, value);
}

/* the variable's slot 4 (0x599B90 for CConfigVarArray: the cells at +8) */
int32_t *ConfigVarCells(config::CConfigVar *var)
{
    return ((int32_t * (CC_THISCALL *)(config::CConfigVar *))VFUNC(var, 4))(var);
}

} /* namespace */

/* 0x484670 (cdecl, no arguments, plain ret; dbg.scv(section, key, value [, index])): see the file comment */
void CC_CDECL S4R_LuaDbgSetConfigValue(void)
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;

    msvc6::MsvcString section;
    section.InitEmpty();
    msvc6::UnwindGuard freeSection([&] { section.Free(); });
    msvc6::MsvcString key;
    key.InitEmpty();
    msvc6::UnwindGuard freeKey([&] { key.Free(); });

    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    AppendText(section, lua::ToString(lua::GetParam(1)));

    holder->Select();
    S4R_LuaCheckArg(holder, 2);
    AppendText(key, lua::ToString(lua::GetParam(2)));

    const int32_t value = ReadIntArgument(holder, 3);

    holder->Select();
    bool hasIndex = false;
    int32_t index = 0;
    if (lua::GetParam(4) != 0) {
        index = ReadIntArgument(holder, 4);
        hasIndex = true;
    }

    const char *sectionText = section.CStr();
    const char *keyText = key.CStr();
    config::CConfigManager *manager = config::CConfigManager::Current();
    if (HasConfigKey(manager, sectionText, keyText)) {
        config::CConfigVar *var = FindConfigVar(manager, sectionText, keyText);
        if (var != nullptr) {
            if (!hasIndex) {
                SetConfigVarValue(var, value);
            } else if (var->m_flag5 != kArrayVarType) {
                /* not an array: both strings are destroyed with _Tidy and the function returns */
                freeKey.Dismiss();
                freeSection.Dismiss();
                key.Free();
                section.Free();
                return;
            } else if (index >= 0 && index < static_cast<int32_t>(var->m_flag6)) {
                int32_t *cells = ConfigVarCells(var);
                if (cells != nullptr)
                    cells[index] = value;
            }
        }
    }

    /* the common exit: the key, then the section, are released by the refcount (ReleaseShared) */
    freeKey.Dismiss();
    freeSection.Dismiss();
    key.ReleaseShared();
    section.ReleaseShared();
}

} /* namespace game::script */
