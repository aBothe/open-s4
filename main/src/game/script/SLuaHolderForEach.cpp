/* game/script/SLuaHolderForEach.cpp - SLuaHolder::ForEachGlobal, the thunk of 0x47F900 of S4_Main.exe.
 *
 * Listing of the original (0x47F900 to its ret 4 at 0x47F983; the nop padding after it is not part of the function):
 *   47F900  push esi
 *   47F901  mov esi, ecx
 *   47F903  push edi
 *   47F904  mov eax, [esi]
 *   47F906  mov [0xA340E4], eax            ; holder->Select()
 *   47F90B  call 0x5A4460                  ; BeginBlock
 *   47F910  mov ecx, [esp+0xC]             ; the name (argument 1, after the two pushes)
 *   47F914  push ecx
 *   47F915  call 0x5A3870                  ; GetGlobal(name): the stack index
 *   47F91A  mov edi, eax
 *   47F91C  push edi
 *   47F91D  call 0x5A3950                  ; the tag test (tag -3) of the index
 *   47F922  add esp, 8
 *   47F925  test eax, eax
 *   47F927  je 0x47F97C
 *   47F929  push edi
 *   47F92A  mov [0x7792B8], esi            ; the holder for the callback 0x47F990
 *   47F930  call 0x5A3E10                  ; PushValue(index)
 *   47F935  push 0
 *   47F937  push 0x47F990                  ; the C closure, no upvalues
 *   47F93C  call 0x5A3CD0                  ; PushCClosure(0x47F990, 0)
 *   47F941  mov edx, 0x62CC40              ; "foreach"
 *   47F946  add esp, 0xC
 *   47F949  test edx, edx                  ; always set: the string is the constant address
 *   47F94B  je 0x47F972
 *   47F94D  mov eax, [esi]
 *   47F94F  push edx
 *   47F950  mov [0xA340E4], eax            ; holder->Select() again
 *   47F955  call 0x5A3870                  ; GetGlobal("foreach")
 *   47F95A  mov esi, eax
 *   47F95C  push esi
 *   47F95D  call 0x5A3A30                  ; IsFunction(index)
 *   47F962  add esp, 8
 *   47F965  test eax, eax
 *   47F967  je 0x47F972
 *   47F969  push esi
 *   47F96A  call 0x5A35C0                  ; CallFunction(index)
 *   47F96F  add esp, 4
 *   47F972  mov [0x7792B8], 0
 *   47F97C  call 0x5A44C0                  ; EndBlock
 *   47F981  pop edi
 *   47F982  pop esi
 *   47F983  ret 4
 *
 * The callback 0x47F990 (S4R_SLuaHolder_ForEachCallback, below) reads the holder from 0x7792B8, selects it, converts argument 1 with lua_tostring
 * and argument 2 with lua_tonumber, and returns with the eax of the last call. The callers of 0x47F900 (0x481E86, the
 * script's name command) ignore its eax, so the thunk is void. */

#include "s4.h"
#include "lua/LuaCore.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/ScriptHelpers.hpp"

namespace game::script {

namespace {

/* the holder the foreach callback reads (the global at 0x7792B8) */
SLuaHolder *&CallbackHolder()
{
    return GAME_VAR(SLuaHolder *, EXE_ADDRESS(0x007792B8));
}

/* the C closure that foreach calls for each entry (S4R_SLuaHolder_ForEachCallback, 0x47F990; pushed as the function) */
void *ForEachCallback()
{
    return reinterpret_cast<void *>(&S4R_SLuaHolder_ForEachCallback);
}

/* 1 when the value at the stack index has the tag -3 (lua::IsTable, 0x5A3950); the original takes this test for the table argument */
int HasTableTag(int index)
{
    return lua::IsTable(index);
}

} /* namespace */

/* 0x47F900 (thiscall, one stack argument: the name of a global; ret 4; void): the global with that name is handed to the Lua
   "foreach" function together with a C closure, when it is a table and foreach is a function. The holder is selected first and
   the block of stack use is closed at the end. */
void CC_THISCALL S4R_SLuaHolder_ForEachGlobal(SLuaHolder *self, const char *name)
{
    self->Select();
    lua::BeginBlock();
    const int table = lua::GetGlobal(name);
    if (HasTableTag(table) != 0) {
        CallbackHolder() = self;
        lua::PushObject(table);
        lua::PushCClosure(ForEachCallback(), 0);
        self->Select();
        const int foreach = lua::GetGlobal("foreach");
        if (lua::IsFunction(foreach) != 0)
            lua::CallFunction(foreach);
        CallbackHolder() = nullptr;
    }
    lua::EndBlock();
}

/* 0x47F990 (cdecl, no arguments, plain ret; the Lua C function that foreach calls for each entry, pushed by 0x47F900):
   the holder of the foreach (0x7792B8) is selected, its argument 1 is checked (LuaCheckArg, 0x47F840) and converted with
   lua_tostring (0x5A3AA0; a number on the stack becomes a string), then argument 2 is checked and converted with lua_tonumber
   (0x5A3A50, whose double the original drops with fstp st(0)). Lua 3.2 C functions return void, so no result is set. */
void CC_CDECL S4R_SLuaHolder_ForEachCallback(void)
{
    SLuaHolder *holder = CallbackHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    (void)lua::GetString(lua::Lua2C(1));
    holder = CallbackHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 2);
    (void)lua::GetNumber(lua::Lua2C(2));
}

} /* namespace game::script */
