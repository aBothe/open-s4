/* game/animals/CAnimal_SetKindEntry.cpp - the original 0x4183D0 (thiscall: self in ecx; two stack arguments: the kind entry and the
   count of task nodes to skip; ret 8; no result: the only original caller, at 0x41820C, does not read eax).
   The kind entry goes to kindEntry (+0x70). Then the walker is made as in CAnimal::SetKind (0x418910): CWalking::Create(0, 0)
   (0x5257F0), the owned flag (byte +0x50) and the walker (+0x54) are assigned, the old walker is deleted through its virtual slot 14
   when it is owned and not the same, and walker slot 2 gets (-1, 0). Then the registry 0x526010 (Reregister, as SetKind does), and
   the task pointer (+0x5C) becomes taskList->sentinel->next (the list at +0x58, sentinel at +4), which moves on by one node for each
   skipped node.
   The original's SEH frame is not reproduced: the walker temporary's cleanup is dead, since the flag is cleared before it can run.
   As in the original, a null walker is not checked (the slot 2 call faults the same way). */
#include "s4.h"
#include "game/animals/CAnimal.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/tasks/EntityTaskNode.hpp"

namespace game::animals {

/* 0x4183D0 (thiscall, two stack arguments: the kind entry and the number of task nodes to skip; ret 8; void) */
void CAnimal::SetKindEntry(AnimalKind *entry, unsigned skip)
{
    kindEntry = entry; /* +0x70 */

    /* the walker: a new CWalkingNormal (kind 0); the one held before is deleted when it is not the same (as in SetKind) */
    game::movement::CWalking *walker = game::movement::CWalking::Create(0, 0);
    const bool created = walker != 0;
    game::movement::CWalking *old = this->walker;
    if ((void *)old == (void *)walker) {
        if (created)
            walkerOwned = 1;
    } else {
        if (walkerOwned != 0 && old != 0)
            ((void (CC_THISCALL *)(void *, int))VFUNC(old, 14))(old, 1); /* the deleting destructor */
        walkerOwned = created ? 1 : 0;
    }
    this->walker = walker;
    /* the walker's virtual slot 2 with (-1, 0) */
    walker->CallSetPosition(-1, 0);

    /* the registry of the animal (0x526010, cdecl, one argument: the object), as SetKind calls it */
    reinterpret_cast<game::movement::CWalking *>(this)->Reregister();

    /* the task pointer: the first node of the task list, then skip nodes forward (next at +0 of each node) */
    task = taskList->sentinel->next;
    for (unsigned i = 0; i < skip; ++i)
        task = task->next;
}

} /* namespace game::animals */

/* 0x4183D0 (thiscall, two stack arguments; ret 8; void): see the file header */
void CC_THISCALL S4R_CAnimal_SetKindEntry(game::animals::CAnimal *self, game::animals::AnimalKind *entry, unsigned skip)
{
    self->SetKindEntry(entry, skip);
}
