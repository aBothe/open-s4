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
#include "game/ai/CAIMain.hpp"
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

/* 0x5A35A0 (cdecl, one argument, ret 0) gives the stack index of argument n; 0x5A3A50 (cdecl, the index, ret 0) gives its
   number as a double in st0; _ftol (0x5B043E) truncates it, which the (int32_t) cast does too. */
int32_t CAIScripting::ArgInt(int index)
{
    const uint32_t slot = reinterpret_cast<uint32_t (CC_CDECL *)(int)>(0x005A35A0)(index);
    const double number = reinterpret_cast<double (CC_CDECL *)(uint32_t)>(0x005A3A50)(slot);
    return static_cast<int32_t>(number);
}

/* 0x50F7D0 (cdecl, no arguments, ret 0): the Lua state is the global at 0x7792A0; the dword that its +0xC pointer points
   at is stored at 0xA340E4 (the frame the argument helper reads), then argument 1 is returned truncated. */
int32_t CAIScripting::ReadFirstArg()
{
    const uint32_t state = GAME_VAR(uint32_t, 0x007792A0u);
    const uint32_t frame = *reinterpret_cast<const uint32_t *>(state + 0x0C);
    GAME_VAR(uint32_t, 0x00A340E4u) = *reinterpret_cast<const uint32_t *>(frame);
    return ArgInt(1);
}

/* 0x50F720 (Lua NewSquad, cdecl, ret 0): the arguments are read in order: kind (ReadFirstArg), a, b, c. The kind must be
   1..8 with its team (0x8076DC, a dword per player) above 0; a must be 7 or 9 (the call is made), or 8 or 13 (the call is
   made when c and b are both below the map width at 0x7D8948, unsigned). The call is the AI manager's slot 11 (0x2C) with
   (0x1C, kind, a, b << 16 | c). Without the call, eax is c; with it, the slot's result. */
uint32_t CAIScripting::NewSquad()
{
    const int32_t kind = ReadFirstArg();
    const int32_t a = ArgInt(2);
    const int32_t b = ArgInt(3);
    const int32_t c = ArgInt(4);
    const uint32_t result = static_cast<uint32_t>(c);

    if (static_cast<uint32_t>(kind - 1) > 7u) {
        return result;
    }
    if (GAME_VAR(int32_t, 0x008076DCu + static_cast<uint32_t>(kind) * 4u) <= 0) {
        return result;
    }
    if (a != 7 && a != 9) {
        if (a != 8 && a != 13) {
            return result;
        }
        const uint32_t width = GAME_VAR(uint32_t, 0x007D8948u);
        if (!(static_cast<uint32_t>(c) < width && static_cast<uint32_t>(b) < width)) {
            return result;
        }
    }
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    const uint32_t packed = (static_cast<uint32_t>(c) << 16) | static_cast<uint32_t>(b);
    return ((uint32_t (CC_THISCALL *)(void *, uint32_t, int32_t, int32_t, uint32_t))VFUNC(ai, 11))(ai, 0x1Cu, kind, a, packed);
}

/* the flag of one AI slot: the slot's value4 (0x805F4C + slot * 0x17C) gets the bit set when the flag is 0, else it is
   cleared; the result is the address of that dword. The slot must be 1..8 (else eax is the value). */
namespace {
uint32_t SetSlotFlagBit(int32_t slotIndex, int32_t value, uint32_t bit)
{
    auto &slot = game::ai::CAIPlayerSlotTable::Instance().slots[slotIndex];
    if (value == 0) {
        slot.value4 |= bit;
    } else {
        slot.value4 &= ~bit;
    }
    return reinterpret_cast<uint32_t>(&slot.value4);
}
}

/* 0x50FC90 (Lua DarkTribeUseShamans, cdecl, ret 0): the player must be HasPlayer (slot 10, 0x50B0C0). Then value 2 is
   read; a player 1..8 gets bit 0x20000000 set when the value is 0, else cleared. Exits: not HasPlayer gives 0 (the
   callee's upper eax bits are not reproduced), a player out of 1..8 gives value, the others the slot's address. */
