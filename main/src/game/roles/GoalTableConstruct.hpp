/* game/roles/GoalTableConstruct.hpp - the constructor 0x00473030 of the goal table (thiscall, no arguments; ret 0; returns this;
   the object is 0x14DC bytes, allocated by the caller). Its body is in GoalTable_Construct.cpp; the two XML loads it makes are
   in GoalTable_LoadJobInfo.cpp (GameData\JobInfo.xml) and GoalTable_LoadJobSoundList.cpp (GameData\jobSoundList.xml).

   The table: entries[kind][word] (kind < GoalTable::kRows, word < GoalTable::kColumns) are dwords of the object, each a pointer to
   a list object (0xC bytes: allocator byte, head pointer at +4, size at +8) of CEntityTask records. Some callees are called
   through the typedefs below; their argument order and cleanup follow the disassembly. */
#ifndef S4R_GOALTABLECONSTRUCT_HPP
#define S4R_GOALTABLECONSTRUCT_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "s4.h"
#include "io/xml/AdvXmlBridge.h"
#include "game/roles/GoalTable.hpp"
#include "game/tasks/CEntityTask.hpp"
#include "resources/CGfxManager.hpp"
#include "config/CConfigManager.hpp"
#include "game/names/CNameValueMap.hpp"
#include "msvc6/MsvcListNode.hpp"
#include "UnownedFunctions_Sweep3.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "crt/Msvcrt.hpp"

