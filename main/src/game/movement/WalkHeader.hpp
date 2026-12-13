/* game/movement/WalkHeader.hpp - the part of a registered object that the walker registry reads and writes.
   The registry (CWalking.cpp: 0x525DA0 Register, 0x525ED0 Unregister, 0x526040 UnregisterIfListed, 0x526010
   Reregister) works on this part of a walker (CWalking) and of any other object in the object table (ObjectBase:
   the settlers and animals register through it). Both classes keep these fields at these offsets; their static_asserts
   pin that (CWalking.hpp, ObjectBase.hpp), so the conversion from either class is a layout fact checked at compile time.
   The fields' meaning is in CWalking.hpp. */
#ifndef S4R_WALKHEADER_HPP
#define S4R_WALKHEADER_HPP

#include "msvc6.h"

namespace game {
namespace movement {

struct WalkHeader {
    uint8_t  head[8];        /* +0x00: the vtable and the kind dword (not used by the registry) */
    uint16_t id;             /* +0x08: the index in the object table and in the id -> position table */
    uint8_t  flag;           /* +0x0A: the registry lists only flags with a bit of 0xDF set */
    uint8_t  pad0B;
    uint16_t word0C;         /* +0x0C: an index into the influence tables */
    uint8_t  pad0E[6];
    uint8_t  byte14;         /* +0x14: its low nibble decides whether the cell's influence is changed */
    uint8_t  pad15[3];
    int      pos;            /* +0x18: x in bits 4..15, y in bits 20..31 */
    uint16_t prevId;         /* +0x1C: the previous walker of the cell list (0 = head; 0xFFFF with nextId 0 = not listed) */
    uint16_t nextId;         /* +0x1E: the next walker of the cell list (0 = none) */
    uint8_t  byte20;         /* +0x20: its high nibble is the influence group */
};

static_assert(sizeof(WalkHeader) == 0x24, "WalkHeader size (the int at +0x18 rounds it up to 4)");
static_assert(offsetof(WalkHeader, id) == 0x08, "id");
static_assert(offsetof(WalkHeader, flag) == 0x0A, "flag");
static_assert(offsetof(WalkHeader, word0C) == 0x0C, "word0C");
static_assert(offsetof(WalkHeader, byte14) == 0x14, "byte14");
static_assert(offsetof(WalkHeader, pos) == 0x18, "pos");
static_assert(offsetof(WalkHeader, prevId) == 0x1C, "prevId");
static_assert(offsetof(WalkHeader, nextId) == 0x1E, "nextId");
static_assert(offsetof(WalkHeader, byte20) == 0x20, "byte20");

/* The registry: every function takes the object's header. The bodies are the original's (see CWalking.cpp). */
struct WalkRegistry {
    static void Register(WalkHeader &w, int pos);
    static void Unregister(WalkHeader &w, int pos);
    static void UnregisterIfListed(WalkHeader &w);
    static void Reregister(WalkHeader &w);
};

} /* namespace movement */
} /* namespace game */

#endif
