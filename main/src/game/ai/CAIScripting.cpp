/**
 * @file CAIScripting.cpp
 * @brief CAIScripting (namespace game::ai): slot 0 (the Lua library "AI"), the no-op slots 1 and 2 and the checksum slot 3.
 * @details
 *   The vtable is 0x5F6F78 (no base class). Its Lua tables: constants 0x5F6E60, C functions 0x5F6EC0 and 0x5F6EE8.
 */

/*
 * CAIScripting.cpp - the slots of CAIScripting (vtable 0x5F6F78) that are rebuilt: 0 (registration of the Lua library
 * "AI"), 1 and 2 (no-ops) and 3 (a checksum of a memory stream).
 */
#include "s4.h"
#include "game/ai/CAIScripting.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/SScriptRegEntry.hpp"
#include "io/stream/CMemStream.hpp"
#include "util/Adler32.hpp"

using game::ai::CAIScripting;
using game::ai::CAIPlayerSlotTable;
using game::script::CGameScriptManager;
using game::script::SScriptRegEntry;

namespace {

/* the constants of the library: {name, int} entries, a null name ends the table */
constexpr uintptr_t kConstantTable = 0x005F6E60;
/* the C functions of the library, {name, function}: two tables (SScriptRegEntry), each ends with a null name */
constexpr uintptr_t kFunctionTableA = 0x005F6EC0;
constexpr uintptr_t kFunctionTableB = 0x005F6EE8;

struct ConstantEntry {
    const char *name;
    int32_t     value;
};

/* the Lua calls of the game's Lua, by address (CDECL). The names are those of CGameScriptManager.cpp; the bodies were
   checked against the original. lua_settable is 0x5A3820 (it takes table, key and value); 0x5A37F0 is another function. */

int LuaNewTable() { return reinterpret_cast<int (CC_CDECL *)()>(0x005A3840)(); }      /* an empty table, its stack index */
void LuaBeginBlock() { reinterpret_cast<void (CC_CDECL *)()>(0x005A4460)(); }
void LuaEndBlock() { reinterpret_cast<void (CC_CDECL *)()>(0x005A44C0)(); }
void LuaPushValue(int index) { reinterpret_cast<void (CC_CDECL *)(int)>(0x005A3E10)(index); }
void LuaPushString(const char *s) { reinterpret_cast<void (CC_CDECL *)(const char *)>(0x005A3CA0)(s); }
void LuaPushNumber(double d) { reinterpret_cast<void (CC_CDECL *)(double)>(0x005A3C00)(d); }
void LuaPushCClosure(void *fn, int upvalues) { reinterpret_cast<void (CC_CDECL *)(void *, int)>(0x005A3CD0)(fn, upvalues); }
void LuaSetTable() { reinterpret_cast<void (CC_CDECL *)()>(0x005A3820)(); }        /* table, key and value on the stack */
/* pops the top value and makes it the global name (0x5A38E0). It is not lua_setglobal (0x5A38B0), whose body differs. */
void LuaSetGlobalPop(const char *name) { reinterpret_cast<void (CC_CDECL *)(const char *)>(0x005A38E0)(name); }

}

/* 0x50FEC0 (slot 0, ret 0): the Lua state is the script manager's; the library "AI" is a block: a table made and kept as
   the global "AI", then filled with the constants (pushvalue the table, the name, the number, settable) and with the two
   tables of C functions (pushvalue, the name, the function as a closure of 0 upvalues, settable). The block ends after
   that. */
void CAIScripting::Slot0()
{
    CAIPlayerSlotTable::InitDefaultRows();
    CGameScriptManager *manager = CGameScriptManager::OfGameRun();
    manager->lua->Select();

    LuaBeginBlock();
    const int library = LuaNewTable();
    LuaPushValue(library);
    LuaSetGlobalPop("AI");

    for (const ConstantEntry *e = reinterpret_cast<const ConstantEntry *>(kConstantTable); e->name; e++) {
        LuaPushValue(library);
        LuaPushString(e->name);
        LuaPushNumber(static_cast<double>(e->value));
        LuaSetTable();
    }
    for (const SScriptRegEntry *e = reinterpret_cast<const SScriptRegEntry *>(kFunctionTableA); e->name; e++) {
        LuaPushValue(library);
        LuaPushString(e->name);
        LuaPushCClosure(e->fn, 0);
        LuaSetTable();
    }
    for (const SScriptRegEntry *e = reinterpret_cast<const SScriptRegEntry *>(kFunctionTableB); e->name; e++) {
        LuaPushValue(library);
        LuaPushString(e->name);
        LuaPushCClosure(e->fn, 0);
        LuaSetTable();
    }
    LuaEndBlock();
    /* not a tail call: a tail jump through a register hides this slot's ret from tools/checkrets.py. The callee is
       cdecl with no stack arguments, so the ret stays 0 either way. */
    __asm__ __volatile__("" ::: "memory");
}

void CC_THISCALL S4R_CAIScripting_Slot0(CAIScripting *)
{
    CAIScripting::Slot0();
}

/* 0x50FFB0 (slot 1): ret 4, no body */
void CC_THISCALL S4R_CAIScripting_Slot1(CAIScripting *, uint32_t)
{
}

/* 0x50FFC0 (slot 2): ret 4, no body */
void CC_THISCALL S4R_CAIScripting_Slot2(CAIScripting *, uint32_t)
{
}

/* 0x50FFD0 (slot 3, ret 4): a CMemStream is made by InitDefault and InitEmpty (0x408100, 0x408170); slot 2 of this
   object is called with the stream (the first pass); InitOwned(true) (0x4081A0) gives the stream its buffer of the
   size the first pass left; slot 2 is called again (the second pass); the Adler-32 of the buffer (0x58A740, bytes,
   length, seed) is returned. The stream is then freed (0x408130, 0x4081E0). The original's SEH frame, which frees the
   stream when an exception passes through, is not reproduced: C++ EH is off in this build. */
uint32_t CAIScripting::Slot3(uint32_t seed)
{
    io::stream::CMemStream stream;
    stream.InitDefault();
    stream.InitEmpty();
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 2))(this, &stream);
    stream.InitOwned(true);
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 2))(this, &stream);
    const uint32_t checksum = util::Adler32(stream.base, stream.size, seed);
    stream.Dtor();
    return checksum;
}

uint32_t CC_THISCALL S4R_CAIScripting_Slot3(CAIScripting *self, uint32_t seed)
{
    return self->Slot3(seed);
}

/* 0x510080 (cdecl, no arguments; ret 0): the vptr store only: the global object at 0x805F40 gets the vtable 0x5F6F78 */
void game::ai::CAIScripting::InitGlobal()
{
    GAME_VAR(uint32_t, 0x00805F40u) = 0x005F6F78u;
}

void CC_CDECL S4R_CAIScripting_InitGlobal()
{
    game::ai::CAIScripting::InitGlobal();
    S4R_NO_TAIL_JUMP();
}
