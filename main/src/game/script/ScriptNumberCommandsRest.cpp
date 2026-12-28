/**
 * @file ScriptNumberCommandsRest.cpp
 * @brief the number commands 0x484AB0 .. 0x487440 that ScriptNumberCommands.cpp lists as not ported (namespace game::script)
 * @details
 *   Each is a cdecl Lua C function. The argument reads are the original's: SLuaHolder::Select, S4R_LuaCheckArg, then
 *   lua_tonumber(lua_getparam(i)) and _ftol (a truncation). The map tables are read through the addresses the original uses:
 *   the map width (Landscape::Size, 0x6829A8), the cell object word table (0x6829A4, one word per cell), the cell flag table
 *   (0x681CF0, one byte per cell), the object table (0x738A4C, one pointer per word id; an object has its kind word at +0xC)
 *   and the spiral ring table (0x66E5BE: a word per ring at 4 * ring, the offsets at 0x66E6ED: a signed dy byte and the dx
 *   byte before it, 4 bytes each). The objects of the calls are the CDecoObjects instance (0x682A38), the pile manager
 *   (0x68CF60) and the statistic (0x795938).
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/objects/CPile.hpp"
#include "lua/LuaCore.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/map/Landscape.hpp"
#include "game/CPlayerManager.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/ScriptNumberCommandsRest.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/statistics/CStatistic.hpp"
#include "resources/CTextManager.hpp"
#include "Win32Imports.h"

#define lua_getparam     lua::Lua2C
#define lua_tonumber     lua::GetNumber
#define lua_tostring     lua::GetString
#define lua_pushnumber   lua::PushNumber

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the argument `index` as an int: the holder is selected, the argument checked, then tonumber and _ftol (a truncation) */
int IntArg(SLuaHolder *holder, int index)
{
    holder->Select();
    S4R_LuaCheckArg(holder, index);
    return (int)lua_tonumber(lua_getparam(index));
}

/* selects the holder, pushes the value and returns the Lua state pointer (the eax after lua_pushnumber) */
int PushNumber(SLuaHolder *holder, double value)
{
    holder->Select();
    lua_pushnumber(value);
    return (int)(uintptr_t)SLuaHolder::CurrentState();
}

/* the map width (0x6829A8) */
int32_t MapWidth()
{
    return static_cast<int32_t>(game::map::Landscape::Get().Size());
}

/* both coordinates are on the map (unsigned compares, as the original's sbb pairs) */
bool CellInMap(int32_t x, int32_t y)
{
    const uint32_t width = static_cast<uint32_t>(MapWidth());
    return static_cast<uint32_t>(x) < width && static_cast<uint32_t>(y) < width;
}

/* the cell index y * width + x */
uint32_t CellIndex(int32_t x, int32_t y)
{
    return static_cast<uint32_t>(y) * static_cast<uint32_t>(MapWidth()) + static_cast<uint32_t>(x);
}

/* the object word of a cell (0x6829A4, one word per cell) */
uint16_t CellObjectWord(int32_t x, int32_t y)
{
    return game::map::Landscape::Get().ObjectStore()[CellIndex(x, y)];
}

/* the cell flag byte (0x681CF0, one byte per cell) */
uint8_t CellFlagByte(int32_t x, int32_t y)
{
    return game::map::Landscape::Get().CellFlags()[CellIndex(x, y)];
}

/* the object of a word id (0x738A4C: one pointer per id); null for id 0 */
const uint8_t *ObjectOfId(uint16_t id)
{
    return *reinterpret_cast<const uint8_t *const *>(uintptr_t(EXE_ADDRESS(0x00738A4Cu)) + 4u * static_cast<uint32_t>(id));
}

/* the kind word of an object (+0xC) */
uint16_t ObjectKind(const uint8_t *object)
{
    return *reinterpret_cast<const uint16_t *>(object + 0x0C);
}

