/* game/roles/settlers/SettlerConstants.hpp - the original functions of the settler base classes and the shared helpers,
   called by address from the settler roles (one macro each; the arguments are those of the original, the stack cleanup
   is the original's). The role classes call them with `this` of the role as the first argument where the original takes
   the object. Rebuilt functions are called directly (not here). */
#ifndef S4R_ROLES_SETTLERS_SETTLERCONSTANTS_HPP
#define S4R_ROLES_SETTLERS_SETTLERCONSTANTS_HPP

#include "msvc6.h"
#include "game/ObjectBase.hpp"

/* the settler's queue fields (the offsets are of the settler object): +0x58 the queue struct of the role (its +4 is the list sentinel), +0x5C the current node of the queue */
#define SETTLER_QUEUE_REF      0x58
#define SETTLER_QUEUE_NODE     0x5C

/* 0x4586C0 (thiscall, no arguments besides this; ret 0): the ISettlerRole constructor (the base part) */
#define ORIG_4586C0(s)                ((void (CC_THISCALL *)(void *))0x004586C0)(s)
/* 0x454010 (thiscall, the settler; ret 0): the settler's call (the per-role notes: "settler") */
#define ORIG_454010(s)                ((void (CC_THISCALL *)(void *))0x00454010)(s)
/* 0x452F40 (thiscall, the settler; ret 4): the walk check, returns the result as a byte */
#define ORIG_452F40(s, o)             ((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x00452F40)(s, o)
/* 0x459020 (thiscall, the settler, its target object and a value; ret 8): the base pre-step of the logic */
#define ORIG_459020(s, o, v)          ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))0x00459020)(s, o, v)
/* 0x459000 (thiscall, the settler, its target object, x, y and a flag; ret 0x10): the base step that sets the position
   (pos = (y << 16) + x) */
#define ORIG_459000(s, o, x, y, f)    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int, int, int))0x00459000)(s, o, x, y, f)
/* 0x459470 (thiscall, the settler, its object and a value; ret 8): the base release of the role, returns a byte */
#define ORIG_459470(s, o, v)          ((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))0x00459470)(s, o, v)
/* 0x479FD0 (thiscall, the settler, pos and a flag; ret 8): the settler's walk to a position */
#define ORIG_479FD0(s, a, b)          ((void (CC_THISCALL *)(void *, int, int))0x00479FD0)(s, a, b)
/* 0x41B6F0 (thiscall, ecx = the object o, then x, y, mark and a flag; ret 0x10): the cell marker of a hunter or thief */
#define ORIG_41B6F0(o, x, y, v, f)    ((void (CC_THISCALL *)(void *, int, int, int, int))0x0041B6F0)(o, x, y, v, f)

#endif
