/* game/roles/buildings/CMilitaryBuildingRole.hpp - the military building role (RTTI CMilitaryBuildingRole, vtable 0x5C4B9C).
   The object is 0x1B8 bytes (the factory at 0x424E52 pushes 0x1B8; the base constructor 0x428D10 is the one of IBuildingRole, the
   fields from +0x198 are set by the constructor's argument, see the fields). The base part ends at 0x178.
   Only the small slots are rebuilt here: the destructor (slot 2) with its body (0x4253B0), the type and kind (slots 0 and 28) and
   the table entry setter (slot 7) and the dump (slot 1, 0x431F90). Still original: slots 5 (0x432CA0) and 6 (0x432270).
   Slot 4 (0x432F40, the base step override) is rebuilt here too, shared with CCastleRole.
   Slots 3, 10, 11, 13, 14, 17, 19, 20, 22, 23, 25, 29 and 31 are shared with CCastleRole (not rebuilt). */
#ifndef S4R_CMILITARYBUILDINGROLE_HPP
#define S4R_CMILITARYBUILDINGROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CMilitaryBuildingRole.cpp */

namespace game {
namespace roles {
namespace buildings {

class CMilitaryBuildingRole : public IBuildingRole {
public:
    /* 0x425390 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor: runs ReleaseBuffers and,
       with bit 0 of the flags, frees the block (0x5AFEF6, cdecl). Returns the object. */
    CMilitaryBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x4253B0 (thiscall, no arguments; ret 0): the body of the destructor. Frees the buffers at +0x1AC and +0x19C, clears their
       fields and sets the vptr back to IBuildingRole (0x5C4244). */
    void ReleaseBuffers();

    /* 0x425380 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x6291E4) */
    int TypeId();

    /* 0x425370 (thiscall, no arguments; ret 0): virtual slot 28, the military building's kind number (0xA) */
    int Kind();

    /* 0x431F90 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (IBuildingRole::Dump, 0x429070),
       then " 3 ", the bytes +0x17C to +0x181, the words +0x182 and +0x184, the dword +0x188 (unsigned), the bool byte +0x190, the
       ints +0x194 and +0x18C, and two vectors of 16-bit values: begin +0x19C with end +0x1A0, and begin +0x1AC with end +0x1B0.
       Each vector prints its count (unsigned, (end - begin) / 2; 0 for a null begin) and then its values. */
    void Dump(msvc6::OStream &stream);

    /* 0x432230 (thiscall, one argument: the object; ret 4): virtual slot 7, sets the table entry of the object's type
       (see TypeEntryOf in the .cpp) */
    void SetEntry(game::simulation::ObjectBase *obj);

    /* 0x432F40 (thiscall, one argument: the building; ret 4): virtual slot 4, shared with CCastleRole (the slot's base is
       IBuildingRole::BaseStep, 0x429E00, called here as a member). Calls the base step, then when ticks (+0x0A) is not 0 and
       field190 (+0x190) is set, cycle (+0x167) becomes (cycle + 1) % field194 (+0x194), signed, stored as its low byte.
       A zero field194 divides by zero, as the original does. The +0x190 and +0x194 names are this class's; CCastleRole's
       layout at those offsets is not checked. */
    void BaseStep(game::simulation::CBuilding *building);

    /* 0x425340 (thiscall, one argument, ret 4): virtual slot 13, shared with CCastleRole. Returns 0; the argument is not read.
       The name is a guess from the slot. */
    int32_t Slot13(int32_t unused);

    /* 0x425350 (thiscall, one argument, ret 4): virtual slot 14, shared with CCastleRole. Returns 0; the argument is not read.
       The name is a guess from the slot. */
    int32_t Slot14(int32_t unused);

    /* 0x425360 (thiscall, one argument, ret 4): virtual slot 17, shared with CCastleRole. Does nothing; the argument is not read.
       The name is a guess from the slot. */
    void Slot17(int32_t unused);

    /* 0x433271 (thiscall, one argument, unused; ret 4): returns the byte at +0x180 (field180), zero-extended. The argument is not
       read. The name is a guess. */
    uint8_t ReturnField180(int32_t unused);

    /* 0x433120 (thiscall, one argument: the count; ret 4): virtual slot 27. Returns the count clamped by 0x4297D0 (0 when it is not
       positive). For a positive count, when the object of ownerId is of kind 8 and the flag 0x4000000 of its field14 is clear, and
       the byte at +0x21 is above the count, 0x432AE0 is called with the difference and the flag 0. The name is a guess. */
    int32_t Slot27(int32_t size);

