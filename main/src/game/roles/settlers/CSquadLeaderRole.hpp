/* game/roles/settlers/CSquadLeaderRole.hpp - the squad leader's settler role (RTTI CSquadLeaderRole; primary vtable 0x5C7730 at
   +0x00, the ISettlerRole vtable 0x5C7718 at +0x30; the five own slots of 0x5C7718 are 0x45D370, 0x45D3A0, 0x45D4C0,
   0x45D4F0, 0x45D520). The constructor 0x45D170 calls the soldier's constructor 0x45B200, so the class derives from
   CSoldierRole. Only the overrides rebuilt here are declared; the others are the soldier's (see CSquadLeaderRole.cpp). */
#ifndef S4R_CSQUADLEADERROLE_HPP
#define S4R_CSQUADLEADERROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"

/* CSquadLeaderRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CSquadLeaderRole : public CSoldierRole {
public:
    CSquadLeaderRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CSquadLeaderRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CSquadLeaderRole::TypeId());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CSquadLeaderRole::Dump(stream);
    } /* 1 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CSquadLeaderRole::UpdateField70(settler);
    } /* 7 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CSquadLeaderRole::BeginWalk(settler);
    } /* 11 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CSquadLeaderRole::Kind());
    } /* 18 */
    virtual bool VirtualSlot33()
    {
        return this->CSquadLeaderRole::Flag();
    } /* 33 */

    /* the behaviour's slots */
    void VirtualInit(game::simulation::ObjectBase *obj, int target, unsigned flags) override { MixinInit(this, obj, target, flags); }
    uint32_t VirtualSlot1(game::simulation::ObjectBase *settler) override { return MixinSlot1(this, settler); }
    uint32_t VirtualSlot2(game::simulation::ObjectBase *settler) override { return MixinSlot2(this, settler); }
    uint32_t VirtualSlot3(game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t engageMode) override
    {
        return MixinSlot3(this, settler, targetId, engageMode);
    }
    void VirtualSlot4(game::simulation::ObjectBase *settler) override { MixinSlot4(this, settler); }

    static const double &SpreadScale() { static const double value = 0x1.8000000000000p-1; /* 0.75 */ return value; } /* the constant k of SpreadMembers (guess) */
    static const double &SpreadOffset() { static const double value = 0x1.8000000000000p+1; /* 3 */ return value; } /* the constant b of SpreadMembers (guess) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::squadLeaderRole; }
    /* 0x45D170 (thiscall, no arguments; ret 0; returns this): the constructor. Calls the soldier's constructor 0x45B200,
       then stores the vtable 0x5C7730 at +0, the vtable 0x5C7718 at +0x30 and zeroes the dwords +0x64, +0x68, +0x6C. */
    CSquadLeaderRole *Construct();

    /* 0x45D530 (thiscall, one argument: the settler; ret 4; not virtual; the callers, the secondary slots 1 to 3, read no result):
       every 45 ticks the other members of the leader's group are given cells around the destination of the leader's walk. The
       name is a guess. */
    void SpreadMembers(game::simulation::ObjectBase *settler);

    /* 0x44E500 (thiscall, no arguments; ret 0): virtual slot 0 of the primary vtable, the role's type id (the global at
       0x62C038); overrides CSoldierRole::TypeId */
    int TypeId();

    /* 0x44E480 (thiscall, no arguments; ret 0): virtual slot 18 of the primary vtable, the squad leader's kind number
       (0x17, the SQUAD_LEADER role id of RoleCatalog.hpp); overrides CSoldierRole::Kind */
    game::roles::SettlerRoleId Kind();

    /* 0x44E4F0 (thiscall, no arguments; ret 0): virtual slot 33 of the primary vtable; returns false (a flag the
       squad leader does not set; its meaning is not known, the name is after the result) */
    bool Flag();

    /* 0x45D2E0 (cdecl, the stream; ret 0): the stream reader: S4R_CSquadLeaderRole_ReadObject (0x4089C0) reads the object, the runtime cast to this
       class follows (a reference cast: a failure throws std::bad_cast) */
    static CSquadLeaderRole *CC_CDECL ReadFromStream(io::stream::TextReader &stream);

    /* 0x45D1A0 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Calls the soldier's
       loader 0x45B350 first, then stores the vtables 0x5C7730 at +0 and 0x5C7718 at +0x30, reads the version (unsigned; only
       2 is accepted, else the settler exception), then the unsigned +0x64, the ints +0x68 and +0x6C, and the dword +0x70 = -1. */
    CSquadLeaderRole &Load(io::stream::TextReader &stream);

    /* 0x45D310 (thiscall, one argument: the settler; ret 4): virtual slot 11 of the primary vtable 0x5C7730 (by the window of
       findptr). Calls the walk start 0x45B7D0 (the soldier code, hooked as CShamanRole::BeginWalk; called by its
       address, as CSaboteurRole does), then +0x70 = -1 and +0x64, +0x68, +0x6C = 0. The name BeginWalk is a guess from the callee. */
    void BeginWalk(game::simulation::ObjectBase *settler);

    /* 0x45D340 (thiscall, one argument: the settler; ret 4): virtual slot 7 of the primary vtable. Calls CSoldierRole::Slot7 (0x45B8C0)
       with the settler, then, unless the mixin's byte +0x38 (its mode) is 0 while +0x70 is above 0, +0x70 takes the
       settler's position dword (+0x18). The name is a guess. */
    void UpdateField70(game::simulation::ObjectBase *settler);

    /* 0x45D370 (on the mixin, three arguments: the object, the target, the flags; ret 0xC): slot 0 of the secondary vtable
       0x5C7718 (this is the mixin at +0x30). Calls the mixin's Init (0x47B350, rebuilt as CWarriorBehavior::Init) with the
       three arguments, then the squad leader's +0x64, +0x68, +0x6C = 0 and +0x70 = the object's position dword. */
    static void MixinInit(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *obj, int target, unsigned flags);

    /* 0x45D520 (on the mixin, one argument: the settler; ret 4): slot 4 of the secondary vtable 0x5C7718. Calls the soldier's
       secondary slot 4 (0x45CF80) with the same mixin and the settler. */
    static void MixinSlot4(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler);

    /* 0x45D3A0 (on the mixin, one argument: the settler; ret 4; returns eax): slot 1 of the secondary vtable 0x5C7718. Calls the soldier's
       secondary slot 1 (0x45CD60) first and keeps its result r. When r has bit 0x10, the settler's flags have 0x2000 and the word at
       +0x2C of the object has bits 0xF000, the recordedPosition is either set to the settler's position (when it is not above 0) or compared
       with the settler's position through the cell grid (HexDistance of at least 3, then the tile records; see the .cpp). Then 0x45D530
       on the primary object with the settler. Returns r. The name is a guess. */
    static uint32_t MixinSlot1(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler);

    /* 0x45D4C0 (on the mixin, one argument: the settler; ret 4; returns eax): slot 2 of the secondary vtable 0x5C7718. Calls the soldier's
       secondary slot 2 (0x45CFB0) with the settler, then 0x45D530 on the primary object; returns the result of 0x45CFB0. */
    static uint32_t MixinSlot2(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler);

    /* 0x45D4F0 (on the mixin, three arguments: the settler and two more; ret 0xC; returns eax): slot 3 of the secondary vtable 0x5C7718.
       Calls 0x45D530 on the primary object with the settler, then returns the result of the soldier's slot 3 0x45CD90 on the mixin
       (called by address, eax passed through). */
    static uint32_t MixinSlot3(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode);

    /* 0x44E510 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. It calls
       DestructorBody, then frees the object only when bit 0 of the flags is set. */
    CSquadLeaderRole *ScalarDeleting(unsigned flags);

    /* 0x44E530 (thiscall, no arguments; ret 0): the body of the scalar deleting destructor. It stores the vtables 0x5C7730 at +0 and
       0x5C7718 at +0x30, then tail-jumps to the soldier's destructor body 0x45B2D0 (called by address). */
    void DestructorBody();

    /* 0x45D250 (slot 1, thiscall, one argument: the stream; ret 4): the debug dump. The soldier's dump CSoldierRole::Dump
       (0x45B590, called directly) first, then ' ' 2 ' ', then ' ' nextSpreadTick (unsigned) ' ', ' ' field68 (int) ' ', ' ' spreadDestination (int) ' ' */
    void Dump(io::stream::TextWriter &stream);

    /* the squad leader's fields after the soldier's (meanings not known unless the name says so) */
    uint32_t nextSpreadTick;      /* +0x64: SpreadMembers does nothing before this tick; then it is the tick + 45 (the name is from that use) */
    int32_t  field68;             /* +0x68: loaded, dumped and zeroed; no reader in the rebuilt code */
    int32_t  spreadDestination;   /* +0x6C: the destination of the last SpreadMembers; not above 0 before the first one (the name is from that use) */
    int32_t  recordedPosition;    /* +0x70: a position dword (x low word, y high word); -1 at the walk start, set to the settler's position
                                     when it is not above 0 (the name is a guess from the use in MixinSlot1) */
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CSquadLeaderRole, nextSpreadTick) == 0x64, "nextSpreadTick");
static_assert(offsetof(CSquadLeaderRole, field68) == 0x68, "field68");
static_assert(offsetof(CSquadLeaderRole, spreadDestination) == 0x6C, "spreadDestination");
static_assert(offsetof(CSquadLeaderRole, recordedPosition) == 0x70, "recordedPosition");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CSquadLeaderRole *CC_THISCALL S4R_CSquadLeaderRole_Construct(game::roles::settlers::CSquadLeaderRole *self);
game::roles::settlers::CSquadLeaderRole *CC_CDECL S4R_CSquadLeaderRole_ReadFromStream(io::stream::TextReader *stream); /* 0x45D2E0 */
void *CC_CDECL S4R_CSquadLeaderRole_ReadObject(io::stream::TextReader *stream); /* 0x4089C0 (cdecl, the stream; ret 0; returns the new object) */
int CC_THISCALL S4R_CSquadLeaderRole_TypeId(game::roles::settlers::CSquadLeaderRole *self);
int CC_THISCALL S4R_CSquadLeaderRole_Kind(game::roles::settlers::CSquadLeaderRole *self);
uint8_t CC_THISCALL S4R_CSquadLeaderRole_Flag(game::roles::settlers::CSquadLeaderRole *self);
void *CC_THISCALL S4R_CSquadLeaderRole_Load(game::roles::settlers::CSquadLeaderRole *self, void *stream);
void CC_THISCALL S4R_CSquadLeaderRole_Dump(game::roles::settlers::CSquadLeaderRole *self, void *stream); /* 0x45D250 */
game::roles::settlers::CSquadLeaderRole *CC_THISCALL S4R_CSquadLeaderRole_ScalarDeleting(game::roles::settlers::CSquadLeaderRole *self, unsigned flags); /* 0x44E510 */
void CC_THISCALL S4R_CSquadLeaderRole_DestructorBody(game::roles::settlers::CSquadLeaderRole *self); /* 0x44E530 */
void CC_THISCALL S4R_CSquadLeaderRole_SpreadMembers(game::roles::settlers::CSquadLeaderRole *self, game::simulation::ObjectBase *settler); /* 0x45D530 */
void CC_THISCALL S4R_CSquadLeaderRole_BeginWalk(game::roles::settlers::CSquadLeaderRole *self, game::simulation::ObjectBase *settler); /* 0x45D310 */
void CC_THISCALL S4R_CSquadLeaderRole_UpdateField70(game::roles::settlers::CSquadLeaderRole *self, game::simulation::ObjectBase *settler); /* 0x45D340 */
void CC_THISCALL S4R_CSquadLeaderRole_MixinInit(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *obj, int target, unsigned flags); /* 0x45D370 */
void CC_THISCALL S4R_CSquadLeaderRole_MixinSlot4(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler); /* 0x45D520 */
uint32_t CC_THISCALL S4R_CSquadLeaderRole_MixinSlot1(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler); /* 0x45D3A0 */
uint32_t CC_THISCALL S4R_CSquadLeaderRole_MixinSlot2(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler); /* 0x45D4C0 */
uint32_t CC_THISCALL S4R_CSquadLeaderRole_MixinSlot3(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode); /* 0x45D4F0 */

#endif