/* the count of the spiral ring table (0x66E5BE, a word at 4 * ring) */
uint16_t SpiralCount(int ring)
{
    return *reinterpret_cast<const uint16_t *>(uintptr_t(EXE_ADDRESS(0x0066E5BEu)) + 4u * static_cast<uint32_t>(ring));
}

/* the signed dx of spiral entry i (the byte before the dy byte) */
int32_t SpiralDx(uint32_t i)
{
    return *reinterpret_cast<const int8_t *>(uintptr_t(EXE_ADDRESS(0x0066E6ECu)) + 4u * i);
}

/* the signed dy of spiral entry i (0x66E6ED, 4 bytes an entry) */
int32_t SpiralDy(uint32_t i)
{
    return *reinterpret_cast<const int8_t *>(uintptr_t(EXE_ADDRESS(0x0066E6EDu)) + 4u * i);
}

/* the team table (0x8076DC, one dword per player 1..8): a player with a positive entry */
bool PlayerEntryPositive(int player)
{
    return (uint32_t)(player - 1) <= 7u && *reinterpret_cast<const int32_t *>(uintptr_t(EXE_ADDRESS(0x008076DCu)) + 4u * (uint32_t)player) > 0;
}

/* the free test of the rings of 486130 and 4863C0: every cell of the spiral up to `last` (inclusive) around (x, y) is on the
   map, has no object word and no flag in `mask`. A cell off the map or taken ends the test with false. */
bool SpiralCellsFree(int32_t x, int32_t y, uint16_t last, uint8_t mask)
{
    for (uint32_t i = 0; i <= last; ++i) {
        const int32_t cx = x + SpiralDx(i);
        const int32_t cy = y + SpiralDy(i);
        if (!CellInMap(cx, cy))
            return false;
        if (CellObjectWord(cx, cy) != 0 || (CellFlagByte(cx, cy) & mask) != 0)
            return false;
    }
    return true;
}

}

/* 0x484AB0 (cdecl, args string, arg2, arg3 (optional); plain ret): the string (arg1) is the name of a table entry: the id of
   LookupNameValue (0x484B90) is shown as a message at (arg2, arg3) unless it is 0xEFC. arg2 and arg3 are 0 when absent. */
void CC_CDECL S4R_LuaMessageByName(void)
{
    SLuaHolder *holder = CurrentHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    const char *name = lua_tostring(lua_getparam(1));

    int32_t x = 0;
    holder->Select();
    if (lua_getparam(2)) {
        holder->Select();
        S4R_LuaCheckArg(holder, 2);
        x = (int32_t)lua_tonumber(lua_getparam(2));
    }
    int32_t y = 0;
    holder->Select();
    if (lua_getparam(3)) {
        holder->Select();
        S4R_LuaCheckArg(holder, 3);
        y = (int32_t)lua_tonumber(lua_getparam(3));
    }

    if (name != nullptr && *name != '\0') {
        const int id = S4R_CGameScriptManager_LookupNameValue(name);
        if (id != 0xEFC)
            game::CTextMsgHandler::ShowMessageAtFmt(id, 0x10000000u, x, y, 0, 1);
    }
}

/* 0x485670 (cdecl, args x, y, value, count; plain ret): DepositNear(x, y, value, count) on the pile manager, when x and y are on
   the map, value is 1..0x2A and count is 1..8 */
void CC_CDECL S4R_LuaDepositPile(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int x = IntArg(holder, 1);
    const int y = IntArg(holder, 2);
    const int value = IntArg(holder, 3);
    const int count = IntArg(holder, 4);
    if (CellInMap(x, y) && value > 0 && value < 0x2B && count > 0 && count <= game::simulation::CPile::kCapacity)
        S4R_CPileManager_DepositNear(game::simulation::CPileManager::Instance(), x, y, value, count);
}

/* 0x485750 (cdecl, args player, kind; plain ret): CStatistic::KindCount(player, kind) for a player 1..8 with a positive team entry
   and a kind 1..0x2A; else 0. The value is pushed. */
