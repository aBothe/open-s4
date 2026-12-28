/* game/EntityConstants.hpp - the game addresses that the object classes of game/ share (CBuilding, CPile and the
   base helpers of ObjectBase). Each one is named once here; a file keeps only the names it alone uses. */
#ifndef S4R_GAME_ENTITYCONSTANTS_HPP
#define S4R_GAME_ENTITYCONSTANTS_HPP

#include "msvc6.h"
#include "engine/bbsupport/CBBException.hpp"

/* the vtable of the element of an entity's event vector (0x18 bytes each, at +0x38): CEntityEvent */
#define ENTITY_EVENT_VTBL             ((void *)EXE_ADDRESS(0x005C2524))
/* the intermediate vtable of the entity's IAnimatedEntity part (stored by the base load and by the destructors) */
#define ANIMATED_ENTITY_VTBL          ((void *)EXE_ADDRESS(0x005C2530))
/* the exception of an entity save with a bad version (CS4InvalidMapException): its vtable and its throw info */
#define INVALID_MAP_EXCEPTION_VTBL    ((void *)EXE_ADDRESS(0x005C1B88))
/* 0x5B0280 (stdcall, the exception object and the throw info; does not return): _CxxThrowException */
#define CXX_THROW_CALL(object, info)  msvc6::CxxThrowException((object), (info))
/* 0x5AFEF6 (cdecl, one argument: the block; ret 0): operator delete */
#define CALL_OPERATOR_DELETE(block)   msvc6::OperatorDelete((block))
/* the signed hex step table (0x66E70C, 6 entries of 4 bytes: dx, dy, then two bytes unused): index (heading + 3) % 6 */
#define HEX_STEP_TABLE                ((const int8_t *)EXE_ADDRESS(0x0066E70C))

#endif
