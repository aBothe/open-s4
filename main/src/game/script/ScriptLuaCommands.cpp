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
 *   Ported in ScriptLuaCommandsMore.cpp: 0x482BB0, 0x482BD0, 0x482BF0, 0x482E00, 0x483440, 0x483620, 0x483840 and 0x483D70.
 *   The getters return the eax of their lua_pushnumber call (the Lua state pointer, as in ScriptFightingStrength.cpp);
 *   the setters return nothing.
 */

/*
 * ScriptLuaCommands.cpp - the Lua commands listed above (ScriptLuaCommands.hpp).
 */
#include "game/RingStepTable.hpp"
#include "game/map/TileRecord.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/map/CFogging.hpp"
#include "s4.h"
#include "lua/LuaCore.hpp"
#include "game/script/ScriptLuaCommands.hpp"

#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/NearbySiteSearch.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "CInputProcessor.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/KindHeadTable.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/UnownedFunctions_Sweep2.hpp"

#define lua_getparam   lua::Lua2C
#define lua_tonumber   lua::GetNumber
#define lua_pushnumber lua::PushNumber

/* the globals and tables these commands read: the player count, the event manager (CLogic), the gfx engine and the
   building lists are named by their owners */
#define SENDER_OFFSET           0x24u

/* the object fields these commands read (guesses by use; see the file comment) */
#define OBJECT_KIND_BYTE   0x0Au
#define OBJECT_TYPE_WORD   0x0Cu
#define OBJECT_NEXT_WORD   0x2Au
#define OBJECT_POSITION    0x18u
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
    return (uint32_t)(player - 1) <= 7u && game::CPlayerManager::Team(player) > 0;
}

/* the event manager's sender: the object at +0x24 of the global at 0xA32A28 */
void *EventSender()
{
    void *manager = game::simulation::CLogic::Current();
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
    return game::simulation::CObjectList::Instance()[id];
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

/* 0x424940 (thiscall on the building lists, six stack arguments): NearbySiteSearch */
int Callee424940(int x, int y, int player, int kind, int p5, int p6)
{
    return S4R_SearchNearbySites_424940(&game::buildings::CBuildingLists::Instance(), x, y, player, kind, p5, p6);
}

/* 0x43CD00 (thiscall on the data pointer of an object; not named yet) */
int Callee43CD00(void *data)
{
    return ((Callee43CD00Fn)&S4R_Unowned_ReadWordAt17C_43CD00)(data) /* 0x43CD00 */;
}

/* the building lists object at 0x6E4F80 */
game::buildings::CBuildingLists *BuildingLists()
{
    return &game::buildings::CBuildingLists::Instance();
}

/* the body of 0x482AB0 and 0x482B00 (cdecl, one argument: the player; ret 0): the player 1..8 goes to the AI object's slot 8 */
void AIPlayerCommand(int player)
{
    if (player >= 1 && player <= 8) {
        game::ai::CAIMain::Current()->PlayerRemoved(player); /* slot 8 */
    }
}

/* the body of 0x482CE0 and 0x482E60: the four-argument query of 0x424940 with the given last argument (the value 0 when the
   tests fail); the original's tests: x and y below the map size, player a player with a team, kind in 1..0x52 */
int QueryCommand(int x, int y, int player, int kind, int last)
{
    int value = 0;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if ((uint32_t)x < size && (uint32_t)y < size && PlayerHasTeam(player) && kind > 0 && kind < 0x53)
        value = Callee424940(x, y, player, kind, 0, last);
    return value;
}

} /* namespace */

/* 0x482810 (cdecl; ret 0) */
void CC_CDECL S4R_LuaCommand_482810(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int eventKind = ArgInt(holder, 1);
    const int x = ArgInt(holder, 2);
    const int y = ArgInt(holder, 3);

    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if (eventKind >= 0 && eventKind < 0x56 && (uint32_t)y < size && (uint32_t)x < size) {
        void *sender = EventSender();
        /* the arguments as pushed by the original: the first is eventKind, the seventh 0 */
        ((SenderSlot4Fn)VirtualAt(sender, SLOT_4))(sender, eventKind, 0, x, y, 0, 0x2710, 0);
    }
}