int CC_CDECL S4R_LuaKindCountOfPlayer(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int player = IntArg(holder, 1);
    const int kind = IntArg(holder, 2);
    int32_t value = 0;
    if (PlayerEntryPositive(player) && kind > 0 && kind < 0x2B)
        value = (int32_t)S4R_CStatistic_KindCount(&game::statistics::CStatistic::Instance(), (uint32_t)player, (uint32_t)kind);
    return PushNumber(holder, (double)value);
}

/* 0x485FA0 (cdecl, args x, y; plain ret): when the graphics engine (0xA32A08) exists and GetScreenOffsetsByMapIndices(x, y) gives a
   nonzero result, 1.0 is pushed for the result 3 and 0.0 for another result. Nothing is pushed otherwise. */
int CC_CDECL S4R_LuaScreenOffsetIs3(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int x = IntArg(holder, 1);
    const int y = IntArg(holder, 2);
    if (engine::IGfxEngine::Current() == nullptr)
        return 0;
    int offX = 0;
    int offY = 0;
    const int result = engine::IGfxEngine::GetScreenOffsetsByMapIndices(x, y, offX, offY);
    if (result == 0)
        return 0;
    return PushNumber(holder, result == 3 ? 1.0 : 0.0);
}

/* 0x486130 (cdecl, args x, y, kind; plain ret): when x and y are on the map and kind is 1..0x122, and the cells of the spiral up
   to ring 3 (the word at 0x66E5CA) are on the map, free of object words and of the flags 0x79, MarkCell(x, y, kind, 0, 1) */
void CC_CDECL S4R_LuaMarkCellIfFree(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int x = IntArg(holder, 1);
    const int y = IntArg(holder, 2);
    const int kind = IntArg(holder, 3);
    if (!CellInMap(x, y) || kind <= 0 || kind >= 0x123)
        return;
    if (SpiralCellsFree(x, y, SpiralCount(3), 0x79))
        S4R_CDecoObjects_MarkCell(&game::simulation::CDecoObjects::Instance(), x, y, kind, 0, 1);
}

/* 0x4862A0 (cdecl, args x, y, ring; plain ret): for x and y on the map and ring 1..0x4A, each cell (x + dx, y + dy) of the spiral
   up to the count of the ring (inclusive) that is on the map and has the flag 0x40 gets RemoveCellObject(x', y', 1); the others
   are skipped */
void CC_CDECL S4R_LuaRemoveRingFlag40(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int x = IntArg(holder, 1);
    const int y = IntArg(holder, 2);
    const int ring = IntArg(holder, 3);
    if (!CellInMap(x, y) || ring <= 0 || ring >= 0x4B)
        return;
    const uint16_t last = SpiralCount(ring);
    for (uint32_t i = 0; i <= last; ++i) {
        const int32_t cx = x + SpiralDx(i);
        const int32_t cy = y + SpiralDy(i);
        if (CellInMap(cx, cy) && (CellFlagByte(cx, cy) & 0x40) != 0)
            S4R_CDecoObjects_RemoveCellObject(&game::simulation::CDecoObjects::Instance(), cx, cy, 1);
    }
}

/* 0x4863C0 (cdecl, args x, y, kind; plain ret): kind 0x6C becomes 0x6B and 0x6E becomes 0x6D. When x and y are on the map and the
   cells of the spiral up to ring 3 are on the map, free of object words and of the flags 0x78, CreateObjectMarkingKind(x, y, kind, 0, 1) */
void CC_CDECL S4R_LuaMarkKindIfFree(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int x = IntArg(holder, 1);
    const int y = IntArg(holder, 2);
    int kind = IntArg(holder, 3);
    if (kind == 0x6C)
        kind = 0x6B;
    else if (kind == 0x6E)
        kind = 0x6D;
    if (!CellInMap(x, y))
        return;
    if (SpiralCellsFree(x, y, SpiralCount(3), 0x78))
        S4R_CDecoObjects_CreateObjectMarkingKind(&game::simulation::CDecoObjects::Instance(), x, y, kind, 0, 1);
}

