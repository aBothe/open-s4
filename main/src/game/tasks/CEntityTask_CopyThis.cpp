/* game/tasks/CEntityTask_CopyThis.cpp - CEntityTask: the thiscall copy 0x452850 (the copy constructor with this as the destination).
   Same body as the cdecl copy 0x413E30 (S4R_CEntityTask_Copy): the CPersistence vtable (0x5C2224) first, the payload (+4..+0x15),
   then the CEntityTask vtable (0x5C3018), which is the one left in place. Returns this (eax) as the listing does. */
#include "msvc6.h"
#include "game/tasks/CEntityTask.hpp"

/* 0x452850 (thiscall, one stack argument: the source; ret 4; returns this): copy constructor into this */
game::tasks::CEntityTask *CC_THISCALL S4R_CEntityTask_CopyThis(game::tasks::CEntityTask *self, const game::tasks::CEntityTask *src)
{
    S4R_CEntityTask_Copy(self, src);
    S4R_NO_TAIL_JUMP();
    return self;
}
