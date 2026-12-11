/* game/CPersistence.hpp - the base of the persistent objects (RTTI CPersistence, vtable 0x5C2224).
   Its slot 0 is ObjectBase::StampValue (0x40C510, the shared stub), its slot 1 is pure (_purecall, 0x5B037A).
   The layout is the one the constructor 0x488090 writes: the vtable, then the std::map of the base (a msvc6::Tree at +4,
   0x10 bytes): its compare and alloc bytes from the constructor's argument (+4, +5), the header node at +8, the multi
   flag at +0xC (0 after construction) and the element count at +0x10. The offsets are the ones the constructor's
   instructions use (0x4880C4, 0x4880C7, 0x48813F, 0x488142 and the flag store at 0x4880CA), and the same Tree layout
   as the other maps (msvc6_map.h). The derived class sets its own vtable after this base part (CBuildingSupplyPriority.hpp). */
#ifndef S4R_CPERSISTENCE_HPP
#define S4R_CPERSISTENCE_HPP

#include "msvc6.h"
#include "msvc6_map.h"

namespace game::simulation {

/* the element type of the maps of this base is not known yet: 0x10 bytes of content (a node is 0x24 bytes) */
typedef msvc6::TreeNode<msvc6::Opaque<0x10>> PersistenceMapNode;

/* The shared nil node of the maps of this base (0x77985C): the first constructed object allocates it; the original names
   it as the list head. Its reference count (0x779858) is incremented under _Lockit. */
struct PersistenceMapNil {
    static PersistenceMapNode *&Node() { return GAME_VAR(PersistenceMapNode *, 0x0077985C); }
    static int &Refs() { return GAME_VAR(int, 0x00779858); }
};

#define VTBL_CPersistence        ((const void *)0x005C2224)

struct CPersistence {
    const void                  *vtable;     /* +0x00: 0x5C2224 (CPersistence); a derived constructor replaces it */
    msvc6::Tree<PersistenceMapNode> map;     /* +0x04: the std::map (0x10 bytes); map.compare = byte4 (+4), map.alloc = byte5 (+5),
                                                map.head at +8 (stored at 0x48813F), map.multi at +0xC (0x4880CA), map.size at +0x10 (0x488142) */

    /* 0x488090, the base part of the constructor (up to the derived vtable store); thiscall, two arguments */
    void ConstructBase(uint8_t a, uint8_t b);
};

static_assert(sizeof(CPersistence) == 0x14, "CPersistence is 0x14 bytes");
static_assert(offsetof(CPersistence, vtable) == 0x00, "CPersistence::vtable");
static_assert(offsetof(CPersistence, map) == 0x04, "CPersistence::map");
static_assert(offsetof(CPersistence, map) + offsetof(msvc6::Tree<PersistenceMapNode>, compare) == 0x04, "map compare (byte4)");
static_assert(offsetof(CPersistence, map) + offsetof(msvc6::Tree<PersistenceMapNode>, alloc) == 0x05, "map alloc (byte5)");
static_assert(offsetof(CPersistence, map) + offsetof(msvc6::Tree<PersistenceMapNode>, head) == 0x08, "map head (mapHead)");
static_assert(offsetof(CPersistence, map) + offsetof(msvc6::Tree<PersistenceMapNode>, multi) == 0x0C, "map multi (byteC)");
static_assert(offsetof(CPersistence, map) + offsetof(msvc6::Tree<PersistenceMapNode>, size) == 0x10, "map size (mapSize)");

}

#endif
