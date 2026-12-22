/* game/roles/settlers/CGeologistRole.hpp - the geologist's settler role (RTTI CGeologistRole, vtable 0x5C7424), see s4.h.
   The object is 0x54 bytes (the factory at 0x456081 pushes 0x54): the 0x30 bytes of ISettlerRole, then the fields below.
   The flag word at +0x2C (not named by ISettlerRole) is read and set by the flag functions (slots 23 to 26).
   Only part of the role is rebuilt: the list at +0x34 (the constructor and the stream constructor Load are rebuilt; the
   destructor body 0x44C980 and the save 0x44CBD0 are original), the queue reset (slot 3) and the release step (slot 9) are rebuilt,
   and the state machines (slots 7, 10, 14, 17) are still the original code.
   The layout of the list and the counters is from the constructor and the save: see the notes in the .cpp. */
#ifndef S4R_CGEOLOGISTROLE_HPP
#define S4R_CGEOLOGISTROLE_HPP

#include "msvc6.h"
#include "game/roles/SettlerRoleId.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/tasks/EntityTaskList.hpp"

/* CGeologistRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CGeologistRole : public ISelectableSettlerRole {
public:
    /* 0x44C8D0 (thiscall, no arguments; ret 0; returns this): the constructor. ISelectableSettlerRole::Construct (0x452C70),
       the byte +0x30 from the frame (BUGS.md row 138; stored as 0 here), the list sentinel of 0x20 bytes at +0x34, the
       dword +0x38 = 0, the vtable 0x5C7424. */
    CGeologistRole *Construct();

    /* 0x44CA90 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load).
       ISelectableSettlerRole::Load (0x452CC0) first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the list
       sentinel, the vtable 0x5C7424, the version 1 check (settler exception), the entries via ReadEntityObject and
       EntityTaskList::PushBack, byteC, and the ints +0x3C to +0x4C (not +0x50, which only BeginWalk sets). */
    CGeologistRole &Load(msvc6::IStream &stream);

    /* 0x44C950 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x629B9C) */
    int TypeId();

    /* 0x44C940 (thiscall, no arguments; ret 0): virtual slot 18, the geologist's kind number (0xC) */
    game::roles::SettlerRoleId Kind();

    /* 0x44CDC0 (thiscall, one argument: the settler; ret 4): virtual slot 11, the start of a walk: the settler's id goes to
       the word at +0x12, the position (+0x18) and the fields +0x3C to +0x4C are cleared, the settler's flags get 0x32000
       and the walk's cleanup (0x526010) runs on the settler; field +0x50 becomes 0xC1 */
    void BeginWalk(game::simulation::ObjectBase *settler);

    /* 0x44CE10 (thiscall, one argument: the settler; ret 4; returns the walk): virtual slot 5, a walk of type 0 for the
       settler's kind (byte +0x20 >> 4), started with (-1, 0) through the walk's virtual slot 2 */
    game::movement::CWalking *CreateWalk(game::simulation::ObjectBase *settler);

    /* 0x44CD50 (virtual slot 3; thiscall, one argument: the settler; ret 4): the queue reset. The settler's walk registration
       (0x526010, cdecl), then, when this role's queue has entries, the settler's mark word +0x48 = 0xFFFF and its queue ref +0x58
       = &queue; the settler's cursor +0x5C becomes the first node (or 0 when the queue ref is 0), moved on by byteC nodes, and
       byteC ends at 0. Field +0x50 becomes 0xC1. */
    void ResetQueue(game::simulation::ObjectBase *settler);

    /* 0x44D1B0 (virtual slot 9; thiscall, one argument: the settler; ret 4): the step after a release. The settler's cursor (+0x5C)
       moves to the next node; at the sentinel it goes to the first node when the queue ref (+0x58) is set, else 0. Then the
       logic step (virtual slot 10, 0x44CF40, not rebuilt) runs with the settler. */
    void ReleaseStep(game::simulation::ObjectBase *settler);

    /* 0x452D90 (thiscall, no arguments; ret 0): virtual slot 23, the flag word at +0x2C */
    uint32_t Flags();

    /* 0x452DA0 (thiscall, one argument: the value; ret 4): virtual slot 24, the flag word at +0x2C = value (16 bits) */
    uint32_t SetFlags(uint32_t value);

    /* 0x452DB0 (thiscall, one argument: the bits; ret 4): virtual slot 25, the flag word |= bits; returns the word */
    uint32_t AddFlags(uint32_t bits);

    /* 0x452DD0 (thiscall, one argument: the bits; ret 4): virtual slot 26, the flag word &= ~bits; returns the word */
    uint32_t ClearFlags(uint32_t bits);

    /* the word at +0x2C (the walk's byte2C and byte2D together) */
    uint16_t &Word2C();

    /* 0x44C960 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Its body
       0x44C980 is still the original (EH frame, called by address); the object is freed only when bit 0 of the flags is set. */
    CGeologistRole *ScalarDeleting(unsigned flags);

    /* the fields after the settler role's 0x30 bytes (constructor 0x44C8D0, the save 0x44CBD0) */
    game::tasks::EntityTaskList queue; /* +0x30: the role's task list */
    int      field3C;       /* +0x3C: cleared by BeginWalk, written by the walk (original) */
    int      field40;       /* +0x40: cleared by BeginWalk */
    int      field44;       /* +0x44: cleared by BeginWalk */
    int      field48;       /* +0x48: cleared by BeginWalk */
    int      field4C;       /* +0x4C: cleared by BeginWalk */
    int      field50;       /* +0x50: set to 0xC1 by BeginWalk (the state of the walk: meaning not known) */
};

