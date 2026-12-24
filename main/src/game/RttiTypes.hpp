/* game/RttiTypes.hpp - the RTTI type descriptors of S4_Main.exe that the rebuild passes to the runtime cast (__RTDynamicCast,
   0x5B03B0). The names are guesses from the classes the comments of the callers name; the owners of most descriptors are not
   classes of the rebuild yet, so they are declared here together. The descriptor's address is written once, in its accessor. */
#ifndef S4R_GAME_RTTITYPES_HPP
#define S4R_GAME_RTTITYPES_HPP

#include "msvc6.h"

namespace game {

struct RttiTypes {
    /* 0x626AD8: IEntity (the source of the entity casts) */
    static const void *IEntity() { return reinterpret_cast<const void *>(0x00626AD8u); }
    /* 0x626D00: IMovingEntity */
    static const void *IMovingEntity() { return reinterpret_cast<const void *>(0x00626D00u); }
    /* 0x626890: CPersistence (the base type of the persistence readers) */
    static const void *CPersistence() { return reinterpret_cast<const void *>(0x00626890u); }
    /* 0x62BE80: the info exchange base (guess from CGroupMgr: kTdCInfoExchange) */
    static const void *InfoExchange() { return reinterpret_cast<const void *>(0x0062BE80u); }
    /* 0x62C198: CVehicle */
    static const void *CVehicle() { return reinterpret_cast<const void *>(0x0062C198u); }
    /* 0x627AE0: the role class of the net input processor and the builder's manager source (guess, not named) */
    static const void *RoleSource() { return reinterpret_cast<const void *>(0x00627AE0u); }
    /* 0x628898, 0x628900, 0x628928: the role targets of the casts (guess, not named; see the callers) */
    static const void *RoleTarget898() { return reinterpret_cast<const void *>(0x00628898u); }
    static const void *RoleTarget900() { return reinterpret_cast<const void *>(0x00628900u); }
    static const void *RoleTarget928() { return reinterpret_cast<const void *>(0x00628928u); }
};

} /* namespace game */

#endif
