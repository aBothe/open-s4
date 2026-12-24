/* game/roles/buildings/CCastleRole.hpp - the castle building role (RTTI CCastleRole, vtable 0x5C4A94).
   The object is 0x1C0 bytes (the factory at 0x424FB9 pushes 0x1C0). Its fields from +0x178 match the military role's (the
   constructor stores the same bytes), plus the eight bytes at +0x1B9 to +0x1BF that only the castle has.
   The base part ends at 0x178. The class derives from IBuildingRole by the brief; its slots 6 and 27 call the military role's
   own slots (0x432270, 0x433120), which suggests CMilitaryBuildingRole as its base (see the report).
   Only the small slots are rebuilt here: the destructor (slot 2) with its body (0x425890), the type and kind (slots 0 and 28), the
   table entry setter (slot 7), and the two overrides that forward to the military slots (6 and 27). Also rebuilt: the dump (slot 1, 0x42D9B0), which forwards to the military dump
   (0x431F90), and the drawing (slot 5, 0x42DA30). Slots shared with CMilitaryBuildingRole are rebuilt there (see its header). */
#ifndef S4R_CCASTLEROLE_HPP
#define S4R_CCASTLEROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

/* CCastleRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CCastleRole : public IBuildingRole {
public:
    static int &GlobalTypeId() { return GAME_VAR(int, 0x00628A1C); } /* the role's type id (slot 0) */
    /* 0x0072C290: the job block of the castle's image (a global, holds 0xAD during StepAndDraw; not the role's jobs). Named after
       its use: the name is a guess */
    static uint32_t &ImageJobBlock() { return GAME_VAR(uint32_t, 0x0072C290); }
    /* 0x42D9B0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The castle shares the military dump: it
       calls CMilitaryBuildingRole::Dump (0x431F90) with the same arguments. */
    void Dump(msvc6::OStream &stream);

    /* 0x42D990 (thiscall, one argument: the stream; ret 4; returns the object): the stream constructor (the save load). Calls the
       military role's stream constructor (0x431D70, original) with the same object and stream, then stores the castle's vptr (0x5C4A94).
       The original's frame has no unwind action. */
    CCastleRole *ConstructFromStream(msvc6::IStream &stream);

    /* 0x425870 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor: runs ReleaseBuffers and,
       with bit 0 of the flags, frees the block (0x5AFEF6, cdecl). Returns the object. */
    CCastleRole *ScalarDeleting(unsigned flags);

    /* 0x425890 (thiscall, no arguments; ret 0): the body of the destructor. Frees the buffers at +0x1AC and +0x19C, clears their
       fields and sets the vptr back to IBuildingRole (0x5C4244). */
    void ReleaseBuffers();

    /* 0x425860 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x628A1C) */
    int TypeId();

    /* 0x425850 (thiscall, no arguments; ret 0): virtual slot 28, the castle's kind number (0xF) */
    int Kind();

    /* 0x42D9C0 (thiscall, one argument: the object; ret 4): virtual slot 7, sets the table entry of the object's type
       (see TypeEntryOf in the .cpp) */
    void SetEntry(game::simulation::ObjectBase *obj);

    /* 0x42DA30 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. Writes the job 0xAD to 0x72C290,
       draws the building image (0x586370, flags 1, the object's race nibble and its word +0x0C, the pairs at 0x72C290), then keeps
       the out block's dword at +0x20, runs CMilitaryBuildingRole::StepAndDraw (0x432CA0), and stores the kept dword at +0. */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record);

    /* 0x42DA00 (thiscall, one argument: the object; ret 4): virtual slot 6. Calls the military role's slot 6 (0x432270, original)
       with the object, then sets the four percent bytes +0x1B9, +0x1BB, +0x1BD and +0x1BF to 100 */
    void Slot6(game::simulation::ObjectBase *obj);

    /* 0x42DA80 (thiscall, one argument: n; ret 4; returns an int): virtual slot 27. Returns the military role's slot 27
       (0x433120, original) for n */
    int Slot27(int n);

    /* the fields after the IBuildingRole part (its size is 0x178); the military role's layout, then the castle's own bytes */
    void    *typeEntry;      /* +0x178: the building type table entry of the object (set by SetEntry; 0x350 bytes each) */
    uint8_t  count;          /* +0x17C: a counter of the building (its meaning is not known; the dump prints it) */
    char     pad17D[0x198 - 0x17D];
    uint8_t  ctorFlag;       /* +0x198: the constructor's argument (the flag byte at [ebp+0x13]); the meaning is not known */
    char     pad199[0x19C - 0x199];
    void    *buffer19C;      /* +0x19C: a buffer of the building, freed by ReleaseBuffers (the name is from its use) */
    int32_t  field1A0;       /* +0x1A0: cleared by ReleaseBuffers */
    int32_t  field1A4;       /* +0x1A4: cleared by ReleaseBuffers */
    uint8_t  ctorFlag2;      /* +0x1A8: the constructor's argument again (the same byte as +0x198) */
    char     pad1A9[0x1AC - 0x1A9];
    uint16_t *idsBegin;      /* +0x1AC: the vector of object ids, as the military role's; freed first by ReleaseBuffers */
    uint16_t *idsEnd;        /* +0x1B0: end */
    uint16_t *idsCap;        /* +0x1B4: capacity */
    char     pad1B8;
    uint8_t  percent1B9;     /* +0x1B9: set to 100 by Slot6 */
    char     pad1BA;
    uint8_t  percent1BB;     /* +0x1BB: set to 100 by Slot6 */
    char     pad1BC;
    uint8_t  percent1BD;     /* +0x1BD: set to 100 by Slot6 */
    char     pad1BE;
    uint8_t  percent1BF;     /* +0x1BF: set to 100 by Slot6 */
};

