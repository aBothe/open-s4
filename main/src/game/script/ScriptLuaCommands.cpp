/**
 * @file ScriptLuaCommands.cpp
 * @brief Lua commands of the script code (namespace game::script): 0x482810, 0x4828E0, 0x4829E0, 0x482AB0, 0x482B00,
 *        0x482C50, 0x482CE0, 0x482E60, 0x482F80, 0x483560, 0x483720, 0x4837B0 and 0x483D30 of S4_Main.exe.
 * @details
 *   Each argument is read with the script holder (ArgInt: Select, the type check of S4R_LuaCheckArg, lua_tonumber, the
 *   original's ftol as a C cast). The engine calls are the original's: the event sender at 0xA32A28 +0x24 (a thiscall
 *   object; the slots are 4 with 7 arguments, 6 with 6, 8 with 6), the AI object at 0x65F01C (slot 8, one argument), the
 *   building lists at 0x6E4F80 (rebuilt members), the team table at 0x8076DC and the map size at 0x6829A8.
 *   Not named yet (the callees are called at their addresses): 0x424940 (thiscall on 0x6E4F80, six arguments), 0x43CD00
 *   (thiscall on the object's data, no arguments), the object table at 0x738A4C (one pointer per id; the fields used are
 *   the kind byte +0x0A, the type word +0x0C, the next word +0x2A and the data pointer +0x58, all guesses by use).
 *   Skipped: 0x482BB0, 0x482BF0, 0x482E00, 0x483440, 0x483620, 0x483840 and 0x483D70 (tail jumps, an unnamed string
 *   call, or a long path search: see the report).
 *   The getters return the eax of their lua_pushnumber call (the Lua state pointer, as in ScriptFightingStrength.cpp);
 *   the setters return nothing.
 */

/*
 * ScriptLuaCommands.cpp - the Lua commands listed above (ScriptLuaCommands.hpp).
 */
#include "s4.h"
#include "game/script/ScriptLuaCommands.hpp"

#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/buildings/CBuildingLists.hpp"

#define lua_getparam   ((int (CC_CDECL *)(int))0x005A35A0)
#define lua_tonumber   ((double (CC_CDECL *)(int))0x005A3A50)
#define lua_pushnumber ((void (CC_CDECL *)(double))0x005A3C00)

/* the globals and tables these commands read */
#define SCRIPT_TEAM_TABLE       ((const int32_t *)0x008076DC)
#define OBJECT_TABLE            ((void *const *)0x00738A4C)
#define MAP_SIZE_GLOBAL         0x006829A8u
#define EVENT_MANAGER_GLOBAL    0x00A32A28u
#define GFX_ENGINE_GLOBAL       0x00A32A08u
#define GFX_SHOW_CACHE_PAGE_IAT 0x005C121Cu
#define AI_OBJECT_GLOBAL        0x0065F01Cu
#define DIALOG_OBJECT_GLOBAL    0x0066063Cu
#define BUILDING_LISTS_OBJECT   0x006E4F80u
#define SENDER_OFFSET           0x24u

/* the object fields these commands read (guesses by use; see the file comment) */
#define OBJECT_KIND_BYTE   0x0Au
#define OBJECT_TYPE_WORD   0x0Cu
#define OBJECT_NEXT_WORD   0x2Au
#define OBJECT_DATA_PTR    0x58u
#define DATA_FLAG_BYTE     0x1Du

namespace game::script {

namespace {

/* the virtual slots called here (slot byte offsets, as the original's [edx + offset]) */
#define SLOT_4  0x10u
#define SLOT_6  0x18u
#define SLOT_8  0x20u
#define SLOT_13 0x34u

typedef void (CC_THISCALL *SenderSlot4Fn)(void *, int, int, int, int, int, int, int);
typedef void (CC_THISCALL *SenderSlot6Fn)(void *, int, int, int, int, int, int);
typedef void (CC_THISCALL *SenderSlot8Fn)(void *, int, int, int, int, int, int);
typedef void (CC_THISCALL *ObjectSlot8Fn)(void *, int);
typedef void (CC_THISCALL *ObjectSlot13Fn)(void *, int);
typedef int (CC_THISCALL *Callee424940Fn)(void *, int, int, int, int, int, int);
typedef int (CC_THISCALL *Callee43CD00Fn)(void *);

SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the Lua argument `index` as an int: selected, type checked, then lua_tonumber and the ftol of the original */
int ArgInt(SLuaHolder *holder, int index)
{
    holder->Select();
    S4R_LuaCheckArg(holder, index);
    return (int)lua_tonumber(lua_getparam(index));
}

/* pushes the number and returns the eax the original leaves (the Lua state pointer) */
int PushNumberResult(double value)
{
    lua_pushnumber(value);
    return (int)(uintptr_t)SLuaHolder::CurrentState();
}

/* the team of a player 1..8 is above zero (the original's setg on the team table) */
bool PlayerHasTeam(int player)
{
    return (uint32_t)(player - 1) <= 7u && SCRIPT_TEAM_TABLE[player] > 0;
}

/* the event manager's sender: the object at +0x24 of the global at 0xA32A28 */
void *EventSender()
{
    void *manager = GAME_VAR(void *, EVENT_MANAGER_GLOBAL);
    return *reinterpret_cast<void *const *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(manager) + SENDER_OFFSET));
}

