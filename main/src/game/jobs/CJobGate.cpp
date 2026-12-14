/**
 * @file CJobGate.cpp
 * @brief CJobGate (guess, no RTTI: the job gate of the object table; the list at +0xB0, counters at +0xC0 and +0xC4, limit at +0xC8)
 * @details
 *   `src/game/jobs/CJobGate.cpp` (with `CJobGate.hpp`)
 *   the dispatch `CJobGate::Assign` (0x466350) and its guard `CJobGate::CanAdd` (0x466C10). The dispatch adds a record to the list, sets its flags, adds its weight times the step to both counters, and releases the object: a settler gets its goal (`GoalTable::SendOwnGoal`, 0x454010), its slot 14 and the task; a vehicle gets `ObjectBase::UnregisterUnlessHeld` and the task. Flags at +0x14 are cleared with 0xFFFFDEFF. Boundary (original): none, the callees are rebuilt (see the rows below). Checked: `checkrets` 0 mismatches (2109 hooks); romans1 seed trace identical with the five new hooks skipped and on (7 of 7 lines). Not reached: the dispatch runs only from an AI routine at 0x47FD3F (and 0x480BA6), which the catapult and ship save does not call in about 12 s; the vehicle branch is therefore not run in game. See BUGS.md row 136 (the guard refuses kind 2).
 */

/* game/jobs/CJobGate.cpp - CJobGate::CanAdd (0x466C10, the guard) and CJobGate::Assign (0x466350, the dispatch). */
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/jobs/CJobRecord.hpp"
#include "game/jobs/CJobRecordList.hpp"
#include "game/jobs/CJobGate.hpp"
#include "game/CObjectList.hpp"

using game::simulation::CObjectList;

namespace game::jobs {

/* the object table (one ObjectBase pointer per id; 0 = none) and its last index (0x778A50, s4.h / ObjectIds) */
#define JOB_LAST_INDEX    (*(uint32_t *)0x00778A50)

/* 0x466C10 (thiscall; ret 8) */
bool CJobGate::CanAdd(unsigned kind, unsigned word)
{
    int step;
    if (kind == 1) {
        step = 1;                       /* a settler */
    } else {
        if (kind != 4)
            return false;               /* other kinds (vehicles of kind 2 included) are refused here */
        if (word != 5 && word != 4)
            return false;
        step = 5;
    }
    if (limit < counterA + step || limit < counterB + step)
        return false;
    return true;
}

/* 0x466350 (thiscall; ret 4) */
bool CJobGate::Assign(unsigned index)
{
    if (index > JOB_LAST_INDEX)
        return false;
    game::simulation::ObjectBase *obj = CObjectList::Instance()[index];
    if (obj == nullptr)
        return false;

    const unsigned kind = (unsigned)(uint8_t)obj->kind;
    if (!CanAdd(kind, obj->word0C))
        return false;

    /* the settler (kind 1) or the vehicle (kind 2 or 4) of the entry; any other kind is refused */
    game::simulation::ObjectBase *settler = (kind == 1) ? obj : nullptr;
    game::simulation::ObjectBase *vehicle = (kind == 2 || kind == 4) ? obj : nullptr;
    if (settler == nullptr && vehicle == nullptr)
        return false;

    /* the record: kind, word, weight 1, the index, the rest 0 */
    CJobRecord rec;
    rec.kind     = (int32_t)kind;
    rec.word     = (int32_t)obj->word0C;
    rec.weight   = 1;
    rec.index    = index;
    rec.reserved = 0;
    rec.flagA    = 0;
    rec.flagB    = 0;
    rec.pad[0]   = 0;
    rec.pad[1]   = 0;
    list.InsertN(list.last, 1, &rec);

    /* the record just added (the last one): the step is 5 for kind 4 with word 4 or 5, else 1 */
    CJobRecord &newest = list.last[-1];
    const int step = (newest.kind == 4 && (newest.word == 5 || newest.word == 4)) ? 5 : 1;
    newest.flagA = 1;
    newest.flagB = 1;
    counterA += newest.weight * step;
    counterB += newest.weight * step;

    if (settler != nullptr) {
        game::roles::GoalTable::SendOwnGoal(settler);
        ((void (CC_THISCALL *)(void *))VFUNC(settler, 14))(settler);   /* UnregisterAndHold, the subclass's slot */
        settler->ClearTaskByManager();
        settler->field14 = (int)((uint32_t)settler->field14 & 0xFFFFDEFFu);
    } else {
        vehicle->UnregisterUnlessHeld();
        vehicle->ClearTaskByManager();
        vehicle->field14 = (int)((uint32_t)vehicle->field14 & 0xFFFFDEFFu);
    }
    return true;
}

}

/* the hook entries */
bool CC_THISCALL S4R_CJobGate_Assign(game::jobs::CJobGate *self, unsigned index) { return self->Assign(index); }

bool CC_THISCALL S4R_CJobGate_CanAdd(game::jobs::CJobGate *self, unsigned kind, unsigned word) { return self->CanAdd(kind, word); }
