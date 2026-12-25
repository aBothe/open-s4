/* game/simulation/ObjectIds.hpp - lookups by id in the shared object list (CObjectList.hpp) */
#ifndef S4R_OBJECTIDS_HPP
#define S4R_OBJECTIDS_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

/* 0x46F3D0 (one argument: the id; ret 4; not cdecl): the object of the id when its kind (+0x0A) is FlyingEntity, else null.
   Used by the logic step of CSlaveRole (0x45A600). */
ObjectBase *FlyingEntityOfId(int id);

/* 0x45B000 (stdcall, one argument: the object; ret 4; a guess of its job): when the flag 0x8000 (+0x14) is clear and the cell
   word of the object's cell is its id, the flag 0x100 is set; then the object manager releases the id (Update(id, 0)).
   Called from the logic step (0x45A600) and from 0x45ACBD of CSlaveRole. */
void ReleaseObjectInCell(ObjectBase *obj);

}

/* the hook entries */
void *CC_STDCALL S4R_FlyingEntityOfId(int id);
/* 0x46F3B0 (stdcall, one stack argument: the id; ret 4): the twin of FlyingEntityOfId (ObjectIds_FlyingEntity46F3B0.cpp) */
void *CC_STDCALL S4R_FlyingEntityOfId_46F3B0(int id);
void CC_STDCALL S4R_ReleaseObjectInCell(game::simulation::ObjectBase *obj);

#endif
