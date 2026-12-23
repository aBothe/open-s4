/* game/simulation/CMapObjectMgr_Destruct.cpp - the destructor body of the object manager (0x4754A0). */
#include "s4.h"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

namespace {

using List = msvc6::DequeRecord<uint16_t>;

/* 0x476E40 (thiscall, no arguments; ret 0; not rebuilt): the elements of one deque are popped and its blocks freed */
void ClearList(List *list)
{
    reinterpret_cast<void (CC_THISCALL *)(List *)>(0x00476E40)(list);
}

void ClearRange(List *first, List *last)
{
    for (; first != last; ++first)
        ClearList(first);
}

/* the vector's destructor: each list cleared, the buffer freed */
void FreeLists(List *&begin, List *&end, List *&capacity)
{
    ClearRange(begin, end);
    game_delete(begin);
    begin = nullptr;
    end = nullptr;
    capacity = nullptr;
}

}

/* 0x4754A0. The ids 1 to 0xFFFE are deleted (virtual slot 2 with flag 1; entry 0 and entry 0xFFFF are only cleared). The two
   vectors are first emptied (clear(): its element copy loop, 0x4783A0, runs from end to end, so never) and then destroyed,
   the killed lists first. */
void CMapObjectMgr::Destruct()
{
    CObjectList &objects = CObjectList::Instance();
    objects[0] = nullptr;
    for (unsigned id = 1; id < 0xFFFF; ++id) {
        if (ObjectBase *obj = objects[id]) {
            reinterpret_cast<void (CC_THISCALL *)(ObjectBase *, int)>(VFUNC(obj, 2))(obj, 1);
            objects[id] = nullptr;
        }
    }
    objects[0xFFFF] = nullptr;

    ClearRange(updateLists, updateListsEnd);
    updateListsEnd = updateLists;
    ClearRange(killedLists, killedListsEnd);
    killedListsEnd = killedLists;

    CObjectList::SearchStart() = 1;
    CObjectList::LastId() = 0;
    CObjectList::PeakId() = 0;
    CObjectList::NextSerial() = 1;

    FreeLists(killedLists, killedListsEnd, killedListsCapacity);
    FreeLists(updateLists, updateListsEnd, updateListsCapacity);
}

}

void CC_THISCALL S4R_CMapObjectMgr_Destruct(game::simulation::CMapObjectMgr *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}
