/**
 * @file EntityTask.cpp
 * @brief EntityTask (RTTI CEntityTask, vtable 0x5C3018, 0x18 bytes, struct in CAnimal.hpp)
 * @details
 *   the copy constructor 0x413E30: the CPersistence vtable (0x5C2224) first, the payload (+4..+0x15), then the CEntityTask vtable. Boundary: none (leaf). Checked: `checkrets` 2150 hooks, 0 mismatches; dark-test seed trace identical with the hook skipped and on (6 of 6). Not confirmed by a test: the copy is reached only from the persistence loader (0x4088D0 and the thief loader 0x45D900, still original), which the seed runs do not exercise.
 */

/* game/animals/EntityTask.cpp - EntityTask (RTTI CEntityTask, vtable 0x5C3018, CAnimal.hpp): the copy 0x413E30.
   The copy stores the CPersistence vtable (0x5C2224) first, copies the payload (+4..+0x15, the fields of the
   record) and then stores the CEntityTask vtable, so the derived vtable is the one left in place. */
#include "msvc6.h"
#include "game/CPersistence.hpp"
#include "game/animals/CAnimal.hpp"
#include "game/animals/EntityTask.hpp"

#define VTBL_ENTITYTASK ((const void *)0x005C3018)

/* 0x413E30 (cdecl; ret 0): copy constructor of an EntityTask: destination, source */
void CC_CDECL S4R_EntityTask_Copy(void *dst, const void *src)
{
    game::animals::EntityTask *d = static_cast<game::animals::EntityTask *>(dst);
    const game::animals::EntityTask *s = static_cast<const game::animals::EntityTask *>(src);

    d->vtbl = const_cast<void *>(VTBL_CPersistence);
    d->type = s->type;
    d->a5 = s->a5;
    d->a6 = s->a6;
    d->a7 = s->a7;
    d->value = s->value;
    d->a9 = s->a9;
    d->w0A = s->w0A;
    d->w0C = s->w0C;
    d->id = s->id;
    d->w10 = s->w10;
    d->w12 = s->w12;
    d->b14 = s->b14;
    d->b15 = s->b15;
    d->vtbl = const_cast<void *>(VTBL_ENTITYTASK);
}