/* 0x4828E0 (cdecl; ret 0) */
void CC_CDECL S4R_LuaCommand_4828E0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x1 = ArgInt(holder, 1);
    const int y1 = ArgInt(holder, 2);
    const int x2 = ArgInt(holder, 3);
    const int y2 = ArgInt(holder, 4);

    const uint32_t bound = static_cast<uint32_t>(game::map::Landscape::SizeGlobal()) - 2u;
    if ((uint32_t)(x1 - 1) < bound && (uint32_t)(y1 - 1) < bound &&
        (uint32_t)(y2 - 1) < bound && (uint32_t)(x2 - 1) < bound) {
        const uint32_t first  = (static_cast<uint32_t>(y1) << 16) + static_cast<uint32_t>(x1);
        const uint32_t second = (static_cast<uint32_t>(y2) << 16) + static_cast<uint32_t>(x2);
        void *sender = EventSender();
        ((SenderSlot6Fn)VirtualAt(sender, SLOT_6))(sender, 0, (int)first, (int)second, 0, 0, 0);
    }
}

/* 0x4829E0 (cdecl; ret 0) */
void CC_CDECL S4R_LuaCommand_4829E0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int kind = ArgInt(holder, 1);
    const int x = ArgInt(holder, 2);
    const int y = ArgInt(holder, 3);
    const int parameter = ArgInt(holder, 4);

    void *sender = EventSender();
    ((SenderSlot8Fn)VirtualAt(sender, SLOT_8))(sender, kind, 0, x, y, parameter, 0);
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

/* 0x482C50 (cdecl; ret 0): the arguments are read (2 then 1), then ShowCachePage(engine, page, frame) through the import */
void CC_CDECL S4R_LuaCommand_482C50(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    if (::engine::IGfxEngine::Current() == nullptr)
        return;
    const int frame = ArgInt(holder, 2);
    const int page = ArgInt(holder, 1);
    ::engine::IGfxEngine *const gfx = ::engine::IGfxEngine::Current();
    gfx->ShowCachePage(page, frame);
}

/* 0x482CE0 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_482CE0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x = ArgInt(holder, 1);
    const int y = ArgInt(holder, 2);
    const int player = ArgInt(holder, 3);
    const int kind = ArgInt(holder, 4);
    return PushNumberResult((double)QueryCommand(x, y, player, kind, 4));
}

/* 0x482E60 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_482E60(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x = ArgInt(holder, 1);
    const int y = ArgInt(holder, 2);
    const int player = ArgInt(holder, 3);
    const int kind = ArgInt(holder, 4);
    return PushNumberResult((double)QueryCommand(x, y, player, kind, -1));
}

/* 0x482F80 (cdecl; ret 0) */
int CC_CDECL S4R_LuaCommand_482F80(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    const int kind = ArgInt(holder, 2);
    const int mode = ArgInt(holder, 3);

    int value = 0;
    if (PlayerHasTeam(player) && kind > 0 && kind < 0x53 && (mode == 0 || mode == 1 || mode == 2))
        value = S4R_CBuildingLists_CountOf(BuildingLists(), player, kind, mode);
    return PushNumberResult((double)value);
}

/* 0x483560 (cdecl; ret 0): the first object of the list (player player, kind kind) is followed through its next words; the
   number pushed is 1 when a link ends with the flag byte of its data set, else 0 */
int CC_CDECL S4R_LuaCommand_483560(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    const int kind = ArgInt(holder, 2);

    int id = S4R_CBuildingLists_FirstObject(BuildingLists(), player, kind);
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
    const int player = ArgInt(holder, 1);
    const int kind = ArgInt(holder, 2);
    return PushNumberResult((double)S4R_CBuildingLists_FirstObject(BuildingLists(), player, kind));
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
    const int enabled = ArgInt(holder, 1);

    game::map::CFogging *const dialog = game::map::CFogging::Current();
    const uint32_t flag = ((uint32_t)enabled & ~0xFFu) | (enabled != 0 ? 1u : 0u);
    dialog->SetByte34(flag);
}

/* 0x4826D0 (cdecl; ret 0): five arguments (player..y). When player - 1 is below the count at 0x7D207C, spell is 0..7, and x and y
   are below the map size, the spell routine 0x4B6E50 runs with (player, spell, x, y, (flagBits | 8) << 24, 0). Then the AI object
   gets slot 8 with player when player is 1..8 (the same body as 0x482AB0). The arguments are all read first, in order. */
void CC_CDECL S4R_LuaCommand_4826D0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    const int flagBits = ArgInt(holder, 2);
    const int spell = ArgInt(holder, 3);
    const int x = ArgInt(holder, 4);
    const int y = ArgInt(holder, 5);

    const uint32_t count = static_cast<uint32_t>(game::CPlayerManager::NumPlayers());
    const uint32_t size  = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if ((uint32_t)(player - 1) < count && spell >= 0 && spell < 8 && (uint32_t)x < size && (uint32_t)y < size) {
        const uint32_t flags = ((uint32_t)flagBits | 8u) << 24;
        S4R_CPriestRole_CastSpell(player, spell, x, y, flags, 0); /* 0x4B6E50 */
    }
    AIPlayerCommand(player);
}