/* the function at byte offset `slot` of the object's vtable */
void *VirtualAt(void *obj, uint32_t slot)
{
    void *const *vtable = *reinterpret_cast<void *const *const *>(obj);
    return vtable[slot / 4u];
}

/* the object of an id from the shared object table */
void *ObjectById(int id)
{
    return OBJECT_TABLE[id];
}

uint8_t ByteAt(const void *obj, uint32_t offset)
{
    return *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(obj) + offset));
}

uint16_t WordAt(const void *obj, uint32_t offset)
{
    return *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(obj) + offset));
}

void *PtrAt(const void *obj, uint32_t offset)
{
    return *reinterpret_cast<void *const *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(obj) + offset));
}

/* 0x424940 (thiscall on the building lists, six stack arguments; not named yet) */
int Callee424940(int a1, int a2, int a3, int a4, int p5, int p6)
{
    return ((Callee424940Fn)0x00424940u)((void *)static_cast<uintptr_t>(BUILDING_LISTS_OBJECT), a1, a2, a3, a4, p5, p6);
}

/* 0x43CD00 (thiscall on the data pointer of an object; not named yet) */
int Callee43CD00(void *data)
{
    return ((Callee43CD00Fn)0x0043CD00u)(data);
}

/* the building lists object at 0x6E4F80 */
game::buildings::CBuildingLists *BuildingLists()
{
    return reinterpret_cast<game::buildings::CBuildingLists *>(static_cast<uintptr_t>(BUILDING_LISTS_OBJECT));
}

/* the body of 0x482AB0 and 0x482B00 (cdecl, one argument: the player; ret 0): the player 1..8 goes to the AI object's slot 8 */
void AIPlayerCommand(int player)
{
    if (player >= 1 && player <= 8) {
        void *ai = GAME_VAR(void *, AI_OBJECT_GLOBAL);
        ((ObjectSlot8Fn)VirtualAt(ai, SLOT_8))(ai, player);
    }
}

/* the body of 0x482CE0 and 0x482E60: the four-argument query of 0x424940 with the given last argument (the value 0 when the
   tests fail); the original's tests: a1 and a2 below the map size, a3 a player with a team, a4 in 1..0x52 */
int QueryCommand(int a1, int a2, int a3, int a4, int last)
{
    int value = 0;
    const uint32_t size = GAME_VAR(uint32_t, MAP_SIZE_GLOBAL);
    if ((uint32_t)a1 < size && (uint32_t)a2 < size && PlayerHasTeam(a3) && a4 > 0 && a4 < 0x53)
        value = Callee424940(a1, a2, a3, a4, 0, last);
    return value;
}

} /* namespace */

/* 0x482810 (cdecl; ret 0) */
void CC_CDECL S4R_LuaCommand_482810(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);
    const int a2 = ArgInt(holder, 2);
    const int a3 = ArgInt(holder, 3);

    const uint32_t size = GAME_VAR(uint32_t, MAP_SIZE_GLOBAL);
    if (a1 >= 0 && a1 < 0x56 && (uint32_t)a3 < size && (uint32_t)a2 < size) {
        void *sender = EventSender();
        /* the arguments as pushed by the original: the first is a1, the seventh 0 */
        ((SenderSlot4Fn)VirtualAt(sender, SLOT_4))(sender, a1, 0, a2, a3, 0, 0x2710, 0);
    }
}

/* 0x4828E0 (cdecl; ret 0) */
void CC_CDECL S4R_LuaCommand_4828E0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);
    const int a2 = ArgInt(holder, 2);
    const int a3 = ArgInt(holder, 3);
    const int a4 = ArgInt(holder, 4);

    const uint32_t bound = GAME_VAR(uint32_t, MAP_SIZE_GLOBAL) - 2u;
    if ((uint32_t)(a1 - 1) < bound && (uint32_t)(a2 - 1) < bound &&
        (uint32_t)(a4 - 1) < bound && (uint32_t)(a3 - 1) < bound) {
        const uint32_t first  = (static_cast<uint32_t>(a2) << 16) + static_cast<uint32_t>(a1);
        const uint32_t second = (static_cast<uint32_t>(a4) << 16) + static_cast<uint32_t>(a3);
        void *sender = EventSender();
        ((SenderSlot6Fn)VirtualAt(sender, SLOT_6))(sender, 0, (int)first, (int)second, 0, 0, 0);
    }
}

