/* game/script/SLuaHolderForEachCount.cpp - SLuaHolder::ForEachGlobalCount, the thunk of 0x47F870 of S4_Main.exe.
 *
 * Listing of the original (0x47F870 to its ret 4 at 0x47F8F2; the nop padding after it is not part of the function):
 *   47F870  push esi
 *   47F871  push edi
 *   47F872  mov edi, ecx                   ; this (the holder)
 *   47F874  mov eax, [edi]
 *   47F876  mov [0xA340E4], eax            ; holder->Select()
 *   47F87B  call 0x5A4460                  ; BeginBlock
 *   47F880  mov ecx, [esp+0xC]             ; the name (argument 1, after the two pushes)
 *   47F884  mov [0x7792B4], 0              ; the count of the callback
 *   47F88E  push ecx
 *   47F88F  call 0x5A3870                  ; GetGlobal(name)
 *   47F894  mov esi, eax
 *   47F896  push esi
 *   47F897  call 0x5A3950                  ; IsTable(index)
 *   47F89C  add esp, 8
 *   47F89F  test eax, eax
 *   47F8A1  je 0x47F8E6
 *   47F8A3  push esi
 *   47F8A4  call 0x5A3E10                  ; PushObject(index)
 *   47F8A9  push 0
 *   47F8AB  push 0x47F9E0                  ; the C closure, no upvalues: inc [0x7792B4] (the count)
 *   47F8B0  call 0x5A3CD0                  ; PushCClosure(0x47F9E0, 0)
 *   47F8B5  mov edx, 0x62CC40              ; "foreach"
 *   47F8BA  add esp, 0xC
 *   47F8BD  test edx, edx                  ; always set: the string is the constant address
 *   47F8BF  je 0x47F8E6
 *   47F8C1  mov eax, [edi]
 *   47F8C3  push edx
 *   47F8C4  mov [0xA340E4], eax            ; holder->Select() again
 *   47F8C9  call 0x5A3870                  ; GetGlobal("foreach")
 *   47F8CE  mov esi, eax
 *   47F8D0  push esi
 *   47F8D1  call 0x5A3A30                  ; IsFunction(index)
 *   47F8D6  add esp, 8
 *   47F8D9  test eax, eax
 *   47F8DB  je 0x47F8E6
 *   47F8DD  push esi
 *   47F8DE  call 0x5A35C0                  ; CallFunction(index)
 *   47F8E3  add esp, 4
 *   47F8E6  call 0x5A44C0                  ; EndBlock
 *   47F8EB  mov eax, [0x7792B4]            ; the count is the result
 *   47F8F0  pop edi
 *   47F8F1  pop esi
 *   47F8F2  ret 4
 *
 * Unlike 0x47F900 (ForEachGlobal) this one does not set the holder of the callback 0x7792B8; its C closure only counts the
 * calls. The result is the count in eax, so the thunk returns int. The closure of the original (0x47F9E0) is pushed here as
 * ForEachCountCallback, a function of this file: only its address differs, and Lua calls it the same way. */

#include "s4.h"
#include "lua/LuaCore.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

namespace {

/* the number of calls the foreach callback has made (the global at 0x7792B4) */
int32_t &ForEachCount()
{
    return GAME_VAR(int32_t, EXE_ADDRESS(0x007792B4));
}

/* the C closure that foreach calls for each entry: counts the call (the original 0x47F9E0, inc dword [0x7792B4]; plain ret) */
void CC_CDECL ForEachCountCallback(void)
{
    ++ForEachCount();
}

/* the closure pushed as the foreach function */
void *CountCallback()
{
    return reinterpret_cast<void *>(&ForEachCountCallback);
}

/* 1 when the value at the stack index has the tag -3 (lua::IsTable, 0x5A3950) */
int HasTableTag(int index)
{
    return lua::IsTable(index);
}

} /* namespace */

/* 0x47F9E0 (cdecl, no stack argument): the counting closure at its own address */
void CC_CDECL S4R_LuaForEachCount(void)
{
    ForEachCountCallback();
}

/* 0x47F870 (thiscall, one stack argument: the name of a global; ret 4; returns eax = the count of the callback's calls):
   the global with that name is handed to the Lua "foreach" function together with a counting C closure, when it is a table
   and foreach is a function. The count is reset after the block is opened and read after it is closed. */
int SLuaHolder::ForEachGlobalCount(const char *name) const
{
    Select();
    lua::BeginBlock();
    ForEachCount() = 0;
    const int table = lua::GetGlobal(name);
    if (HasTableTag(table) != 0) {
        lua::PushObject(table);
        lua::PushCClosure(CountCallback(), 0);
        Select();
        const int foreach = lua::GetGlobal("foreach");
        if (lua::IsFunction(foreach) != 0)
            lua::CallFunction(foreach);
    }
    lua::EndBlock();
    return ForEachCount();
}

int CC_THISCALL S4R_SLuaHolder_ForEachGlobalCount(SLuaHolder *self, const char *name)
{
    const int count = self->ForEachGlobalCount(name);
    S4R_NO_TAIL_JUMP();
    return count;
}

} /* namespace game::script */
