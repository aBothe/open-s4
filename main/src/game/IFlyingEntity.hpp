/* game/IFlyingEntity.hpp - the flying entity's part of its object (the interface IFlyingEntity, RTTI vtable 0x5CB9BC; a guess
   for the layout of the fields below, named after their use). The object is the one whose kind (+0x0A) is FlyingEntity (see
   FlyingEntityOfId). Only the fields and the method used by the rebuilt code are here. */
#ifndef S4R_IFLYINGENTITY_HPP
#define S4R_IFLYINGENTITY_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

namespace game::simulation {

/* one record of the flying entity's passenger list (12 bytes): the serial and id of the object and its word +0x0C */
struct FlyingPassenger {
    uint32_t serial;   /* +0x00: the object's serial (its +0x04) */
    uint32_t id;       /* +0x04: the object's id; the list search compares it */
    uint32_t kindWord; /* +0x08: the object's word +0x0C, zero-extended */
};
static_assert(sizeof(FlyingPassenger) == 0x0C, "FlyingPassenger is 12 bytes");

class IFlyingEntity {
public:
    char pad00[0x18];                           /* +0x00: the vtable and the object's base part, not read here */
    int pos;                                    /* +0x18: the entity's position, x in the low word and y in the high word (the same
                                                   layout as the objects' pos) */
    char pad1C[0x34];                           /* +0x1C */
    uint16_t flags;                             /* +0x50: flags word; AddPassenger clears 0x02, sets 0x04, and sets 0x08 when the
                                                   three words below are zero */
    int8_t heading;                             /* +0x52: the direction as a signed index (UnloadPassengers: (heading + 3) % 6) */
    char pad53[0x0D];                           /* +0x53 */
    msvc6::Vector<FlyingPassenger> passengers;  /* +0x60: the passenger list (the allocator byte at +0x60, _First at +0x64) */
    char pad70[0x08];                           /* +0x70 */
    uint32_t field78;                           /* +0x78: tested for zero by AddPassenger (named after the test) */
    uint32_t field7C;                           /* +0x7C */
    uint32_t field80;                           /* +0x80 */

    /* 0x470230 (thiscall, one stack argument: the settler's id; ret 4; returns bool): takes the settler on board. The id must be a
       settler (kind 1) that is not yet taken (field14 flag 0x4000000 clear). It is added to the passenger list unless it is listed
       already; then it leaves its walk (0x526040), its cell word is cleared (0x681E08), field14 gets 0x8000, and the flags word
       changes as above. Returns false when the settler is not taken. */
    bool AddPassenger(uint32_t id);

    /* 0x470380 (thiscall, no stack argument; ret 0): every passenger leaves the entity, the last one first. Each gets two tasks
       at the position one step from the entity's position (the step is chosen by heading); the list is then empty, the flags
       word becomes (flags & 0xFFF3) | 0x02, and the words +0x78, +0x7C, +0x80 become 0x3E7, 3, 0x3E7. */
    void UnloadPassengers();
};

static_assert(offsetof(IFlyingEntity, pos) == 0x18, "IFlyingEntity::pos");
static_assert(offsetof(IFlyingEntity, flags) == 0x50, "IFlyingEntity::flags");
static_assert(offsetof(IFlyingEntity, heading) == 0x52, "IFlyingEntity::heading");
static_assert(offsetof(IFlyingEntity, passengers) == 0x60, "IFlyingEntity::passengers");
static_assert(offsetof(IFlyingEntity, field78) == 0x78, "IFlyingEntity::field78");
static_assert(offsetof(IFlyingEntity, field7C) == 0x7C, "IFlyingEntity::field7C");
static_assert(offsetof(IFlyingEntity, field80) == 0x80, "IFlyingEntity::field80");

}

/* the hook entry for 0x470230 (thiscall: the flying entity in ecx; the settler's id is the stack argument; ret 4) */
bool CC_THISCALL S4R_IFlyingEntity_AddPassenger(game::simulation::IFlyingEntity *self, uint32_t id);

/* the hook entry for 0x470380 (thiscall: the flying entity in ecx; no stack argument; ret 0) */
void CC_THISCALL S4R_IFlyingEntity_UnloadPassengers(game::simulation::IFlyingEntity *self);

#endif
