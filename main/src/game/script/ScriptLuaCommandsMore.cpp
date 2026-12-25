/**
 * @file ScriptLuaCommandsMore.cpp
 * @brief Lua commands of the script code (namespace game::script): 0x482BB0, 0x482BD0, 0x482BF0, 0x482E00, 0x483440,
 *        0x483620, 0x483840 and 0x483D70 of S4_Main.exe (declared in ScriptLuaCommandsMore.hpp).
 * @details
 *   Each argument is read with the script holder (ArgInt: Select, the type check of S4R_LuaCheckArg, lua_tonumber and the
 *   original's ftol as a C cast; ArgString the same with lua_tostring). The callees are the original's: operator new and
 *   delete (msvc6::OperatorNew, msvc6::OperatorDelete), util::CopyWords (0x442720), CTextMsgHandler::ShowText (0x4F5B10),
 *   CBuilding::Demolish (0x41FA60), CBuilding::RemoveFromMap (0x41FBA0), CBuilding::StateTest (0x4262E0),
 *   CBuildingLists::FirstObject (0x426020), BBSupportDbgReport (BB_Support.dll, stdcall) and the not yet named 0x51CF60
 *   (cdecl, four arguments, a byte result).
 *   The word list at 0x794C0C (begin) and 0x794C10 (end) is the selection of the input processor (u16 object ids).
 *   0x483440 frees the block start of the copy (the first local, [esp+0x14] in the original). The end pointer (the second
 *   local) is not freed: the original reads [esp+0x1c] after two pushes for 0x5A3C00, which is the first local.
 */

#include "s4.h"
#include "BBSupportImports.h"
#include "lua/LuaCore.hpp"
#include "util/ByteRanges.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/ScriptLuaCommandsMore.hpp"

#define lua_getparam   lua::GetParam
#define lua_tonumber   lua::ToNumber
#define lua_tostring   lua::ToString
#define lua_pushnumber lua::PushNumber

/* the globals and the fields these commands read (guesses by use where the original has no name) */
#define SELECTION_BEGIN_GLOBAL  0x00794C0Cu /* the selection's u16 ids: begin */
#define SELECTION_END_GLOBAL    0x00794C10u /* the selection's u16 ids: end */
#define BUILDING_LISTS_OBJECT   0x006E4F80u
#define OBJECT_KIND_BYTE        0x0Au
#define OBJECT_TYPE_WORD        0x0Cu
#define OBJECT_NEXT_WORD        0x2Au
#define OBJECT_FLAGS_DWORD      0x14u
#define OBJECT_DATA_PTR         0x58u
#define DATA_FLAG_BYTE          0x1Du
#define DATA_COUNT_A_BYTE       0x17Cu /* guess: a count of the data, the first of two */
#define DATA_COUNT_B_BYTE       0x17Du /* guess: a count of the data, the second of two */
#define KIND_BUILDING           8u
#define OBJECT_FLAG_NO_DEMOLISH 0x4000000u
#define SLOT_4                  0x10u /* the vtable byte offset of slot 4 */

namespace game::script {

namespace {

typedef void (CC_THISCALL *ObjectVoidFn)(void *);
typedef int (CC_CDECL *Callee51CF60Fn)(int, int, int, int);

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

/* the Lua argument `index` as a string (lua_tostring of the stack index); null when it is not a string */
const char *ArgString(SLuaHolder *holder, int index)
{
    holder->Select();
    S4R_LuaCheckArg(holder, index);
    return lua_tostring(lua_getparam(index));
}

/* the event sender etc. are not used here; the object of an id from the shared object table (one pointer per id) */
void *ObjectById(uint32_t id)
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

uint32_t DwordAt(const void *obj, uint32_t offset)
{
    return *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(obj) + offset));
}

void *PtrAt(const void *obj, uint32_t offset)
{
    return *reinterpret_cast<void *const *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(obj) + offset));
}

/* the function at byte offset `slot` of the object's vtable */
void *VirtualAt(void *obj, uint32_t slot)
{
    void *const *vtable = *reinterpret_cast<void *const *const *>(obj);
    return vtable[slot / 4u];
}