/* 0x486530 (cdecl, args x, y; plain ret): when (x, y) is on the map and its object (the word of the cell indexes 0x738A4C) has the
   kind 0x6B..0x6E, RemoveCellObjectWithA4(x, y, 1) */
void CC_CDECL S4R_LuaRemoveKind6BTo6E(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int x = IntArg(holder, 1);
    const int y = IntArg(holder, 2);
    if (!CellInMap(x, y))
        return;
    const uint8_t *object = ObjectOfId(CellObjectWord(x, y));
    if (object == nullptr)
        return;
    const uint16_t kind = ObjectKind(object);
    if (kind >= 0x6B && kind <= 0x6E)
        S4R_CDecoObjects_RemoveCellObjectWithA4(&game::simulation::CDecoObjects::Instance(), x, y, 1);
}

/* 0x486620 (cdecl, arg1; plain ret): arg1 is read (the team table entry it looks up is not used by the result); 0.0 is pushed */
int CC_CDECL S4R_LuaPushZero(void)
{
    SLuaHolder *holder = CurrentHolder();
    (void)IntArg(holder, 1);
    return PushNumber(holder, 0.0);
}

/* the extra word of a new event: the dword the tick pointer at the event engine's +0x18 points to, or 0 */
uint32_t EventExtra(engine::IEventEngine *events)
{
    if (events == nullptr)
        return 0;
    const uint32_t *tick = *reinterpret_cast<uint32_t *const *>(reinterpret_cast<const uint8_t *>(events) + 0x18);
    return tick != nullptr ? *tick : 0;
}

/* 0x486C10 (cdecl, args arg1, arg2; plain ret): a CEvn_Event of type 0x26E; wParam is (arg1 low word << 16) | (arg2 low word),
   lParam 1, extra the event engine's tick word, handled 0. It is sent to the event engine at 0xA32A10. The SEH state is 0
   while the event lives; its unwind action only resets the vtable, so a plain object is equivalent. */
void CC_CDECL S4R_LuaSendEvent26E(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int first = IntArg(holder, 1);
    const int second = IntArg(holder, 2);
    engine::IEventEngine *events = engine::IEventEngine::Current();

    const unsigned wParam = ((static_cast<uint32_t>(first) & 0xFFFFu) << 16) | (static_cast<uint32_t>(second) & 0xFFFFu);
    engine::CEvn_Event ev(0x26E, wParam, 1);
    ev.extra = EventExtra(events);
    ev.handled = 0;
    events->SendAMessage(ev);
}

/* 0x486D80 (cdecl, args name, flag; plain ret): for a flag 0 or 1 and a name with a lookup id other than 0xEFC, a CEvn_Event of
   type 0x263 is sent (wParam = the dword of the table 0x5CC9D8 at 8 * id, lParam = flag, extra the tick word). Then the name, the
   text ": \n" (0x64ECB4), the text manager's slot 1 string and the text at 0x64EC4C go to OutputDebugStringA, and the GUI engine
   is resized to (-1, -1, -1, -1). The event's SEH state is 0 while it is live: its cleanup only resets the vtable. */
