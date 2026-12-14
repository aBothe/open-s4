/**
 * @file CEntityTask.cpp
 * @brief CEntityTask (RTTI, vtable 0x5C3018, 0x18 bytes, CEntityTask.hpp)
 * @details
 *   the copy constructor 0x413E30: the CPersistence vtable (0x5C2224) first, the payload (+4..+0x15), then the CEntityTask vtable. Boundary: none (leaf). Checked: `checkrets` 2150 hooks, 0 mismatches; dark-test seed trace identical with the hook skipped and on (6 of 6). Not confirmed by a test: the copy is reached only from the persistence loader (0x4088D0 and the thief loader 0x45D900, still original), which the seed runs do not exercise.
 */

/* game/CEntityTask.cpp - CEntityTask: the copy 0x413E30.
   The copy stores the CPersistence vtable (0x5C2224) first, copies the payload (+4..+0x15, the fields of the
   record) and then stores the CEntityTask vtable, so the derived vtable is the one left in place. */
#include "msvc6.h"
#include "game/CPersistence.hpp"
#include "game/CEntityTask.hpp"

#define VTBL_ENTITYTASK ((const void *)0x005C3018)

/* 0x413E30 (cdecl; ret 0): copy constructor: destination, source */
void CC_CDECL S4R_CEntityTask_Copy(void *dst, const void *src)
{
    game::simulation::CEntityTask *d = static_cast<game::simulation::CEntityTask *>(dst);
    const game::simulation::CEntityTask *s = static_cast<const game::simulation::CEntityTask *>(src);

    d->vtbl = const_cast<void *>(VTBL_CPersistence);
    d->type = s->type;
    d->entity = s->entity;
    d->dir = s->dir;
    d->duration = s->duration;
    d->frames = s->frames;
    d->trigger = s->trigger;
    d->x = s->x;
    d->y = s->y;
    d->gfxJob = s->gfxJob;
    d->word10 = s->word10;
    d->word12 = s->word12;
    d->visible = s->visible;
    d->forward = s->forward;
    d->vtbl = const_cast<void *>(VTBL_ENTITYTASK);
}