/* 0x4829E0 (cdecl; ret 0) */
void CC_CDECL S4R_LuaCommand_4829E0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);
    const int a2 = ArgInt(holder, 2);
    const int a3 = ArgInt(holder, 3);
    const int a4 = ArgInt(holder, 4);

    void *sender = EventSender();
    ((SenderSlot8Fn)VirtualAt(sender, SLOT_8))(sender, a1, 0, a2, a3, a4, 0);
}

/* 0x482AB0 (cdecl; ret 0) */
void CC_CDECL S4R_LuaCommand_482AB0(void)
{
    AIPlayerCommand(ArgInt(CurrentLuaHolder(), 1));
}

/* 0x482B00 (cdecl; ret 0): the same body as 0x482AB0 */
void CC_CDECL S4R_LuaCommand_482B00(void)
{
    AIPlayerCommand(ArgInt(CurrentLuaHolder(), 1));
}

/* 0x482C50 (cdecl; ret 0): the arguments are read (2 then 1), then ShowCachePage(engine, a1, a2) through the import */
void CC_CDECL S4R_LuaCommand_482C50(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    if (GAME_VAR(void *, GFX_ENGINE_GLOBAL) == nullptr)
        return;
    const int a2 = ArgInt(holder, 2);
    const int a1 = ArgInt(holder, 1);
    void *engine = GAME_VAR(void *, GFX_ENGINE_GLOBAL);
    (*reinterpret_cast<void (CC_STDCALL **)(void *, int, int)>(static_cast<uintptr_t>(GFX_SHOW_CACHE_PAGE_IAT)))(engine, a1, a2);
}

/* 0x482CE0 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_482CE0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);
    const int a2 = ArgInt(holder, 2);
    const int a3 = ArgInt(holder, 3);
    const int a4 = ArgInt(holder, 4);
    return PushNumberResult((double)QueryCommand(a1, a2, a3, a4, 4));
}

/* 0x482E60 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_482E60(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);
    const int a2 = ArgInt(holder, 2);
    const int a3 = ArgInt(holder, 3);
    const int a4 = ArgInt(holder, 4);
    return PushNumberResult((double)QueryCommand(a1, a2, a3, a4, -1));
}

/* 0x482F80 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_482F80(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);
    const int a2 = ArgInt(holder, 2);
    const int a3 = ArgInt(holder, 3);

    int value = 0;
    if (PlayerHasTeam(a1) && a2 > 0 && a2 < 0x53 && (a3 == 0 || a3 == 1 || a3 == 2))
        value = S4R_CBuildingLists_CountOf(BuildingLists(), a1, a2, a3);
    return PushNumberResult((double)value);
}

/* 0x483560 (cdecl; ret 0): the first object of the list (player a1, kind a2) is followed through its next words; the
   number pushed is 1 when a link ends with the flag byte of its data set, else 0 */
int CC_CDECL S4R_LuaCommand_483560(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);
    const int a2 = ArgInt(holder, 2);

    int id = S4R_CBuildingLists_FirstObject(BuildingLists(), a1, a2);
    if (id == 0)
        return PushNumberResult(0.0);
    for (;;) {
        void *obj = ObjectById(id);
        void *data = PtrAt(obj, OBJECT_DATA_PTR);
        if (ByteAt(data, DATA_FLAG_BYTE) == 0)
            return PushNumberResult(0.0);
        const uint16_t next = WordAt(obj, OBJECT_NEXT_WORD);
        if (next == 0)
            return PushNumberResult(1.0);
        id = next;
    }
}

/* 0x483720 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_483720(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);
    const int a2 = ArgInt(holder, 2);
    return PushNumberResult((double)S4R_CBuildingLists_FirstObject(BuildingLists(), a1, a2));
}

/* 0x4837B0 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_4837B0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int id = ArgInt(holder, 1);

    void *obj = ObjectById(id);
    if (obj != nullptr && ByteAt(obj, OBJECT_KIND_BYTE) == 8) {
        const uint16_t type = WordAt(obj, OBJECT_TYPE_WORD);
        if (type == 0x21 || type == 0x20)
            return PushNumberResult((double)Callee43CD00(PtrAt(obj, OBJECT_DATA_PTR)));
    }
    return PushNumberResult(0.0);
}

/* 0x483D30 (cdecl; ret 0): the flag argument is the original's eax after its test: the low byte is the boolean and the
   other bits are kept */
void CC_CDECL S4R_LuaCommand_483D30(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int a1 = ArgInt(holder, 1);

    void *dialog = GAME_VAR(void *, DIALOG_OBJECT_GLOBAL);
    const uint32_t flag = ((uint32_t)a1 & ~0xFFu) | (a1 != 0 ? 1u : 0u);
    ((ObjectSlot13Fn)VirtualAt(dialog, SLOT_13))(dialog, (int)flag);
}

} /* namespace game::script */