uint32_t CAIScripting::DarkTribeUseShamans()
{
    const int32_t player = ReadFirstArg();
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    if (!((bool (CC_THISCALL *)(void *, int32_t))VFUNC(ai, 10))(ai, player)) {
        return 0;
    }
    const int32_t value = ArgInt(2);
    if (player < 1 || player > 8) {
        return static_cast<uint32_t>(value);
    }
    return SetSlotFlagBit(player, value, 0x20000000u);
}

/* 0x50FD20 (Lua DarkTribeDbgIgnoreFighters, cdecl, ret 0): as DarkTribeUseShamans, with bit 0x40000000 and the test
   reversed (the bit is set when the value is not 0). */
uint32_t CAIScripting::DarkTribeDbgIgnoreFighters()
{
    const int32_t player = ReadFirstArg();
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    if (!((bool (CC_THISCALL *)(void *, int32_t))VFUNC(ai, 10))(ai, player)) {
        return 0;
    }
    const int32_t value = ArgInt(2);
    if (player < 1 || player > 8) {
        return static_cast<uint32_t>(value);
    }
    /* SetSlotFlagBit sets the bit for a 0 argument, so the argument is 1 when the value is 0 (the bit is cleared then) */
    return SetSlotFlagBit(player, value == 0 ? 1 : 0, 0x40000000u);
}

/* 0x50FDB0 (Lua GuardRegion, cdecl, ret 0): the kind must be 1..8 with team (0x8076DC) above 0, and the value 1..16;
   then the dword at 0x7D8D54 + (kind * 16 + value) * 4 gets bit 0 set. Exits: kind - 1 when the kind is out of range; the
   kind - 1 with its low byte replaced by the team test (setg) when the team is not above 0; the value when it is out of
   range; the entry's address otherwise. */
uint32_t CAIScripting::GuardRegion()
{
    const int32_t kind = ReadFirstArg();
    const uint32_t kindMinus1 = static_cast<uint32_t>(kind - 1);
    if (kindMinus1 > 7u) {
        return kindMinus1;
    }
    const int32_t team = GAME_VAR(int32_t, 0x008076DCu + static_cast<uint32_t>(kind) * 4u);
    if (team <= 0) {
        return kindMinus1 & 0xFFFFFF00u;
    }
    const int32_t value = ArgInt(2);
    const uint32_t valueMinus1 = static_cast<uint32_t>(value - 1);
    if (valueMinus1 >= 0x10u) {
        return static_cast<uint32_t>(value);
    }
    const uint32_t index = static_cast<uint32_t>(kind) * 16u + static_cast<uint32_t>(value);
    uint32_t *entry = &reinterpret_cast<uint32_t *>(0x007D8D54u)[index];
    *entry |= 1u;
    return reinterpret_cast<uint32_t>(entry);
}

/* 0x50FE20 (Lua DbgSaveCfgVars, cdecl, ret 0): the config manager (GetConfig, 0x5994E0) gets its slot 9 (0x24) with the
   section "AI" (0x628DAC) and the file "Log\AICfgVars.txt" (0x65F77C); the result is returned. */
uint32_t CAIScripting::DbgSaveCfgVars()
{
    config::CConfigManager *config = S4R_GetConfig();
    return ((uint32_t (CC_THISCALL *)(void *, const char *, const char *))VFUNC(config, 9))(
        config, reinterpret_cast<const char *>(0x00628DACu), reinterpret_cast<const char *>(0x0065F77Cu));
}

int32_t CC_CDECL S4R_CAIScripting_ReadFirstArg(void)
{
    return CAIScripting::ReadFirstArg();
}

uint32_t CC_CDECL S4R_CAIScripting_NewSquad(void)
{
    return CAIScripting::NewSquad();
}

uint32_t CC_CDECL S4R_CAIScripting_DarkTribeUseShamans(void)
{
    return CAIScripting::DarkTribeUseShamans();
}

uint32_t CC_CDECL S4R_CAIScripting_DarkTribeDbgIgnoreFighters(void)
{
    return CAIScripting::DarkTribeDbgIgnoreFighters();
}

uint32_t CC_CDECL S4R_CAIScripting_GuardRegion(void)
{
    return CAIScripting::GuardRegion();
}

uint32_t CC_CDECL S4R_CAIScripting_DbgSaveCfgVars(void)
{
    return CAIScripting::DbgSaveCfgVars();
}
