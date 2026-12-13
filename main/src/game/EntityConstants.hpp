/* game/EntityConstants.hpp - the game addresses that the object classes of game/ share (CBuilding, CPile and the
   base helpers of ObjectBase). Each one is named once here; a file keeps only the names it alone uses. */
#ifndef S4R_GAME_ENTITYCONSTANTS_HPP
#define S4R_GAME_ENTITYCONSTANTS_HPP

#include "msvc6.h"

/* the vtable of the element of an entity's event vector (0x18 bytes each, at +0x38): CEntityEvent */
#define ENTITY_EVENT_VTBL             ((void *)0x005C2524)
/* the intermediate vtable of the entity's IAnimatedEntity part (stored by the base load and by the destructors) */
#define ANIMATED_ENTITY_VTBL          ((void *)0x005C2530)
/* the exception of an entity save with a bad version (CS4InvalidMapException): its vtable and its throw info */
#define INVALID_MAP_EXCEPTION_VTBL    ((void *)0x005C1B88)
#define INVALID_MAP_EXCEPTION_INFO    ((const void *)0x0060C650)
/* 0x5B0280 (stdcall, the exception object and the throw info; does not return): _CxxThrowException */
#define CXX_THROW_CALL(object, info)  ((void (CC_STDCALL *)(void *, const void *))0x005B0280)((object), (info))
/* 0x5AFEF6 (cdecl, one argument: the block; ret 0): operator delete */
#define CALL_OPERATOR_DELETE(block)   ((void (CC_CDECL *)(void *))0x005AFEF6)((block))
/* the signed hex step table (0x66E70C, 6 entries of 4 bytes: dx, dy, then two bytes unused): index (heading + 3) % 6 */
#define HEX_STEP_TABLE                ((const int8_t *)0x0066E70C)
/* 0x4709C0 (thiscall, one argument: the stream; ret 4): the base load of an entity (the IAnimatedEntity part) */
#define CALL_BASE_LOAD(self, stream)  ((void (CC_THISCALL *)(void *, void *))0x004709C0)((self), (stream))

#endif
