/* CCastleRole (vtable 0x5C4A94, 0x1C0 bytes). The layout from +0x178 is CMilitaryBuildingRole's, followed by the
   castle's own bytes from +0x1B9; CMilitaryBuildingRole is probably its real base. The slots shared with it are there. */
#ifndef S4R_CCASTLEROLE_HPP
#define S4R_CCASTLEROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"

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
    static int &GlobalTypeId() { return GAME_VAR(int, EXE_ADDRESS(0x00628A1C)); }
    /* 0x0072C290: not the role's jobs; the name is a guess */
    static uint32_t &ImageJobBlock() { return GAME_VAR(uint32_t, EXE_ADDRESS(0x0072C290)); }
    /* 0x42D9B0 (thiscall, one argument: the stream; ret 4) */
    void Dump(msvc6::OStream &stream);

    /* 0x42D990 (thiscall, one argument: the stream; ret 4; returns the object): the constructor for loading a save */
    CCastleRole *ConstructFromStream(msvc6::IStream &stream);

    /* 0x425870 (thiscall, one argument: the flags; ret 4) */
    CCastleRole *ScalarDeleting(unsigned flags);

    /* 0x425890 (thiscall, no arguments; ret 0): the destructor body */
    void ReleaseBuffers();

    /* 0x425860 (thiscall, no arguments; ret 0) */
    int TypeId();

    /* 0x425850 (thiscall, no arguments; ret 0) */
    int Kind();

    /* 0x42D9C0 (thiscall, one argument: the object; ret 4) */
    void SetEntry(game::simulation::ObjectBase *object);

    /* 0x42DA30 (thiscall, two arguments: the object and the out block; ret 8): draws the building image, then the
       military step, keeping the record's word20 in word20Backup */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record);

    /* 0x42DA00 (thiscall, one argument: the object; ret 4) */
    void Slot6(game::simulation::ObjectBase *object);

    /* 0x42DA80 (thiscall, one argument: size; ret 4; returns an int) */
    int Slot27(int size);

    /* 0x434620 (thiscall, one stack argument: the kind byte; ret 4; returns eax: the index of the first id slot whose id
       is 0 and whose kind byte (12-byte records from typeEntry, first at +0xE9) equals the kind, else -1) */
    int32_t FindEmptyIdSlot(uint32_t kind);

    void    *typeEntry;
    uint8_t  count;          /* meaning not known */
    char     pad17D[0x198 - 0x17D];
    uint8_t  ctorFlag;       /* the constructor's argument; meaning not known */
    char     pad199[0x19C - 0x199];
    void    *buffer19C;
    int32_t  field1A0;
    int32_t  field1A4;
    uint8_t  ctorFlag2;      /* the same value as ctorFlag */
    char     pad1A9[0x1AC - 0x1A9];
    uint16_t *idsBegin;
    uint16_t *idsEnd;
    uint16_t *idsCap;
    char     pad1B8;
    uint8_t  percent1B9;
    char     pad1BA;
    uint8_t  percent1BB;
    char     pad1BC;
    uint8_t  percent1BD;
    char     pad1BE;
    uint8_t  percent1BF;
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

void CC_THISCALL S4R_CCastleRole_Dump(game::roles::buildings::CCastleRole *self, void *stream);
game::roles::buildings::CCastleRole *CC_THISCALL S4R_CCastleRole_ScalarDeleting(game::roles::buildings::CCastleRole *self, unsigned flags);
void CC_THISCALL S4R_CCastleRole_ReleaseBuffers(game::roles::buildings::CCastleRole *self);
int CC_THISCALL S4R_CCastleRole_TypeId(game::roles::buildings::CCastleRole *self);
int CC_THISCALL S4R_CCastleRole_Kind(game::roles::buildings::CCastleRole *self);
void CC_THISCALL S4R_CCastleRole_SetEntry(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *object);
/* 0x42DA30 (thiscall, two arguments: the object and the out block; ret 8) */
void CC_THISCALL S4R_CCastleRole_StepAndDraw(game::roles::buildings::CCastleRole *self, game::simulation::CBuilding *building, game::simulation::DrawRecord *record);
void CC_THISCALL S4R_CCastleRole_Slot6(game::roles::buildings::CCastleRole *self, game::simulation::ObjectBase *object);
int CC_THISCALL S4R_CCastleRole_Slot27(game::roles::buildings::CCastleRole *self, int size);
int32_t CC_THISCALL S4R_CCastleRole_FindEmptyIdSlot(game::roles::buildings::CCastleRole *self, uint32_t kind); /* 0x434620 (ret 4) */
/* 0x42D990 (thiscall, one argument: the stream; ret 4; returns the object) */
game::roles::buildings::CCastleRole *CC_THISCALL S4R_CCastleRole_ConstructFromStream(game::roles::buildings::CCastleRole *self, void *stream);

#endif