void CC_CDECL S4R_LuaDebugEventByName(void)
{
    SLuaHolder *holder = CurrentHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    const char *name = lua_tostring(lua_getparam(1));
    const int flag = IntArg(holder, 2);
    if (flag < 0 || flag > 1 || name == nullptr || *name == '\0')
        return;
    const int id = S4R_CGameScriptManager_LookupNameValue(name);
    if (id == 0xEFC)
        return;
    const uint32_t value = *reinterpret_cast<const uint32_t *>(uintptr_t(EXE_ADDRESS(0x005CC9D8u)) + 8u * static_cast<uint32_t>(id));

    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(0x263, value, static_cast<unsigned>(flag));
        ev.extra = EventExtra(events);
        ev.handled = 0;
        events->SendAMessage(ev);
    }

    winapi::kernel32::OutputDebugStringA(name);
    winapi::kernel32::OutputDebugStringA(reinterpret_cast<const char *>(EXE_ADDRESS(0x0064ECB4u)));
    resources::CTextManager *text = resources::CTextManager::Current();
    void *const *const textVtable = *reinterpret_cast<void *const *const *>(text);
    /* slot 1 takes the value (the original pushes edi, the table dword) and returns the text */
    using TextSlot1 = const char *(CC_THISCALL *)(resources::CTextManager *, uint32_t);
    const char *textOut = reinterpret_cast<TextSlot1>(textVtable[1])(text, value);
    winapi::kernel32::OutputDebugStringA(textOut);
    winapi::kernel32::OutputDebugStringA(reinterpret_cast<const char *>(EXE_ADDRESS(0x0064EC4Cu)));
    engine::IGuiEngine::Current()->Resize(-1, -1, -1, -1);
}

/* 0x487440 (cdecl, args x, y; plain ret): AddSettler (0x4551D0, player 3, count 0) at (x, y) with kind 0x20, at (x+2, y+2) with
   kind 0x36 and at (x-2, y-2) with kind 0x37. After each, the new id's object (0x738A4C) gets a CEntityEvent {0x5C2524, event 0x1C,
   type 0, data0 = the dword at 0x732BC0, data1 0, data2 0} through its vtable slot 20. The original's SEH frame has no catch and its
   cleanup is only the destructor of the event (vtable reset), so no guard is needed. */
void AddSettlerWithEvent(int32_t x, int32_t y, uint32_t kind)
{
    const uint32_t id = S4R_CSettlers_AddSettler(&game::simulation::CSettlers::Instance(), static_cast<uint32_t>(x),
                                                 static_cast<uint32_t>(y), 3, kind, 0);
    game::tasks::CEntityEvent ev;
    ev.vtbl = reinterpret_cast<void *>(uintptr_t(EXE_ADDRESS(0x005C2524u)));
    ev.event = 0x1C;
    ev.type = 0;
    ev.data0 = static_cast<int32_t>(game::simulation::FlyingEntityBuckets::Instance().lastSpawnedId);
    ev.data1 = 0;
    ev.data2 = 0;
    void *object = *reinterpret_cast<void *const *>(uintptr_t(EXE_ADDRESS(0x00738A4Cu)) + 4u * id);
    reinterpret_cast<void(CC_THISCALL *)(void *, game::tasks::CEntityEvent *)>(VFUNC(object, 20))(object, &ev);
}

void CC_CDECL S4R_LuaAddSettlersAt(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int x = IntArg(holder, 1);
    const int y = IntArg(holder, 2);
    AddSettlerWithEvent(x, y, 0x20);
    AddSettlerWithEvent(x + 2, y + 2, 0x36);
    AddSettlerWithEvent(x - 2, y - 2, 0x37);
}

/* 0x487110 (cdecl, arg1; plain ret): for arg1 in 1..0x52, a CEvn_Logic of type 0x198 with wParam 0, lParam arg1, extra the event
   engine's tick word, handled 0, logic18 0, logic1c 0 and player = the byte at 0x7D2080 is sent to the event engine. The SEH state is 0 while the event lives; its unwind action only resets the vtable, so a plain object is equivalent. */
void CC_CDECL S4R_LuaSendLogicEvent198(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int value = IntArg(holder, 1);
    if (value <= 0 || value >= 0x53)
        return;
    engine::IEventEngine *events = engine::IEventEngine::Current();
    const uint8_t player = static_cast<uint8_t>(game::CPlayerManager::LocalPlayer());

    engine::CEvn_Logic ev(0x198, 0, player);
    ev.lParam = static_cast<unsigned>(value);
    ev.extra = EventExtra(events);
    ev.handled = 0;
    ev.logic18 = 0;
    ev.logic1c = 0;
    events->SendAMessage(ev);
}

}