/* the class adds fields to ISettlerRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CGeologistRole, queue) == 0x30, "queue");
static_assert(offsetof(CGeologistRole, field3C) == 0x3C, "field3C");
static_assert(offsetof(CGeologistRole, field40) == 0x40, "field40");
static_assert(offsetof(CGeologistRole, field44) == 0x44, "field44");
static_assert(offsetof(CGeologistRole, field48) == 0x48, "field48");
static_assert(offsetof(CGeologistRole, field4C) == 0x4C, "field4C");
static_assert(offsetof(CGeologistRole, field50) == 0x50, "field50");
#pragma clang diagnostic pop
static_assert(sizeof(CGeologistRole) == 0x54, "the geologist object is 0x54 bytes");

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CGeologistRole *CC_THISCALL S4R_CGeologistRole_Construct(game::roles::settlers::CGeologistRole *self);
void *CC_THISCALL S4R_CGeologistRole_Load(game::roles::settlers::CGeologistRole *self, void *stream);
int CC_THISCALL S4R_CGeologistRole_TypeId(game::roles::settlers::CGeologistRole *self);
int CC_THISCALL S4R_CGeologistRole_Kind(game::roles::settlers::CGeologistRole *self);
void CC_THISCALL S4R_CGeologistRole_BeginWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler);
game::movement::CWalking *CC_THISCALL S4R_CGeologistRole_CreateWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler);
uint32_t CC_THISCALL S4R_CGeologistRole_Flags(game::roles::settlers::CGeologistRole *self);
uint32_t CC_THISCALL S4R_CGeologistRole_SetFlags(game::roles::settlers::CGeologistRole *self, uint32_t value);
uint32_t CC_THISCALL S4R_CGeologistRole_AddFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits);
uint32_t CC_THISCALL S4R_CGeologistRole_ClearFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits);
game::roles::settlers::CGeologistRole *CC_THISCALL S4R_CGeologistRole_ScalarDeleting(game::roles::settlers::CGeologistRole *self, unsigned flags); /* 0x44C960 */
void CC_THISCALL S4R_CGeologistRole_ResetQueue(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler); /* 0x44CD50, ret 4 */
void CC_THISCALL S4R_CGeologistRole_ReleaseStep(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler); /* 0x44D1B0, ret 4 */

#endif
