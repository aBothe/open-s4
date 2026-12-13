/* game/ObjectProperties.hpp - the properties of a registered object (ObjectBase and CWalking start with them).
   The registry (CWalking.cpp: 0x525DA0 Register, 0x525ED0 Unregister, 0x526040 UnregisterIfListed, 0x526010
   Reregister) works on this part of a walker (CWalking) and of any other object in the object table (ObjectBase:
   the settlers and animals register through it). Both classes keep these fields at these offsets; their static_asserts
   pin that (CWalking.hpp, ObjectBase.hpp), so the conversion from either class is a layout fact checked at compile time.
   The fields' meaning is in CWalking.hpp. */
/* SHARED BY TWO TYPES, USED DIFFERENTLY.
   These properties are the first member of ObjectBase (settlers, animals, buildings: the objects of the object table)
   and of CWalking (the walkers). Both classes overlay their own named fields on the same bytes (a union), so the
   registry can take either one. The bytes are the same, the meaning is not:
     +0x04  ObjectBase: serial (int, written by RegisterObject)     CWalking: kind (int)
     +0x0A  ObjectBase: kind (ObjectKind: 0x01 settler, 0x02 vehicle, 0x0A building)
            CWalking: flag (third byte of the job state; list group, influence, registration gate)
     +0x10  ObjectBase: field10                                      CWalking: goal (int, -1 for none)
     +0x14  ObjectBase: field14 (flag bits)                          CWalking: byte14 / goal14
     +0x1C  ObjectBase: field1C (one dword, 0xFFFF = not listed)     CWalking: prevId, nextId (two uint16, the cell list)
     +0x20  ObjectBase: byte20 (high nibble: player)                 CWalking: byte20 / cell20
   The registry (WalkRegistry, CWalking.cpp) reads and links only id, pos, word0C, byte14, byte20, flag and prevId/nextId,
   for every entry of the table. Changing a common offset changes both classes. */
#ifndef S4R_OBJECTPROPERTIES_HPP
#define S4R_OBJECTPROPERTIES_HPP

#include "msvc6.h"
#include "game/MapPosition.hpp"

namespace game {
namespace simulation {

struct ObjectProperties {
    uint8_t  head[8];        /* +0x00: the vtable and the kind dword (not used by the registry) */
    uint16_t id;             /* +0x08: the index in the object table and in the id -> position table */
    uint8_t  flag;           /* +0x0A: the registry lists only flags with a bit of 0xDF set */
    uint8_t  pad0B;
    uint16_t word0C;         /* +0x0C: an index into the influence tables */
    uint8_t  pad0E[6];
    uint8_t  byte14;         /* +0x14: its low nibble decides whether the cell's influence is changed */
    uint8_t  pad15[3];
    MapPosition pos;         /* +0x18: the fine position (x low word, y high word, cells in bits 4..15 of each word; game/MapPosition.hpp) */
    uint16_t prevId;         /* +0x1C: the previous walker of the cell list (0 = head; 0xFFFF with nextId 0 = not listed) */
    uint16_t nextId;         /* +0x1E: the next walker of the cell list (0 = none) */
    uint8_t  byte20;         /* +0x20: its high nibble is the influence group */
};

static_assert(sizeof(ObjectProperties) == 0x24, "ObjectProperties size (the int at +0x18 rounds it up to 4)");
static_assert(offsetof(ObjectProperties, id) == 0x08, "id");
static_assert(offsetof(ObjectProperties, flag) == 0x0A, "flag");
static_assert(offsetof(ObjectProperties, word0C) == 0x0C, "word0C");
static_assert(offsetof(ObjectProperties, byte14) == 0x14, "byte14");
static_assert(offsetof(ObjectProperties, pos) == 0x18, "pos");
static_assert(offsetof(ObjectProperties, prevId) == 0x1C, "prevId");
static_assert(offsetof(ObjectProperties, nextId) == 0x1E, "nextId");
static_assert(offsetof(ObjectProperties, byte20) == 0x20, "byte20");

} /* namespace simulation */

namespace movement {

/* The registry: every function takes the object's properties. The bodies are the original's (see CWalking.cpp). */
struct WalkRegistry {
    static void Register(simulation::ObjectProperties &w, game::MapPosition pos);
    static void Unregister(simulation::ObjectProperties &w, game::MapPosition pos);
    static void UnregisterIfListed(simulation::ObjectProperties &w);
    static void Reregister(simulation::ObjectProperties &w);
};

} /* namespace movement */
} /* namespace game */

#endif
