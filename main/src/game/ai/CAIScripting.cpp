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
#include "lua/LuaCore.hpp"
#include "game/ai/CAIScripting.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ai/CAIAreaTable.hpp"
#include "game/map/CellIndex.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/SScriptRegEntry.hpp"
#include "io/stream/CMemStream.hpp"
#include "util/Adler32.hpp"
#include "game/script/ScriptNamedRangeNatives.hpp"
#include "game/UnownedFunctions_Wave11.hpp"

using game::ai::CAIScripting;
using game::ai::CAIPlayerSlotTable;
using game::script::CGameScriptManager;
using game::script::SScriptRegEntry;

extern "C" uint32_t S4R_AIScriptingObject = 0;

namespace {

/* the C functions of the library, {name, function}: two tables (SScriptRegEntry), each ends with a null name */
const SScriptRegEntry kFunctionTableA[] = { /* 0x5F6EC0 */
    {"DbgTst",                 reinterpret_cast<void *>(&game::unowned::S4R_NoOp_50FE10)},
    {"DbgSaveCfgVars",         reinterpret_cast<void *>(&S4R_CAIScripting_DbgSaveCfgVars)},
    {"DefineRegion",           reinterpret_cast<void *>(&S4R_CAIScripting_DefineRegion)},
    {"DeactivateAllPlayerAIs", reinterpret_cast<void *>(&game::unowned::S4R_ForwardToAiSlot9_50F710)},
    {nullptr, nullptr},
};
const SScriptRegEntry kFunctionTableB[] = { /* 0x5F6EE8 */
    {"SetPlayerVar",               reinterpret_cast<void *>(&game::script::S4R_LuaSetNamedRangeRow)},
    {"AttackNow",                  reinterpret_cast<void *>(&S4R_CAIScripting_AttackNow)},
    {"DarkTribeUseShamans",        reinterpret_cast<void *>(&S4R_CAIScripting_DarkTribeUseShamans)},
    {"DarkTribeUseDarkGardeners",  reinterpret_cast<void *>(&S4R_CAIScripting_DarkTribeUseDarkGardeners)},
    {"DarkTribeDbgIgnoreFighters", reinterpret_cast<void *>(&S4R_CAIScripting_DarkTribeDbgIgnoreFighters)},
    {"GuardRegion",                reinterpret_cast<void *>(&S4R_CAIScripting_GuardRegion)},
    {"DbgPrt",                     reinterpret_cast<void *>(&S4R_CAIScripting_DbgPrt)},
    {"CastGratisSpell",            reinterpret_cast<void *>(&S4R_CAIScripting_CastGratisSpell)},
    {"SetFlagBits",                reinterpret_cast<void *>(&S4R_CAIScripting_SetFlagBits)},
    {"ClearFlagBits",              reinterpret_cast<void *>(&S4R_CAIScripting_ClearFlagBits)},
    {"NewSquad",                   reinterpret_cast<void *>(&S4R_CAIScripting_NewSquad)},
    {nullptr, nullptr},
};

struct ConstantEntry {
    const char *name;
    int32_t     value;
};

/* the constants of the library (0x5F6E60 in the exe): {name, int} entries, a null name ends the table */
#include "game/ai/CAIScriptingConstants.inc"

/* the Lua calls of the game's Lua, by address (CDECL). The names are those of CGameScriptManager.cpp; the bodies were
   checked against the original. lua_settable is 0x5A3820 (it takes table, key and value); 0x5A37F0 is another function. */

int LuaNewTable() { return lua::CreateTable(); }      /* an empty table, its stack index */
void LuaBeginBlock() { lua::BeginBlock(); }
void LuaEndBlock() { lua::EndBlock(); }
void LuaPushValue(int index) { lua::PushObject(index); }
void LuaPushString(const char *s) { lua::PushString(s); }
void LuaPushNumber(double d) { lua::PushNumber(d); }
void LuaPushCClosure(void *fn, int upvalues) { lua::PushCClosure(fn, upvalues); }
void LuaSetTable() { lua::RawSetTable(); }        /* table, key and value on the stack */
/* pops the top value and makes it the global name (0x5A38E0). It is not lua_setglobal (0x5A38B0), whose body differs. */
void LuaSetGlobalPop(const char *name) { lua::RawSetGlobal(name); }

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

