/* game/simulation/ObjectIds_FlyingEntity46F3B0.cpp - the twin of FlyingEntityOfId (0x46F3D0): 0x46F3B0 (stdcall, one stack argument:
   the object id; ret 4; ecx not read). It returns the CObjectList entry of the id, or null when the entry is null or its kind byte
   (+0x0A) is not 0x40 (ObjectKind::FlyingEntity). Same body as 0x46F3D0, so the same C++ is used. */
#include "msvc6.h"
#include "game/simulation/ObjectIds.hpp"

/* 0x46F3B0 (stdcall, one stack argument: the id; ret 4) */
void *CC_STDCALL S4R_FlyingEntityOfId_46F3B0(int id)
{
    return game::simulation::FlyingEntityOfId(id);
}
