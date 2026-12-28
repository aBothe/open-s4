/* game/roles/buildings/CAnimalRanchRole.hpp - the animal ranch's building role (RTTI CAnimalRanchRole, vtable 0x5C41C0), see
   game/roles/IBuildingRole.hpp for the shared layer. The object is 0x194 bytes (the factory 0x424C25 pushes 0x194 for the new
   and then stores the vptr 0x5C4244 of the base constructor 0x428D10, then 0x5C41C0).
   Rebuilt here: the type id (slot 0), the kind (slot 28), the scalar deleting destructor (slot 2) and its body 0x41D010.
   Rebuilt: the dump (slot 1, 0x41D050) and slot 7 (0x41D0B0, forwards to CWorkUpBuildingRole::SetTableEntry, 0x444030).
   Rebuilt: the state machine (slot 3, 0x41D140, see Slot3).
   Still original (see the .cpp): the slots shared with CWorkUpBuildingRole (5, 10, 11, 13, 14, 17, 18, 19, 22, 23).
   The base slots (4, 8, 9, 12, 15, 16, 20, 21, 24 to 27, 29 to 31) are the IBuildingRole ones. */
#ifndef S4R_CANIMALRANCHROLE_HPP
#define S4R_CANIMALRANCHROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CAnimalRanchRole.cpp */

namespace game {
namespace roles {
namespace buildings {

class CAnimalRanchRole : public game::roles::IBuildingRole {
public:
    static int &GlobalTypeId() { return GAME_VAR(int, EXE_ADDRESS(0x00627ADC)); } /* the role's type id (slot 0) */
    /* 0x41CFE0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x627ADC) */
    int TypeId();

    /* 0x41CFD0 (thiscall, no arguments; ret 0): virtual slot 28, the ranch's kind number (3). The name is a guess from the
       slot's use: nothing in the rebuilt code reads it */
    int Kind();

    /* 0x41D050 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (0x443F40, the original
       CWorkUpBuildingRole dump, called by address), then " 1 " and " flag190 " (the byte at +0x190 as an int). */
    void Dump(msvc6::OStream &stream);
    /* 0x41CE30 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
       the base load; the unwind action is CWorkUpBuildingRole::DestroyBody (0x41CF40). The base is the work-up role's stream
       constructor 0x443DF0 (CWorkUpBuildingRole::ConstructForLoad); then the vtable 0x5C41C0, the version (must be 1) and flag190 (read as a
       short, the low byte kept). */
    CAnimalRanchRole *ConstructForLoad(msvc6::IStream &stream);

    /* 0x41CFF0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Runs Destruct;
       with bit 0 of the flags the block is freed (0x5AFEF6, cdecl). Returns the object. */
    CAnimalRanchRole *ScalarDeleting(unsigned flags);

    /* 0x41D010 (thiscall, no arguments; ret 0): the destructor body. Frees the buffer at +0x184, clears +0x184 to +0x18C and
       stores the vptr of IBuildingRole (0x5C4244). */
    void Destruct();

    /* 0x41D0B0 (thiscall, one argument: the object; ret 4): virtual slot 7. Forwards the object to CWorkUpBuildingRole::SetTableEntry
       (0x444030) with this still in ecx; that member sets +0x178 (the IBuildingRole part both classes share) from the object. */
    void SetTableEntry(game::simulation::ObjectBase *object);

    /* 0x41D140 (thiscall, one argument: the object; ret 4): virtual slot 3, the logic step of the ranch (the state machine by
       the state byte +4). See the .cpp for the branches. */
    void Slot3(game::simulation::ObjectBase *obj);

    /* 0x41D0C0 (thiscall, one argument: the object; ret 4): virtual slot 6, the start of the ranch's job for the object. Calls
       the original work-up slot 6 (0x444070) on this, sets flag190 to 1, the sound entry 0 (active, mode 0), the first job from
       the GFX helper (0x586090) and the object's cell flags (0x420290 gives the cell). */
    void Slot6(game::simulation::ObjectBase *object);

    /* the fields after the base (IBuildingRole ends at 0x178) */
    char     pad178[0x180 - 0x178];
    uint8_t  mode;              /* +0x180: the byte argument of the factory (its +0x13 byte); the constructor stores it */
    uint8_t  pad181[3];
    void    *buffer;            /* +0x184: a buffer of the ranch, freed by the destructor body */
    int      field188;          /* +0x188: cleared by the destructor body (not read by the rebuilt code) */
    int      field18C;          /* +0x18C: cleared by the destructor body (not read by the rebuilt code) */
    uint8_t  flag190;           /* +0x190: set to 1 by slot 6 (0x41D0C0), printed by the dump; not read by the rebuilt code */
    uint8_t  pad191[3];
};

static_assert(offsetof(CAnimalRanchRole, mode) == 0x180, "mode");
static_assert(offsetof(CAnimalRanchRole, buffer) == 0x184, "buffer");
static_assert(offsetof(CAnimalRanchRole, field188) == 0x188, "field188");
static_assert(offsetof(CAnimalRanchRole, field18C) == 0x18C, "field18C");
static_assert(offsetof(CAnimalRanchRole, flag190) == 0x190, "flag190");
static_assert(sizeof(CAnimalRanchRole) == 0x194, "the ranch object is 0x194 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CAnimalRanchRole_TypeId(game::roles::buildings::CAnimalRanchRole *self);
int CC_THISCALL S4R_CAnimalRanchRole_Kind(game::roles::buildings::CAnimalRanchRole *self);
game::roles::buildings::CAnimalRanchRole *CC_THISCALL S4R_CAnimalRanchRole_ConstructForLoad(game::roles::buildings::CAnimalRanchRole *self, void *stream); /* 0x41CE30 (thiscall, ret 4) */
void CC_THISCALL S4R_CAnimalRanchRole_Dump(game::roles::buildings::CAnimalRanchRole *self, void *stream);
game::roles::buildings::CAnimalRanchRole *CC_THISCALL S4R_CAnimalRanchRole_ScalarDeleting(game::roles::buildings::CAnimalRanchRole *self, unsigned flags);
void CC_THISCALL S4R_CAnimalRanchRole_Destruct(game::roles::buildings::CAnimalRanchRole *self);
void CC_THISCALL S4R_CAnimalRanchRole_SetTableEntry(game::roles::buildings::CAnimalRanchRole *self, game::simulation::ObjectBase *object);
void CC_THISCALL S4R_CAnimalRanchRole_Slot6(game::roles::buildings::CAnimalRanchRole *self, game::simulation::ObjectBase *object);
void CC_THISCALL S4R_CAnimalRanchRole_Slot3(game::roles::buildings::CAnimalRanchRole *self, game::simulation::ObjectBase *obj); /* 0x41D140 */

#endif
