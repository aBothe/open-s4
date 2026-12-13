/* game/ObjectIds.hpp - the ids of the shared object table (0x738A4C, one pointer per id), see s4.h */
#ifndef S4R_OBJECTIDS_HPP
#define S4R_OBJECTIDS_HPP

#include "msvc6.h"
#include "game/ObjectBase.hpp"

namespace game::simulation {

/* the shared object table: one ObjectBase pointer per object id (ids are 16-bit), 0 = no object. It is at 0x738A4C; the
   highest ids are kept after it, at 0x778A50 and 0x778A54 (RegisterObject). Code that reads a kind's fields by offset casts
   the element to a byte pointer. */
typedef ObjectBase *ObjectTable[0x10000];

}

#define g_objects (*(game::simulation::ObjectTable *)0x00738A4C)

namespace game::simulation {

/* 0x475FE0 (cdecl, three arguments): puts obj at the id; when serial is set, the object gets the next serial number
   (+4); the highest ids are kept (0x778A50 and 0x778A54) */
void RegisterObject(int id, void *obj, bool serial);

/* 0x475F50 (cdecl, no arguments): the first free id from the last search position on; -1 when there is none (the
   search then starts at 0xFFFF). Both cases write a line into the trace ring. */
int AllocObjectId();

/* 0x46F3D0 (one argument: the id; ret 4; not cdecl): the object of the id when its kind (+0x0A) is FlyingEntity, else null.
   Used by the logic step of CSlaveRole (0x45A600). */
ObjectBase *FlyingEntityOfId(int id);

}

/* the hook entries */
void CC_CDECL S4R_RegisterObject(int id, void *obj, int serial);
int CC_CDECL S4R_AllocObjectId();
void *CC_STDCALL S4R_FlyingEntityOfId(int id);

#endif
