/* game/ai/CAIEntityInfoTower.hpp - CAIEntityInfoTower (RTTI, vtable 0x5F61F4): the AI entity info of a tower, derived from
   CAIEntityInfoEx (CAIEntityInfoEx.hpp). Its vtable has one virtual function, slot 0: the scalar deleting destructor
   (0x507FD0, ret 4), which runs the base body (0x507FF0) and frees the object when bit 0 of its argument is set. The
   dword after slot 0 (0x5F61F8) is the RTTI object locator of CAIEntityInfoEx (0x60AB70), not a slot.

   Creation: CAIEntityInfoTower::Create (0x507F50, cdecl, one argument) is called only by the holder's setter 0x507F10: the
   holder is the AI info slot of a game object (the object at ObjectBase +0x10; its +0x14 keeps the current info). The setter
   asks for kind 0 (a tower info) when the kind of the current info (the byte at +4) differs; Create returns NULL for any
   other kind. The holder's destructor (0x507EE0, called when the object is destroyed) and the setter free the info through
   slot 0 with flag 1. The setter is called from 0x508560 (AttachToId, through the lookup 0x508400) and from 0x510800. The
   caller of 0x508560 at 0x506FE5 is the squad body (CAIAgentSquads, 0x506E10). Only kind 0 is created by the code that is seen.

   The object is 0x14 bytes: the vtable (+0), the kind byte (+4), and three dwords (+8, +0xC, +0x10) that the constructor
   clears; their use is not known and they are not named after one. Namespace game::ai. */
#ifndef S4R_CAIENTITYINFOTOWER_HPP
#define S4R_CAIENTITYINFOTOWER_HPP

#include "msvc6.h"
#include "game/ai/entities/CAIEntityInfoEx.hpp"

namespace game::ai::entities {

#define VTBL_CAIEntityInfoTower  ((const void *)0x005F61F4)

class CAIEntityInfoTower : public CAIEntityInfoEx {
public:
    uint8_t  kind;          /* +0x04: the kind the holder's setter compares (0 for a tower info); cleared by the constructor */
    uint8_t  pad05[3];      /* +0x05: alignment */
    uint32_t field08;       /* +0x08: cleared by the constructor; use not known */
    uint32_t field0C;       /* +0x0C: cleared by the constructor; use not known */
    uint32_t field10;       /* +0x10: cleared by the constructor; use not known */

    /* 0x507FB0 (thiscall, no arguments; returns this in eax; ret 0): the constructor. Stores the vtable and clears the fields. */
    CAIEntityInfoTower *Construct();

    /* 0x507FD0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor; returns this. */
    CAIEntityInfoTower *ScalarDtor(uint32_t flags);

    /* 0x508560 (cdecl, one argument: the id, ret 0): attaches a holder record to the id (0x508400 with flag 1); when there is one,
       the holder setter 0x507F10 with kind 0 gives it the tower info and returns the info (the current one or the new one). NULL when
       the object already has a holder or the record cannot be made. The caller reads the +0x10 dword of the result: the original
       code's comment called 0x508560 an object lookup, which is wrong. The record is not named here (see AttachRecord in
       docs/remaining-ai-economy.md). */
    static CAIEntityInfoTower *AttachToId(uint32_t id);

    /* 0x507F50 (cdecl, one argument, ret 0): a new tower info for infoKind 0 (0x14 bytes from game_new, constructed), NULL
       for any other kind or when the allocation fails. The original's C++ exception frame is not reproduced. */
    static CAIEntityInfoTower *Create(uint32_t infoKind);
};

} /* namespace game::ai::entities */

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(game::ai::entities::CAIEntityInfoTower) == 0x14, "CAIEntityInfoTower is 0x14 bytes");
static_assert(offsetof(game::ai::entities::CAIEntityInfoTower, kind) == 0x04, "CAIEntityInfoTower::kind");
static_assert(offsetof(game::ai::entities::CAIEntityInfoTower, field08) == 0x08, "CAIEntityInfoTower::field08");
static_assert(offsetof(game::ai::entities::CAIEntityInfoTower, field0C) == 0x0C, "CAIEntityInfoTower::field0C");
static_assert(offsetof(game::ai::entities::CAIEntityInfoTower, field10) == 0x10, "CAIEntityInfoTower::field10");
#pragma clang diagnostic pop

/* hook entry points (CAIEntityInfoTower.cpp) */
game::ai::entities::CAIEntityInfoTower *CC_CDECL S4R_CAIEntityInfoTower_AttachToId(uint32_t id);                              /* 0x508560 (ret 0) */
game::ai::entities::CAIEntityInfoTower *CC_CDECL S4R_CAIEntityInfoTower_Create(uint32_t infoKind);                             /* 0x507F50 (ret 0) */
game::ai::entities::CAIEntityInfoTower *CC_THISCALL S4R_CAIEntityInfoTower_Construct(game::ai::entities::CAIEntityInfoTower *self);     /* 0x507FB0 (ret 0) */
game::ai::entities::CAIEntityInfoTower *CC_THISCALL S4R_CAIEntityInfoTower_ScalarDtor(game::ai::entities::CAIEntityInfoTower *self, uint32_t flags); /* 0x507FD0 (slot 0, ret 4) */

#endif