namespace game::roles {

/* the types the constructor calls some of its callees through (the original's conventions) */
namespace goal_table_raw {
/* 0x00585FC0 (thiscall, the GfxManager in ecx, two stack arguments: the kind, the index; ret 8): the lookup of a settler job */
using GfxLookupFn = uint32_t(CC_THISCALL *)(void *gfx, uint32_t kind, uint32_t index);
/* 0x00585FA0 (thiscall, three stack arguments: the kind, the lookup value, the third value; ret 0xC): returns a byte (al) */
using GfxByteFn = uint8_t(CC_THISCALL *)(void *gfx, uint32_t kind, uint32_t value, uint32_t third);
/* 0x004474D0 (two stack arguments, both 0 here; ret 8; ecx is not read): allocates a 0x20-byte list head and returns it (eax) */
using ListNewFn = void *(CC_STDCALL *)(uint32_t first, uint32_t second);
/* 0x00474340 (thiscall, one stack argument: the out dword; ret 4): *out = the first node (head->next), returns out */
using ListBeginFn = uint32_t *(CC_THISCALL *)(void *list, uint32_t *out);
/* 0x00447470 (thiscall, three stack arguments: the out iterator, the position, the record; ret 0xC): inserts a copy of the record */
using ListInsertFn = void *(CC_THISCALL *)(void *list, void *out, uint32_t position, const game::tasks::CEntityTask *record);
/* 0x004598A0 (thiscall, three stack arguments: the out iterator, the first and the last node; ret 0xC): erases the range */
using ListEraseFn = void *(CC_THISCALL *)(void *list, void *out, uint32_t first, uint32_t last);
/* 0x00496220 (thiscall, the name table in ecx, one stack argument: the name (std::string *); ret 4): the value of the name */
using NameValueFn = int32_t(CC_THISCALL *)(void *map, const msvc6::MsvcString *name);
/* 0x005994E0 (cdecl, no arguments; ret 0): the object of the anim list names (the object's vfunc slot 8 gives the value of a name) */
using AnimDefinesFn = void *(CC_CDECL *)();
/* 0x004F69B0 (cdecl, the format and one string; ret 0): the trace print of the load errors */
using PrintFn = void(CC_CDECL *)(const char *format, const char *name);
} /* namespace goal_table_raw */

/* the constructor body (see GoalTable_Construct.cpp); the object at self has 0x14DC bytes */
constexpr uint32_t kGoalTableObjectBytes = 0x14DC;

/* the constructor body: zeroes the table, builds the lists of the two tables, loads JobInfo.xml and then jobSoundList.xml */
GoalTable *ConstructGoalTable(GoalTable *self);
/* GameData\JobInfo.xml: fills the job lists of the table. False when the file cannot be read (then the sound list is not loaded). */
bool ConstructLoadJobInfo(GoalTable *self);
/* GameData\jobSoundList.xml: fills the job sound table at 0x00732F80 (the constructor zeroes it first) */
void ConstructLoadJobSoundList(GoalTable *self);

/* the table cell of a kind and a word: the dword at (kind * kColumns + word) * 4 from the object, computed in 32 bits as the original does */
inline uint32_t *GoalTableCell(GoalTable *self, uint32_t kind, uint32_t word)
{
    const uint32_t index = kind * static_cast<uint32_t>(GoalTable::kColumns) + word;
    return reinterpret_cast<uint32_t *>(self->entries + index);
}

/* the GfxManager of the game (the global at 0x00A32A1C) */
inline void *GoalTableGfxManager()
{
    return resources::CGfxManager::Current();
}

/* the C library's atoi, through the import slot 0x005C176C (cdecl) */
inline int32_t GoalTableAtoi(const char *text)
{
    return crt::Atoi(text);
}

/* the text of a child (its first child of the name), "" when the child is missing */
inline const char *GoalTableChildText(AdvXmlDocument *document, const AdvXmlElement *element, const char *name)
{
    return AdvXml_Text(document, AdvXml_Child(element, name, 0));
}

/* the value of a name in the anim list names (0x005994E0 and its vfunc slot 8 at 0x20); -1 when the name is not one of them */
inline int32_t GoalTableAnimValue(const char *text)
{
    void *defines = reinterpret_cast<goal_table_raw::AnimDefinesFn>(&S4R_GetConfig)() /* 0x5994E0 */;
    return static_cast<config::CConfigManager *>(defines)->CallLookupValue(text);
}

/* the value of a name in the name table (0x496220 with the table in ecx); the name is copied into a std::string for the call */
inline int32_t GoalTableNameValue(void *map, const char *text)
{
    msvc6::MsvcString name;
    name.Init(text);
    const int32_t value = reinterpret_cast<goal_table_raw::NameValueFn>(&::game::names::S4R_CNameValueMap_ValueByName)(map, &name) /* 0x496220 */;
    name.Free();
    return value;
}

/* a new list object (0xC bytes): the allocator byte (uninitialised in the original; written as 0), the head from 0x4474D0 at +4 and
   size 0 at +8. Null when the allocation fails (the original then stores 0). */
inline game::tasks::EntityTaskList *GoalTableNewList()
{
    auto *const list = static_cast<game::tasks::EntityTaskList *>(game_new(sizeof(game::tasks::EntityTaskList)));
    if (list == nullptr) {
        return nullptr;
    }
    list->allocator = 0;
    list->sentinel = static_cast<game::tasks::EntityTaskNode *>(
        reinterpret_cast<goal_table_raw::ListNewFn>(reinterpret_cast<void *>(&msvc6::S4R_MsvcListNode_Construct))(0u, 0u));
    list->size = 0;
    return list;
}

/* the original's erase of a list's whole range (0x474340 gives the first node, the head is the dword at +4; 0x4598A0 erases
   first..head). A new list
   has its head as the only node, so this is a no-op there, as in the original. */
inline void GoalTableEraseAll(game::tasks::EntityTaskList *list)
{
    uint32_t firstNode = 0;
    reinterpret_cast<goal_table_raw::ListBeginFn>(&S4R_CopyWordThroughFieldPointer_474340)(list, &firstNode);
    const uint32_t head = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list->sentinel));
    uint32_t out[2] = {0, 0};
    reinterpret_cast<goal_table_raw::ListEraseFn>(reinterpret_cast<void *>(&S4R_EntityTaskList_EraseRange))(list, out, firstNode, head);
}

/* inserts a copy of the record at the end of the list (0x447470 with the list's head as the position) */
inline void GoalTableInsertRecord(game::tasks::EntityTaskList *list, const game::tasks::CEntityTask *record)
{
    const uint32_t head = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list->sentinel));
    uint32_t out[2] = {0, 0};
    reinterpret_cast<goal_table_raw::ListInsertFn>(reinterpret_cast<void *>(&S4R_EntityTaskList_Insert))(list, out, head, record);
}

} /* namespace game::roles */

/* hook entry: the constructor 0x00473030 (thiscall, no arguments; ret 0; eax = this) */
game::roles::GoalTable *CC_THISCALL S4R_GoalTable_Construct(game::roles::GoalTable *self); /* 0x473030 */

#endif