    /* the fields after the IBuildingRole part (its size is 0x178) */
    void    *typeEntry;      /* +0x178: the building type table entry of the object (set by SetEntry; 0x350 bytes each) */
    uint8_t  count;          /* +0x17C: a counter of the building (its meaning is not known; the dump prints it) */
    uint8_t   field17D;      /* +0x17D: a byte, printed by the dump */
    uint8_t   field17E;      /* +0x17E: a byte, printed by the dump */
    uint8_t   field17F;      /* +0x17F: a byte, printed by the dump */
    uint8_t   field180;      /* +0x180: a byte, printed by the dump */
    uint8_t   field181;      /* +0x181: a byte, printed by the dump */
    uint16_t  field182;      /* +0x182: a word, printed by the dump */
    uint16_t  field184;      /* +0x184: a word, printed by the dump */
    char      pad186[2];
    int32_t   field188;      /* +0x188: printed by the dump (unsigned) */
    int32_t   field18C;      /* +0x18C: printed by the dump */
    uint8_t   field190;      /* +0x190: a byte, printed by the dump as a bool */
    char      pad191[3];
    int32_t   field194;      /* +0x194: printed by the dump */
    uint8_t  ctorFlag;       /* +0x198: the constructor's argument (the flag byte at [ebp+0x13]); the meaning is not known */
    char     pad199[0x19C - 0x199];
    void    *buffer19C;      /* +0x19C: a buffer of the building, freed by ReleaseBuffers (the name is from its use) */
    int32_t  field1A0;       /* +0x1A0: cleared by ReleaseBuffers */
    int32_t  field1A4;       /* +0x1A4: cleared by ReleaseBuffers */
    uint8_t  ctorFlag2;      /* +0x1A8: the constructor's argument again (the same byte as +0x198) */
    char     pad1A9[0x1AC - 0x1A9];
    uint16_t *idsBegin;      /* +0x1AC: the vector of object ids (the garrison, by RangeTally's use), begin; freed first by
                                ReleaseBuffers */
    uint16_t *idsEnd;        /* +0x1B0: end */
    uint16_t *idsCap;        /* +0x1B4: capacity */
};

/* the class adds fields to IBuildingRole, so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CMilitaryBuildingRole, typeEntry) == 0x178, "typeEntry");
static_assert(offsetof(CMilitaryBuildingRole, count) == 0x17C, "count");
static_assert(offsetof(CMilitaryBuildingRole, field17D) == 0x17D, "field17D");
static_assert(offsetof(CMilitaryBuildingRole, field181) == 0x181, "field181");
static_assert(offsetof(CMilitaryBuildingRole, field182) == 0x182, "field182");
static_assert(offsetof(CMilitaryBuildingRole, field184) == 0x184, "field184");
static_assert(offsetof(CMilitaryBuildingRole, field188) == 0x188, "field188");
static_assert(offsetof(CMilitaryBuildingRole, field18C) == 0x18C, "field18C");
static_assert(offsetof(CMilitaryBuildingRole, field190) == 0x190, "field190");
static_assert(offsetof(CMilitaryBuildingRole, field194) == 0x194, "field194");
static_assert(offsetof(CMilitaryBuildingRole, ctorFlag) == 0x198, "ctorFlag");
static_assert(offsetof(CMilitaryBuildingRole, buffer19C) == 0x19C, "buffer19C");
static_assert(offsetof(CMilitaryBuildingRole, field1A0) == 0x1A0, "field1A0");
static_assert(offsetof(CMilitaryBuildingRole, field1A4) == 0x1A4, "field1A4");
static_assert(offsetof(CMilitaryBuildingRole, ctorFlag2) == 0x1A8, "ctorFlag2");
static_assert(offsetof(CMilitaryBuildingRole, idsBegin) == 0x1AC, "idsBegin");
static_assert(offsetof(CMilitaryBuildingRole, idsEnd) == 0x1B0, "idsEnd");
static_assert(offsetof(CMilitaryBuildingRole, idsCap) == 0x1B4, "idsCap");
#pragma clang diagnostic pop
static_assert(sizeof(CMilitaryBuildingRole) == 0x1B8, "the military object is 0x1B8 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
game::roles::buildings::CMilitaryBuildingRole *CC_THISCALL S4R_CMilitaryBuildingRole_ScalarDeleting(game::roles::buildings::CMilitaryBuildingRole *self, unsigned flags);
void CC_THISCALL S4R_CMilitaryBuildingRole_ReleaseBuffers(game::roles::buildings::CMilitaryBuildingRole *self);
int CC_THISCALL S4R_CMilitaryBuildingRole_TypeId(game::roles::buildings::CMilitaryBuildingRole *self);
int CC_THISCALL S4R_CMilitaryBuildingRole_Kind(game::roles::buildings::CMilitaryBuildingRole *self);
void CC_THISCALL S4R_CMilitaryBuildingRole_Dump(game::roles::buildings::CMilitaryBuildingRole *self, void *stream);
void CC_THISCALL S4R_CMilitaryBuildingRole_SetEntry(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CMilitaryBuildingRole_BaseStep(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::CBuilding *building);
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot13(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused);
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot14(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused);
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_Slot27(game::roles::buildings::CMilitaryBuildingRole *self, int32_t size); /* 0x433120 */
void CC_THISCALL S4R_CMilitaryBuildingRole_Slot17(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused);
int32_t CC_THISCALL S4R_CMilitaryBuildingRole_ReturnField180(game::roles::buildings::CMilitaryBuildingRole *self, int32_t unused); /* 0x433271 */

#endif