/* the building lists object at 0x6E4F80 */
game::buildings::CBuildingLists *BuildingLists()
{
    return reinterpret_cast<game::buildings::CBuildingLists *>(static_cast<uintptr_t>(BUILDING_LISTS_OBJECT));
}

/* the team of a player 1..8 is above zero (the original's range test and setg on the team table) */
bool PlayerHasTeam(int player)
{
    return (uint32_t)(player - 1) <= 7u && game::CPlayerManager::Team(player) > 0;
}

/* operator delete of the block the original passes (the block start of the copy in 0x483440, see the file comment) */
void FreeBlock(uint32_t block)
{
    msvc6::OperatorDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(block)));
}

} /* namespace */

/* 0x482BB0 (cdecl; ret 0): the block of 1000000000 bytes is allocated and freed when the allocation gives one */
void CC_CDECL S4R_LuaCommand_482BB0(void)
{
    void *block = msvc6::OperatorNew(1000000000u);
    if (block != nullptr)
        msvc6::OperatorDelete(block);
}

/* 0x482BD0 (cdecl; ret 0): Debug.FatalError. BBSupportDbgReport (stdcall: 1, the file, the line 0x943, the message) answers 1
   for a break, which is an int3 in the original */
void CC_CDECL S4R_LuaCommand_482BD0(void)
{
    if (BBSupportDbgReport(1, "D:\\Src\\SOURCESAFE\\SETTLERS4PROJECT\\S4_MAIN\\Script\\Script.cpp", 0x943u,
                           "SCRIPT: Debug.FatalError() called.") == 1)
        __asm__ volatile("int3");
}

/* 0x482BF0 (cdecl; ret 0): the argument 1 as text, shown with ShowText (player 0, x 0, y 0, force 1) when it is not null */
void CC_CDECL S4R_LuaCommand_482BF0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const char *text = ArgString(holder, 1);
    if (text != nullptr)
        game::CTextMsgHandler::ShowText(text, 0, 0, 0, 1);
}

/* 0x482E00 (cdecl; ret 0): the building of the id (argument 1, above zero) is demolished (CBuilding::Demolish, 0x41FA60) when
   its kind byte is 8 and the flag 0x4000000 of the word at +0x14 is clear */
void CC_CDECL S4R_LuaCommand_482E00(void)
{
    const int id = ArgInt(CurrentLuaHolder(), 1);
    if (id <= 0)
        return;
    void *obj = ObjectById(static_cast<uint32_t>(id));
    if (obj == nullptr || ByteAt(obj, OBJECT_KIND_BYTE) != KIND_BUILDING)
        return;
    if ((DwordAt(obj, OBJECT_FLAGS_DWORD) & OBJECT_FLAG_NO_DEMOLISH) != 0)
        return;
    S4R_CBuilding_Demolish(static_cast<game::simulation::CBuilding *>(obj));
}

/* 0x483440 (cdecl; ret 0): the selection is copied into a new block (two bytes per id; the copy is the original's
   CopyWords, 0x442720), and the ids are scanned for a building (kind byte 8) of the type of argument 1. The result is pushed
   as 1.0 or 0.0. The block start of the copy is freed, as the original does. */
void CC_CDECL S4R_LuaCommand_483440(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int wanted = ArgInt(holder, 1);

    const uint32_t first = GAME_VAR(uint32_t, SELECTION_BEGIN_GLOBAL);
    const uint32_t last = GAME_VAR(uint32_t, SELECTION_END_GLOBAL);
    int32_t count = first != 0 ? static_cast<int32_t>(last - first) >> 1 : 0;
    if (count < 0)
        count = 0;

    const uint32_t copy = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
        msvc6::OperatorNew(static_cast<uint32_t>(count) * 2u)));
    const uint32_t copyEnd = util::CopyWords(first, last, copy);

    bool found = false;
    const int32_t words = static_cast<int32_t>(copyEnd - copy) >> 1;
    if (copy != 0 && words > 0) {
        const uint16_t *ids = reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(copy));
        for (int32_t i = 0; i < words && !found; ++i) {
            void *obj = ObjectById(ids[i]);
            if (obj != nullptr && ByteAt(obj, OBJECT_KIND_BYTE) == KIND_BUILDING &&
                static_cast<uint32_t>(WordAt(obj, OBJECT_TYPE_WORD)) == static_cast<uint32_t>(wanted))
                found = true;
        }
    }

    holder->Select();
    lua_pushnumber(found ? 1.0 : 0.0);
    FreeBlock(copy); /* the block start, as the original's [esp+0x1c] reads it with two pushes outstanding */
}

