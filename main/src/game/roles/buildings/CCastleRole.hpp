/* CCastleRole (vtable 0x5C4A94, 0x1C0 bytes). The layout from +0x178 is CMilitaryBuildingRole's, followed by the
   castle's own bytes from +0x1B9; CMilitaryBuildingRole is probably its real base. The slots shared with it are there. */
#ifndef S4R_CCASTLEROLE_HPP
#define S4R_CCASTLEROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"

namespace game {
namespace simulation {
class CBuilding;
}
}

namespace game {
namespace roles {
namespace buildings {

class CCastleRole final : public CMilitaryBuildingRole {
public:
    /* the load path: the vptr only, ConstructForLoad fills the fields */
    CCastleRole() {}
    /* the factory (0x424AF0): the base constructor 0x428D10, then the fields the factory sets */
    explicit CCastleRole(Created created) : CMilitaryBuildingRole(created) {}
    /* the virtual slots, in the order of game/roles/IBuildingRole.hpp; the bodies are the members below */
    void BeginRole(game::simulation::ObjectBase *object) override { Slot6(object); }
    void ApplyTypeEntry(game::simulation::ObjectBase *object) override { SetEntry(object); }
    int32_t ScaleCount(int32_t count) override { return static_cast<int32_t>(Slot27(static_cast<int>(count))); }
    int32_t RoleKind() override { return static_cast<int32_t>(Kind()); }

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::castleRole; }
    /* 0x0072C290: the ten (job, frame) pairs that the building image lookup reads and clamps; only the first job is set.
       Not the role's jobs; the name is a guess */
    static uint32_t *ImageJobBlock() { static uint32_t pairs[20]; return pairs; }
    /* 0x42D9B0 (thiscall, one argument: the stream; ret 4) */
    void Dump(io::stream::TextWriter &stream) override;

    /* 0x42D990 (thiscall, one argument: the stream; ret 4; returns the object): the constructor for loading a save */
    CCastleRole *ConstructFromStream(io::stream::TextReader &stream);

    /* 0x425870 (thiscall, one argument: the flags; ret 4) */
    CCastleRole *ScalarDeleting(unsigned flags);


    /* 0x425860 (thiscall, no arguments; ret 0) */
    int TypeId() override;

    /* 0x425850 (thiscall, no arguments; ret 0) */
    int Kind();

    /* 0x42D9C0 (thiscall, one argument: the object; ret 4) */
    void SetEntry(game::simulation::ObjectBase *object);

    /* 0x42DA30 (thiscall, two arguments: the object and the out block; ret 8): draws the building image, then the
       military step, keeping the record's word20 in word20Backup */
    void StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record) override;

    /* 0x42DA00 (thiscall, one argument: the object; ret 4) */
    void Slot6(game::simulation::ObjectBase *object);

    /* 0x42DA80 (thiscall, one argument: size; ret 4; returns an int) */
    int Slot27(int size);

    /* 0x434620 (thiscall, one stack argument: the kind byte; ret 4; returns eax: the index of the first id slot whose id
       is 0 and whose kind byte (12-byte records from typeEntry, first at +0xE9) equals the kind, else -1) */
    int32_t FindEmptyIdSlot(uint32_t kind);

    /* the fields after the military role (0x1B8 bytes) */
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