    for (const ConstantEntry *e = kConstantEntries; e->name; e++) {
        LuaPushValue(library);
        LuaPushString(e->name);
        LuaPushNumber(static_cast<double>(e->value));
        LuaSetTable();
    }
    for (const SScriptRegEntry *e = kFunctionTableA; e->name; e++) {
        LuaPushValue(library);
        LuaPushString(e->name);
        LuaPushCClosure(e->fn, 0);
        LuaSetTable();
    }
    for (const SScriptRegEntry *e = kFunctionTableB; e->name; e++) {
        LuaPushValue(library);
        LuaPushString(e->name);
        LuaPushCClosure(e->fn, 0);
        LuaSetTable();
    }
    LuaEndBlock();
    /* not a tail call: a tail jump through a register hides this slot's ret from tools/checkrets.py. The callee is
       cdecl with no stack arguments, so the ret stays 0 either way. */
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CAIScripting_Slot0(CAIScripting *self)
{
    self->Slot0();
    S4R_NO_TAIL_JUMP();
}

/* 0x50FFB0 (slot 1): ret 4, no body */
void CAIScripting::Slot1(uint32_t)
{
}

/* 0x50FFB0 (slot 1, thunk): ret 4 */
void CC_THISCALL S4R_CAIScripting_Slot1(CAIScripting *self, uint32_t arg)
{
    self->Slot1(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x50FFC0 (slot 2): ret 4, no body */
void CAIScripting::Slot2(uint32_t)
{
}

/* 0x50FFC0 (slot 2): ret 4, no body */
void CC_THISCALL S4R_CAIScripting_Slot2(CAIScripting *self, uint32_t arg)
{
    self->Slot2(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x50FFD0 (slot 3, ret 4): a CMemStream is made by InitDefault and InitEmpty (0x408100, 0x408170); slot 2 of this
   object is called with the stream (the first pass); InitOwned(true) (0x4081A0) gives the stream its buffer of the
   size the first pass left; slot 2 is called again (the second pass); the Adler-32 of the buffer (0x58A740, bytes,
   length, seed) is returned. The stream is then freed (0x408130, 0x4081E0). The original's SEH frame, which frees the
   stream when an exception passes through, is not reproduced: C++ EH is off in this build. */
uint32_t CAIScripting::Slot3(uint32_t seed)
{
    io::stream::CMemStream stream;
    stream.InitEmpty();
    Slot2(reinterpret_cast<uint32_t>(&stream));
    stream.InitOwned(true);
    Slot2(reinterpret_cast<uint32_t>(&stream));
    const uint32_t checksum = util::Adler32(stream.base, stream.size, seed);
    return checksum;
}

uint32_t CC_THISCALL S4R_CAIScripting_Slot3(CAIScripting *self, uint32_t seed)
{
    const uint32_t checksum = self->Slot3(seed);
    S4R_NO_TAIL_JUMP();
    return checksum;
}

/* 0x510080 (cdecl, no arguments; ret 0): the vptr store only: the global object at 0x805F40 gets the vtable 0x5F6F78 */
void game::ai::CAIScripting::InitGlobal()
{
    new (&S4R_AIScriptingObject) CAIScripting();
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
    const uint32_t slot = lua::Lua2C(index);
    const double number = lua::GetNumber(slot);
    return static_cast<int32_t>(number);
}

/* 0x50F7D0 (cdecl, no arguments, ret 0): the Lua state is the global at 0x7792A0; the dword that its +0xC pointer points
   at is stored at 0xA340E4 (the frame the argument helper reads), then argument 1 is returned truncated. */
int32_t CAIScripting::ReadFirstArg()
{
    const uint32_t state = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::script::CGameScriptManager::OfGameRun()));
    const uint32_t frame = *reinterpret_cast<const uint32_t *>(state + 0x0C);
    game::script::SLuaHolder::CurrentState() = reinterpret_cast<void *>(*reinterpret_cast<const uint32_t *>(frame));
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
    if (game::CPlayerManager::Team(kind) <= 0) {
        return result;
    }
    if (a != 7 && a != 9) {
        if (a != 8 && a != 13) {
            return result;
        }
        const uint32_t width = game::map::CellStride();
        if (!(static_cast<uint32_t>(c) < width && static_cast<uint32_t>(b) < width)) {
            return result;
        }
    }
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    const uint32_t packed = (static_cast<uint32_t>(c) << 16) | static_cast<uint32_t>(b);
    return ai->CallEvent(0x1Cu, kind, a, static_cast<int32_t>(packed));
}

/* the flag of one AI slot: the slot's flagBits (0x805F4C + slot * 0x17C) gets the bit set when the flag is 0, else it is
   cleared; the result is the address of that dword. The slot must be 1..8 (else eax is the value). */
namespace {
uint32_t SetSlotFlagBit(int32_t slotIndex, int32_t value, uint32_t bit)
{
    auto &slot = game::ai::CAIPlayerSlotTable::Instance().slots[slotIndex];
    if (value == 0) {
        slot.flagBits |= bit;
    } else {
        slot.flagBits &= ~bit;
    }
    return reinterpret_cast<uint32_t>(&slot.flagBits);
}
}

/* 0x50FC90 (Lua DarkTribeUseShamans, cdecl, ret 0): the player must be HasPlayer (slot 10, 0x50B0C0). Then value 2 is
   read; a player 1..8 gets bit 0x20000000 set when the value is 0, else cleared. Exits: not HasPlayer gives 0 (the
   callee's upper eax bits are not reproduced), a player out of 1..8 gives value, the others the slot's address. */
uint32_t CAIScripting::DarkTribeUseShamans()
{
    const int32_t player = ReadFirstArg();
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    if (!ai->HasPlayer(player)) {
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
    if (!ai->HasPlayer(player)) {
        return 0;
    }
    const int32_t value = ArgInt(2);
    if (player < 1 || player > 8) {
        return static_cast<uint32_t>(value);
    }
    /* SetSlotFlagBit sets the bit for a 0 argument, so the argument is 1 when the value is 0 (the bit is cleared then) */
    return SetSlotFlagBit(player, value == 0 ? 1 : 0, 0x40000000u);
}

/* 0x50FDB0 (Lua GuardRegion, cdecl, ret 0): the kind must be 1..8 with team (0x8076DC) above 0, and the value 1..15;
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
    const int32_t team = game::CPlayerManager::Team(kind);
    if (team <= 0) {
        return kindMinus1 & 0xFFFFFF00u;
    }
    const int32_t value = ArgInt(2);
    const uint32_t valueMinus1 = static_cast<uint32_t>(value - 1);
    if (valueMinus1 >= 0x0Fu) {
        return static_cast<uint32_t>(value);
    }
    const uint32_t index = static_cast<uint32_t>(kind) * 16u + static_cast<uint32_t>(value);
    uint32_t *entry = &reinterpret_cast<uint32_t *>(game::ai::CAIAreaTable::Instance().block)[index];
    *entry |= 1u;
    return reinterpret_cast<uint32_t>(entry);
}

/* 0x50FA10 (cdecl, one argument: the Lua index; ret 0; name is a guess): the argument's stack slot (0x5A35A0) must be a
   number (lua_isnumber, 0x5A39D0), else -1. The number (0x5A3A50) is truncated (_ftol); below 0 the result is -2. */
int32_t CAIScripting::ArgNonNegative(int index)
{
    const uint32_t slot = lua::Lua2C(index);
    if (lua::IsNumber(slot) == 0) {
        return -1;
    }
    const double number = lua::GetNumber(slot);
    const int32_t value = static_cast<int32_t>(number);
    return value >= 0 ? value : -2;
}

/* 0x50FA50 (Lua CastGratisSpell, cdecl, ret 0): the player is ReadFirstArg. Without HasPlayer (slot 10) the raw eax of that
   call is the result. Else arguments 2, 3 and 4 are read in that order, and CPriestRole::CastSpell (0x4B6E50) is called with
   (player, spell, x, y, flags 1, id 0); its result is the result. */
uint32_t CAIScripting::CastGratisSpell()
{
    const int32_t player = ReadFirstArg();
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    const uint32_t hasPlayer = ai->CallHasPlayerWord(player);
    if ((hasPlayer & 0xFFu) == 0) {
        return hasPlayer;
    }
    const int32_t spell = ArgInt(2);
    const int32_t x = ArgInt(3);
    const int32_t y = ArgInt(4);
    return static_cast<uint32_t>(game::roles::settlers::CPriestRole::CastSpell(player, spell, x, y, 1u, 0));
}

/* 0x50FAC0 (Lua DbgPrt, cdecl, ret 0): the first argument is passed to the AI manager's slot 14 (thiscall, ret 4, a no-op);
   a Lua native has no result, so 0. */
uint32_t CAIScripting::DbgPrt()
{
    const int32_t arg = ReadFirstArg();
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    ai->NoOpSlot14(arg);
    return 0;
}

/* 0x50FAE0 (Lua AttackNow, cdecl, ret 0): HasPlayer (slot 10) for the player, else its raw eax is the result. Then the
   arguments 2 and 3 are read and the event slot 11 is called with (0x1B, player, arg 2, arg 3); its eax is the result. */
uint32_t CAIScripting::AttackNow()
{
    const int32_t player = ReadFirstArg();
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    const uint32_t hasPlayer = ai->CallHasPlayerWord(player);
    if ((hasPlayer & 0xFFu) == 0) {
        return hasPlayer;
    }
    const int32_t a = ArgInt(2);
    const int32_t b = ArgInt(3);
    return ai->CallEvent(0x1Bu, player, a, b);
}

/* 0x50FB40 (Lua SetFlagBits, cdecl, ret 0): HasPlayer, else the raw eax. Then argument 2 (the value) is read. A player out
   of 1..8 gives the value; else flagBits of that slot gets the value ORed in (no bit test), and the value is the result. */
uint32_t CAIScripting::SetFlagBits()
{
    const int32_t player = ReadFirstArg();
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    const uint32_t hasPlayer = ai->CallHasPlayerWord(player);
    if ((hasPlayer & 0xFFu) == 0) {
        return hasPlayer;
    }
    const uint32_t value = static_cast<uint32_t>(ArgInt(2));
    if (player < 1 || player > 8) {
        return value;
    }
    auto &slot = game::ai::CAIPlayerSlotTable::Instance().slots[player];
    slot.flagBits |= value;
    return value;
}

/* 0x50FBA0 (Lua ClearFlagBits, cdecl, ret 0): as SetFlagBits, but flagBits gets the complement of the value ANDed in, and
   the complement is the result. A player out of 1..8 gives the value itself. */
uint32_t CAIScripting::ClearFlagBits()
{
    const int32_t player = ReadFirstArg();
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    const uint32_t hasPlayer = ai->CallHasPlayerWord(player);
    if ((hasPlayer & 0xFFu) == 0) {
        return hasPlayer;
    }
    const uint32_t value = static_cast<uint32_t>(ArgInt(2));
    if (player < 1 || player > 8) {
        return value;
    }
    const uint32_t complement = ~value;
    auto &slot = game::ai::CAIPlayerSlotTable::Instance().slots[player];
    slot.flagBits &= complement;
    return complement;
}

/* 0x50FC00 (Lua DarkTribeUseDarkGardeners, cdecl, ret 0): as DarkTribeUseShamans, with bit 0x10000000. A player out of
   1..8 gives the value; else the bit is set for a 0 value and cleared otherwise, and the slot's address is the result. */
uint32_t CAIScripting::DarkTribeUseDarkGardeners()
{
    const int32_t player = ReadFirstArg();
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    const uint32_t hasPlayer = ai->CallHasPlayerWord(player);
    if ((hasPlayer & 0xFFu) == 0) {
        return hasPlayer;
    }
    const int32_t value = ArgInt(2);
    if (player < 1 || player > 8) {
        return static_cast<uint32_t>(value);
    }
    return SetSlotFlagBit(player, value, 0x10000000u);
}

/* 0x50FE20 (Lua DbgSaveCfgVars, cdecl, ret 0): the config manager (GetConfig, 0x5994E0) gets its slot 9 (0x24) with the
   section "AI" (0x628DAC) and the file "Log\AICfgVars.txt" (0x65F77C); the result is returned. */
uint32_t CAIScripting::DbgSaveCfgVars()
{
    ::config::CConfigManager *config = S4R_GetConfig();
    return ((uint32_t (CC_THISCALL *)(void *, const char *, const char *))VFUNC(config, 9))(
        config, "AI", "Log\\AICfgVars.txt");
}

/* 0x50F960 (guess name; cdecl, six stack arguments, plain ret): the numbers of the arguments a, a+1 and a+2 come from
   0x50FA10 (called as is: -1 when the argument is not a number, -2 when the truncated number is negative). The first
   value is clamped to lo..hi when it is not negative; the second and third likewise. Then, when the first value is not
   negative, a second value of -1 becomes the first, and a third value of -1 becomes the second (when that is not
   negative). The outs receive the three values. eax is the third value with its low byte set to 1 when all three are
   not negative, else 0. */
uint32_t CAIScripting::ReadThreeArgs(int32_t a, int32_t lo, int32_t hi, int32_t *out0, int32_t *out1, int32_t *out2)
{
    int32_t x = ArgNonNegative(a);
    int32_t y = ArgNonNegative(a + 1);
    int32_t z = ArgNonNegative(a + 2);

    if (x >= 0) {
        if (x < lo) {
            x = lo;
        } else if (x > hi) {
            x = hi;
        }
    }
    if (y >= 0) {
        if (y < lo) {
            y = lo;
        } else if (y > hi) {
            y = hi;
        }
    }
    if (z >= 0) {
        if (z < lo) {
            z = lo;
        } else if (z > hi) {
            z = hi;
        }
    }
    if (x >= 0) {
        if (y == -1) {
            y = x;
        }
        if (y >= 0 && z == -1) {
            z = y;
        }
    }

    *out0 = x;
    *out1 = y;
    *out2 = z;
    const bool allSet = z >= 0 && y >= 0 && x >= 0;
    return (static_cast<uint32_t>(z) & 0xFFFFFF00u) | (allSet ? 1u : 0u);
}

/* 0x50F670 (Lua DefineRegion, cdecl, ret 0): the arguments are read in order: the index (ReadFirstArg, which also stores the
   Lua frame), a (2), b (3) and used (4). Only an index of 1..15 (index - 1 below 0xF, the original's test), with a and b both
   below the map stride (unsigned) and used above 0, calls CAIAreaTable::SetEntry (0x50AB80) with (index, a, b, used). Every
   other exit returns used. The original's eax after the setter is the table's highest index before the call (the setter's
   store path leaves it in eax), so the call returns that value, read here before the call. Lua 3.2 C functions are void, so
   the script does not see it. */
uint32_t CAIScripting::DefineRegion()
{
    const int32_t regionIndex = ReadFirstArg();
    const int32_t a = ArgInt(2);
    const int32_t b = ArgInt(3);
    const int32_t used = ArgInt(4);
    const uint32_t result = static_cast<uint32_t>(used);

    if (static_cast<uint32_t>(regionIndex - 1) >= 0x0Fu) {
        return result;
    }
    const uint32_t width = game::map::CellStride();
    if (!(static_cast<uint32_t>(b) < width && static_cast<uint32_t>(a) < width)) {
        return result;
    }
    if (used <= 0) {
        return result;
    }
    game::ai::CAIAreaTable &area = game::ai::CAIAreaTable::Instance();
    const uint32_t previousHighest = static_cast<uint32_t>(area.highest);
    area.SetEntry(static_cast<uint32_t>(regionIndex), static_cast<uint32_t>(a), static_cast<uint32_t>(b), used);
    return previousHighest;
}

uint32_t CC_CDECL S4R_CAIScripting_DefineRegion(void)
{
    return CAIScripting::DefineRegion();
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

uint32_t CC_CDECL S4R_CAIScripting_ReadThreeArgs(int32_t a, int32_t lo, int32_t hi, int32_t *out0, int32_t *out1, int32_t *out2)
{
    return CAIScripting::ReadThreeArgs(a, lo, hi, out0, out1, out2);
}

int32_t CC_CDECL S4R_CAIScripting_ArgNonNegative(int32_t index)
{
    return CAIScripting::ArgNonNegative(index);
}

uint32_t CC_CDECL S4R_CAIScripting_CastGratisSpell(void)
{
    return CAIScripting::CastGratisSpell();
}

uint32_t CC_CDECL S4R_CAIScripting_DbgPrt(void)
{
    return CAIScripting::DbgPrt();
}

uint32_t CC_CDECL S4R_CAIScripting_AttackNow(void)
{
    return CAIScripting::AttackNow();
}

uint32_t CC_CDECL S4R_CAIScripting_SetFlagBits(void)
{
    return CAIScripting::SetFlagBits();
}

uint32_t CC_CDECL S4R_CAIScripting_ClearFlagBits(void)
{
    return CAIScripting::ClearFlagBits();
}

uint32_t CC_CDECL S4R_CAIScripting_DarkTribeUseDarkGardeners(void)
{
    return CAIScripting::DarkTribeUseDarkGardeners();
}