/* 0x4838D0 (cdecl; ret 0): five arguments. Nothing is read when the event manager (0xA32A28) is null. variant is set to 0
   unless it is 0..0x6C; the call goes only when effect is 0..0x55 and x and y are below the map size. Then the event
   sender's slot 4 gets (effect, variant, x, y, parameter, 0, 0). */
void CC_CDECL S4R_LuaCommand_4838D0(void)
{
    if (game::simulation::CLogic::Current() == nullptr)
        return;

    SLuaHolder *holder = CurrentLuaHolder();
    const int effect = ArgInt(holder, 1);
    int variant       = ArgInt(holder, 2);
    const int x = ArgInt(holder, 3);
    const int y = ArgInt(holder, 4);
    const int parameter = ArgInt(holder, 5);

    if (variant < 0 || variant >= 0x6D)
        variant = 0;
    if (effect < 0 || effect >= 0x56)
        return;

    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if ((uint32_t)y < size && (uint32_t)x < size) {
        void *sender = EventSender();
        ((SenderSlot4Fn)VirtualAt(sender, SLOT_4))(sender, effect, variant, x, y, parameter, 0, 0);
    }
}

/* ---- the counting commands ---- */

namespace {

/* a player id 1..count of the range test of 0x4800C0 / 0x480EB0 (signed: jl 1, jge count + 1) */
bool BelowScriptCount(int id)
{
    return id >= 1 && id < game::CPlayerManager::NumPlayers() + 1;
}

/* the word at +0x00 of the 20-byte record of the tile under `object` (+0x18: x in the low word, y in the high word).
   The record table 0x9040FC is indexed by the cell's tile id. */
int TileTypeUnder(const uint8_t *object)
{
    const int32_t position = *reinterpret_cast<const int32_t *>(object + OBJECT_POSITION);
    const int32_t cell = (position >> 16) * (int32_t)static_cast<uint32_t>(game::map::Landscape::SizeGlobal()) + (position & 0xFFFF);
    const uint32_t tile = game::map::Landscape::Get().TileIds()[cell];
    return (int)game::map::TileRecord::At(tile).SectorKey();
}

/* 0x480750 / 0x4814D0: does the list 0x794C08 (a std::vector of object ids) hold `needed` objects of the player that pass
   `kind`? The count is tested against 0 after every object of the kind, so a count of 0 is met by the first one. The
   original walks a temporary copy of the vector; nothing changes the list during the walk, so it is read in place. */
bool PlayerHasObjects(bool (*kind)(uint8_t), int player, int needed)
{
    const msvc6::Vector<uint16_t> &selection = game::CInputProcessor::Instance().selectedIds;
    const uint16_t *first = selection.first;
    const uint16_t *last  = selection.last;
    if (first == nullptr)
        return false;
    const uint32_t size = (uint32_t)(last - first);
    for (uint32_t i = 0; i < size; ++i) {
        const uint8_t *object = reinterpret_cast<const uint8_t *>(game::simulation::CObjectList::Instance()[first[i]]);
        if (object == nullptr || !kind(object[OBJECT_KIND_BYTE]))
            continue;
        if (*reinterpret_cast<const uint16_t *>(object + OBJECT_TYPE_WORD) == (uint32_t)player)
            --needed;
        if (needed == 0)
            return true;
    }
    return false;
}

}

/* 0x4800C0 (cdecl; ret 0): three arguments (id, kind, tile type). For an id 1..count (0x7D207C), 0x455720 (thiscall on
   0x72C450) gives the first object of (id, kind); pushes how many objects of that list stand on a tile of the type.
   An object of the list that is not of kind 1 is read through a null pointer, as in the original. */
int CC_CDECL S4R_LuaCommand_4800C0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int id   = ArgInt(holder, 1);
    const int kind   = ArgInt(holder, 2);
    const int type = ArgInt(holder, 3);

    int count = 0;
    if (BelowScriptCount(id)) {
        /* the CSettlers object (CSettlers::Instance); 0x455720 */
        uint32_t next = S4R_CSettlers_Lookup(&game::simulation::CSettlers::Instance(), id, kind);
        while (next != 0) {
            const uint8_t *object = reinterpret_cast<const uint8_t *>(game::simulation::CObjectList::Instance()[next]);
            if (object != nullptr && object[OBJECT_KIND_BYTE] != 1)
                object = nullptr;
            if (TileTypeUnder(object) == type)
                ++count;
            next = *reinterpret_cast<const uint16_t *>(object + OBJECT_NEXT_WORD);
        }
    }
    const int result = PushNumberResult((double)count);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x480EB0 (cdecl; ret 0): as 0x4800C0, the list's head being the word 0x732058[id * 6 + kind] and the objects of kind
   4 or 2. */
