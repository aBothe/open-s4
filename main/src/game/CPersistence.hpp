/* game/CPersistence.hpp - the base of the persistent objects (RTTI CPersistence, vtable 0x5C2224).
   Its slot 0 is ObjectBase::StampValue (0x40C510, the shared stub), its slot 1 is pure (_purecall, 0x5B037A).
   The layout is the one the constructor 0x488090 writes: the vtable, two bytes from its argument, a map header
   (a guess: the same std::map pattern as CConfigManager's map, the header node at +8 and the size at +0x10) and
   a flag byte at +0xC. The derived class sets its own vtable after this base part (CBuildingSupplyPriority.hpp). */
#ifndef S4R_CPERSISTENCE_HPP
#define S4R_CPERSISTENCE_HPP

#include "msvc6.h"
#include "msvc6_map.h"

namespace game::simulation {

/* The shared nil node of the maps of this base (0x77985C): the first constructed object allocates it; the
   original names it as the list head. Reference count of the nil node (0x779858), incremented under _Lockit. */
#define g_persistenceMapNil      GAME_VAR(msvc6::TreeNode<msvc6::Opaque<0x10>> *, 0x0077985C)
#define g_persistenceMapNilRefs  GAME_VAR(int, 0x00779858)

#define VTBL_CPersistence        ((const void *)0x005C2224)

struct CPersistence {
    const void          *vtable;      /* +0x00: 0x5C2224 (CPersistence); a derived constructor replaces it */
    uint8_t              byte4;       /* +0x04: the low byte of the constructor's argument (CPersistence.cpp) */
    uint8_t              byte5;       /* +0x05: the same byte again (the original reads the argument twice) */
    uint8_t              pad6[2];     /* +0x06 */
    msvc6::TreeNode<msvc6::Opaque<0x10>>     *mapHead;     /* +0x08: header node of the map (guess), stored at 0x48813F */
    uint8_t              byteC;       /* +0x0C: flag, 0 after construction */
    uint8_t              pad0D[3];    /* +0x0D */
    unsigned             mapSize;     /* +0x10: element count of the map (guess), 0 after construction */

    /* 0x488090, the base part of the constructor (up to the derived vtable store); thiscall, two arguments */
    void ConstructBase(uint8_t a, uint8_t b);
};

static_assert(offsetof(CPersistence, vtable) == 0x00, "CPersistence::vtable");
static_assert(offsetof(CPersistence, byte4) == 0x04, "CPersistence::byte4");
static_assert(offsetof(CPersistence, byte5) == 0x05, "CPersistence::byte5");
static_assert(offsetof(CPersistence, mapHead) == 0x08, "CPersistence::mapHead");
static_assert(offsetof(CPersistence, byteC) == 0x0C, "CPersistence::byteC");
static_assert(offsetof(CPersistence, mapSize) == 0x10, "CPersistence::mapSize");

}

#endif
