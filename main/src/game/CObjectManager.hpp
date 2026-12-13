/* game/CObjectManager.hpp - CObjectManager (a guess, no RTTI: the object manager whose object is the pointer at 0xA32A2C; the
   calls of the object table's ids go through it). Only the two methods used by the release path are here: 0x476070
   (Update, kept original: it is the manager's own code, a boundary) and 0x455550 (ReleaseId: Update with value 0). */
#ifndef S4R_COBJECTMANAGER_HPP
#define S4R_COBJECTMANAGER_HPP

#include "msvc6.h"
#include "msvc6_deque.h"

namespace game::simulation {

class CObjectManager {
public:
    uint32_t pad00;                              /* +0x00: not read by the rebuilt code */
    /* +0x04: the task lists, 0x20 deque records of 0x30 bytes (uint16 object ids, one list per task) */
    msvc6::DequeRecord<uint16_t> *taskRecords;

    /* the object: the pointer stored at 0xA32A2C (the manager's address is the value, not the address) */
    static void *Current();

    /* 0x476940 (thiscall, two stack arguments: the task and the id; ret 8): when the task (0..0x1F) lists the id, the id is
       erased from that task's list, and the object's flag 0x20000000 (+0x14) is cleared. Other tasks and ids: nothing. */
    void RemoveFromTask(int task, int id);

    /* 0x476070 (thiscall, two stack arguments: the id and the value; ret 8): the manager's update of an id. Kept original
       (the boundary); called through its address. */
    static void Update(int id, int value);

    /* 0x455550 (thiscall, one stack argument: the id; ret 4; the caller's ecx is not used): Update(id, 0) on the manager */
    static void ReleaseId(int id);
};

}

static_assert(offsetof(game::simulation::CObjectManager, taskRecords) == 0x04, "CObjectManager::taskRecords");

/* the hook entry for 0x455550 (thiscall: the caller's ecx comes first and is not used; the id is the stack argument) */
void CC_THISCALL S4R_CObjectManager_ReleaseId(void *unusedEcx, int id);

/* the hook entry for 0x476940 (thiscall: the manager in ecx; the task and the id are the stack arguments) */
void CC_THISCALL S4R_CObjectManager_RemoveFromTask(game::simulation::CObjectManager *self, int task, int id);

#endif