/* 0x483620 (cdecl; ret 0): the objects of the list from CBuildingLists::FirstObject (player, kind) are walked through the
   next word at +0x2A. The count gets the sum of the two bytes at +0x17C and +0x17D of the data when CBuilding::StateTest of the
   type is true, else 1 when the data's flag byte at +0x1D is zero. The count is pushed as a number. */
void CC_CDECL S4R_LuaCommand_483620(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    const int kind = ArgInt(holder, 2);

    uint32_t id = static_cast<uint32_t>(S4R_CBuildingLists_FirstObject(BuildingLists(), player, kind));
    uint32_t total = 0;
    while (id != 0) {
        void *obj = ObjectById(id);
        const uint32_t type = WordAt(obj, OBJECT_TYPE_WORD);
        if (S4R_CBuilding_StateTest(type)) {
            void *data = PtrAt(obj, OBJECT_DATA_PTR);
            total += static_cast<uint32_t>(ByteAt(data, DATA_COUNT_A_BYTE)) + ByteAt(data, DATA_COUNT_B_BYTE);
        } else if (ByteAt(PtrAt(obj, OBJECT_DATA_PTR), DATA_FLAG_BYTE) == 0) {
            total += 1u;
        }
        id = WordAt(obj, OBJECT_NEXT_WORD);
    }

    holder->Select();
    lua_pushnumber((double)static_cast<int32_t>(total));
}

/* 0x483840 (cdecl; ret 0): for the building of the id (argument 1), the action (argument 2): 0 calls its vtable slot 4, 1
   demolishes it (0x41FA60), 2 calls RemoveFromMap (0x41FBA0) with 0; the others do nothing */
void CC_CDECL S4R_LuaCommand_483840(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int id = ArgInt(holder, 1);
    const int action = ArgInt(holder, 2);

    void *obj = ObjectById(static_cast<uint32_t>(id));
    if (obj == nullptr || ByteAt(obj, OBJECT_KIND_BYTE) != KIND_BUILDING)
        return;
    switch (action) {
    case 0:
        ((ObjectVoidFn)VirtualAt(obj, SLOT_4))(obj);
        break;
    case 1:
        S4R_CBuilding_Demolish(static_cast<game::simulation::CBuilding *>(obj));
        break;
    case 2:
        S4R_CBuilding_RemoveFromMap41FBA0(static_cast<game::simulation::CBuilding *>(obj), 0u);
        break;
    default:
        break;
    }
}

/* 0x483D70 (cdecl; ret 0): four arguments (player, a2, a3, a4). The byte of 0x51CF60 (a2, a3, a4, player) is pushed when the
   player has a team, a2 and a3 are below the map size (unsigned) and a4 is 1..0x4A; otherwise 0 */
void CC_CDECL S4R_LuaCommand_483D70(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int player = ArgInt(holder, 1);
    const int a2 = ArgInt(holder, 2);
    const int a3 = ArgInt(holder, 3);
    const int a4 = ArgInt(holder, 4);

    int result = 0;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if (PlayerHasTeam(player) && (uint32_t)a2 < size && (uint32_t)a3 < size && a4 > 0 && a4 < 0x4B)
        result = (int)(((Callee51CF60Fn)0x0051CF60u)(a2, a3, a4, player) & 0xFF);

    holder->Select();
    lua_pushnumber((double)result);
}

} /* namespace game::script */