/* the class adds fields to IBuildingRole, so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CCastleRole, typeEntry) == 0x178, "typeEntry");
static_assert(offsetof(CCastleRole, count) == 0x17C, "count");
static_assert(offsetof(CCastleRole, ctorFlag) == 0x198, "ctorFlag");
static_assert(offsetof(CCastleRole, buffer19C) == 0x19C, "buffer19C");
static_assert(offsetof(CCastleRole, field1A0) == 0x1A0, "field1A0");
static_assert(offsetof(CCastleRole, field1A4) == 0x1A4, "field1A4");
static_assert(offsetof(CCastleRole, ctorFlag2) == 0x1A8, "ctorFlag2");
static_assert(offsetof(CCastleRole, idsBegin) == 0x1AC, "idsBegin");
static_assert(offsetof(CCastleRole, idsEnd) == 0x1B0, "idsEnd");
static_assert(offsetof(CCastleRole, idsCap) == 0x1B4, "idsCap");
static_assert(offsetof(CCastleRole, percent1B9) == 0x1B9, "percent1B9");
static_assert(offsetof(CCastleRole, percent1BB) == 0x1BB, "percent1BB");
static_assert(offsetof(CCastleRole, percent1BD) == 0x1BD, "percent1BD");
static_assert(offsetof(CCastleRole, percent1BF) == 0x1BF, "percent1BF");
#pragma clang diagnostic pop
static_assert(sizeof(CCastleRole) == 0x1C0, "the castle object is 0x1C0 bytes");

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
void CC_THISCALL S4R_CCastleRole_Dump(game::roles::buildings::CCastleRole *self, void *stream);
game::roles::buildings::CCastleRole *CC_THISCALL S4R_CCastleRole_ScalarDeleting(game::roles::buildings::CCastleRole *self, unsigned flags);
void CC_THISCALL S4R_CCastleRole_ReleaseBuffers(game::roles::buildings::CCastleRole *self);
int CC_THISCALL S4R_CCastleRole_TypeId(game::roles::buildings::CCastleRole *self);
int CC_THISCALL S4R_CCastleRole_Kind(game::roles::buildings::CCastleRole *self);
void CC_THISCALL S4R_CCastleRole_SetEntry(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *obj);
void CC_THISCALL S4R_CCastleRole_StepAndDraw(game::roles::buildings::CCastleRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record); /* 0x42DA30 */
void CC_THISCALL S4R_CCastleRole_Slot6(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *obj);
int CC_THISCALL S4R_CCastleRole_Slot27(game::roles::buildings::CCastleRole *self, int n);
game::roles::buildings::CCastleRole *CC_THISCALL S4R_CCastleRole_ConstructFromStream(game::roles::buildings::CCastleRole *self, void *stream); /* 0x42D990 */

#endif