int CC_CDECL S4R_LuaCommand_480EB0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int id   = ArgInt(holder, 1);
    const int kind   = ArgInt(holder, 2);
    const int type = ArgInt(holder, 3);

    int count = 0;
    if (BelowScriptCount(id)) {
        uint32_t next = game::simulation::KindHeadTable::Head(kind, id);
        while (next != 0) {
            const uint8_t *object = reinterpret_cast<const uint8_t *>(game::simulation::CObjectList::Instance()[next]);
            if (object != nullptr && object[OBJECT_KIND_BYTE] != 4 && object[OBJECT_KIND_BYTE] != 2)
                object = nullptr;
            if (TileTypeUnder(object) == type)
                ++count;
            next = *reinterpret_cast<const uint16_t *>(object + OBJECT_NEXT_WORD);
        }
    }
    const int result = PushNumberResult((double)count);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x480750 (cdecl; ret 0): two arguments (player, n); pushes 1 when the list 0x794C08 holds n objects of kind 1 of the
   player, else 0. */
int CC_CDECL S4R_LuaCommand_480750(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    const int needed = ArgInt(holder, 2);
    const bool met = PlayerHasObjects([](uint8_t kind) { return kind == 1; }, player, needed);
    const int result = PushNumberResult(met ? 1.0 : 0.0);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4814D0 (cdecl; ret 0): as 0x480750 for objects of kind 4 or 2. */
int CC_CDECL S4R_LuaCommand_4814D0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    const int needed = ArgInt(holder, 2);
    const bool met = PlayerHasObjects([](uint8_t kind) { return kind == 4 || kind == 2; }, player, needed);
    const int result = PushNumberResult(met ? 1.0 : 0.0);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x483F00 (cdecl; ret 0): three arguments (x, y, r). For a cell on the map and r 1..0x4A, the offsets 0 .. n of the
   spiral table 0x66E6EC (signed dx, dy in the first two bytes of each dword; n = the word 0x66E5BE[r * 2]) are visited;
   pushes how many of those cells hold an object of kind 0x20 with a type 1..0x16. */
int CC_CDECL S4R_LuaCommand_483F00(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x = ArgInt(holder, 1);
    const int y = ArgInt(holder, 2);
    const int r = ArgInt(holder, 3);

    int count = 0;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if ((uint32_t)x < size && (uint32_t)y < size && r > 0 && r < 0x4B) {
        const int last = reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x06u))[r * 2];
        const int8_t *offsets = game::movement::WalkTables::Spiral();
        for (int i = 0; i <= last; ++i) {
            const uint32_t cx = (uint32_t)(x + offsets[i * 4]);
            const uint32_t cy = (uint32_t)(y + offsets[i * 4 + 1]);
            if (cx >= size || cy >= size)
                continue;
            const uint32_t id = game::map::Landscape::Get().ObjectStore()[size * cy + cx];
            const uint8_t *object = reinterpret_cast<const uint8_t *>(game::simulation::CObjectList::Instance()[id]);
            if (object == nullptr || object[OBJECT_KIND_BYTE] != 0x20)
                continue;
            const int type = *reinterpret_cast<const uint16_t *>(object + OBJECT_TYPE_WORD);
            if (type >= 1 && type <= 0x16)
                ++count;
        }
    }
    const int result = PushNumberResult((double)count);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x485C00 (cdecl; ret 0): five arguments (player..y), the tests of 0x4826D0 with a team for the player: race below 0 is
   replaced by the player's dword 0x7D19B4 + player * 0x30, and must be below 5. Pushes what 0x4B6E50 returns for
   (player, spell, x, y, (race | 8) << 24, 0), else 0. */
int CC_CDECL S4R_LuaCommand_485C00(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    int race       = ArgInt(holder, 2);
    const int spell = ArgInt(holder, 3);
    const int x = ArgInt(holder, 4);
    const int y = ArgInt(holder, 5);

    int value = 0;
    if ((uint32_t)(player - 1) <= 7u && game::CPlayerManager::Team(player) > 0) {
        if (race < 0)
            race = game::CPlayerManager::Info(static_cast<int>(player)).race;
        const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
        if (race < 5 && spell >= 0 && spell < 8 && (uint32_t)y < size && (uint32_t)x < size) {
            const uint32_t flags = ((uint32_t)race | 8u) << 24;
            value = S4R_CPriestRole_CastSpell(player, spell, x, y, flags, 0); /* 0x4B6E50 */
        }
    }
    const int result = PushNumberResult((double)value);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace game::script */
