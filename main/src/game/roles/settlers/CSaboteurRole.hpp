/* game/roles/settlers/CSaboteurRole.hpp - the saboteur's settler role (RTTI CSaboteurRole, vtables 0x5C7F68 and 0x5C7F80).
   The object's first part is the ISelectableSettlerRole subobject (vtable 0x5C7F80 at +0x00, shared slots with the
   vtable 0x5C7F68 that starts at +0x30, as the RTTI offset 48 says). Only the functions below are rebuilt; the rest of
   the vtable (the walk, the state machines, the save) is still the original code. The object size is not known. */
#ifndef S4R_CSABOTEURROLE_HPP
#define S4R_CSABOTEURROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "game/roles/SettlerTables.hpp"

/* CSaboteurRole.cpp */

namespace game {
namespace roles {
namespace settlers {

/* The saboteur derives from the soldier (CSoldierRole, which derives from ISelectableSettlerRole): its constructor 0x452940
   calls the soldier's constructor 0x45B200 and its destructor body 0x4529A0 calls the soldier's destructor body 0x45B2D0. */
class CSaboteurRole final : public CSoldierRole {
public:
    CSaboteurRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CSaboteurRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CSaboteurRole::TypeId());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CSaboteurRole::Dump(stream);
    } /* 1 */
    void VirtualStepTarget(game::simulation::ObjectBase *settler) override
    {
        this->CSaboteurRole::Slot6(settler);
    } /* 6 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CSaboteurRole::BeginWalk(settler);
    } /* 11 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CSaboteurRole::Kind());
    } /* 18 */

    /* the behaviour's slot */
    uint32_t VirtualSlot3(game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t engageMode) override
    {
        return MixinSlot3(this, settler, targetId, engageMode);
    }

    static uint32_t &SabotageChance() { return game::roles::SettlerTables::Instance().sabotageChance; } /* the threshold of the random step in Slot6 (guess) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::saboteurRole; } /* the role's type id (slot 0), the global read by 0x452970 */
    /* 0x452940 (thiscall, no arguments; ret 0; returns this): the constructor. Calls the soldier's constructor 0x45B200,
       then stores the vtables 0x5C7F80 at +0 and 0x5C7F68 at +0x30, and zeroes the dword +0x64. */
    CSaboteurRole *Construct();

    /* 0x452970 (thiscall, no arguments; ret 0): virtual slot 0 of the 0x5C7F80 part, the role's type id (the global at 0x62A004) */
    int TypeId();

    /* 0x452960 (thiscall, no arguments; ret 0): virtual slot 18 of the 0x5C7F80 part, the saboteur's kind number (0xA) */
    game::roles::SettlerRoleId Kind();

    /* 0x45CFF0 (one argument: the settler; ret 4; returns the walk): virtual slot 5 of the 0x5C7F80 part. The original does
       not use this: it takes the settler from the stack into ecx. Creates a walk of type 0 for the settler's kind
       (byte +0x20 >> 4) and returns it (no start of the walk, unlike CGeologistRole::CreateWalk). */
    game::movement::CWalking *CreateWalk(game::simulation::ObjectBase *settler);

    /* 0x452980 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2 of the 0x5C7F80 part, the scalar
       deleting destructor. Runs the destructor body 0x4529A0 and frees the object when bit 0 of the flags is set. */
    CSaboteurRole *ScalarDeleting(unsigned flags);

    /* 0x452AC0 (thiscall, one argument: the settler; ret 4): virtual slot 11 of the 0x5C7F80 part, the start of a walk. Calls the
       walk start 0x45B7D0 (the soldier code shared with CShamanRole::BeginWalk; called by address with this as the role, as the
       original does), then zeroes the dword +0x64. The name BeginWalk is a guess from the callee. */
    void BeginWalk(game::simulation::ObjectBase *settler);

    /* 0x452AE0 (thiscall, one argument: the settler; ret 4): virtual slot 6 of the 0x5C7F80 part. Name unknown. Its steps, as the
       original: the tick (CGameType::Current()->tick) is compared with nextWatchTick (unsigned); when the tick is not below it,
       nextWatchTick = tick + 0x452FF0(settler). Then, when the state byte (+0x04) is 0x10, it becomes 0x1B, the target object is the
       one listed at the word +0x22 (CObjectList), and when that target has flags 0x2000000 and 0x30000 and the generator
       (0xA32A04 + 0x4C) gives a draw whose high word is below the global at 0x72E144: the local player's message 0x990 at the
       target (when the target's owner is the local player), then the target's virtual slot 7 with the byte +0x03 of the goalEntry
       pointer and the settler's owner. The end (every path) is the base step 0x458C10 (S4R_CShamanRole_StepTarget). */
    void Slot6(game::simulation::ObjectBase *settler);

    /* 0x452BB0 (on the mixin, three arguments: the settler, the target id and the mode (passed on to the soldier's slot 3); ret 0xC; returns eax): slot 3
       of the secondary vtable 0x5C7F68. Sets the mixin's dword +0x34 (the saboteur's nextWatchTick) to the game tick + 0x2D, calls 0x4530C0
       on the primary object with the settler when the settler's flags have bit 0x10000000, then returns the result of the soldier's
       slot 3 0x45CD90 (called by address with the mixin, eax passed through). */
    static uint32_t MixinSlot3(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode);

    /* 0x4529A0 (thiscall, no arguments; ret 0): the destructor body; stores the vtables 0x5C7F80 at +0 and 0x5C7F68 at +0x30,
       then the original destructor body 0x45B2D0 (called, not jumped to; see the .cpp) */
    void ResetVtable();

    /* 0x4529C0 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Calls the soldier's
       loader 0x45B350 first, then stores the vtables 0x5C7F80 at +0 and 0x5C7F68 at +0x30; the version (unsigned) 2 zeroes
       the dword +0x64, 3 reads it (unsigned); any other version throws the settler exception. */
    CSaboteurRole &Load(io::stream::TextReader &stream);

    /* 0x452A60 (slot 1, thiscall, one argument: the stream; ret 4): the debug dump. The soldier's dump CSoldierRole::Dump
       (0x45B590, called directly) first, then ' ' 3 ' ', then ' ' nextWatchTick (unsigned) ' ' */
    void Dump(io::stream::TextWriter &stream);

    uint32_t nextWatchTick;   /* +0x64: zeroed by the constructor and BeginWalk, read by the loader; Slot6 sets it to the tick plus
                                 WatchAreaInterval once the tick reaches it (the name is a guess from that use) */
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CSaboteurRole, nextWatchTick) == 0x64, "nextWatchTick");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CSaboteurRole *CC_THISCALL S4R_CSaboteurRole_Construct(game::roles::settlers::CSaboteurRole *self);
int CC_THISCALL S4R_CSaboteurRole_TypeId(game::roles::settlers::CSaboteurRole *self);
int CC_THISCALL S4R_CSaboteurRole_Kind(game::roles::settlers::CSaboteurRole *self);
game::movement::CWalking *CC_THISCALL S4R_CSaboteurRole_CreateWalk(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler);
game::roles::settlers::CSaboteurRole *CC_THISCALL S4R_CSaboteurRole_ScalarDeleting(game::roles::settlers::CSaboteurRole *self, unsigned flags);
void CC_THISCALL S4R_CSaboteurRole_BeginWalk(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CSaboteurRole_ResetVtable(game::roles::settlers::CSaboteurRole *self);
void CC_THISCALL S4R_CSaboteurRole_Slot6(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler); /* 0x452AE0 */
uint32_t CC_THISCALL S4R_CSaboteurRole_MixinSlot3(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode); /* 0x452BB0 */
void *CC_THISCALL S4R_CSaboteurRole_Load(game::roles::settlers::CSaboteurRole *self, void *stream);
void CC_THISCALL S4R_CSaboteurRole_Dump(game::roles::settlers::CSaboteurRole *self, void *stream); /* 0x452A60 */

#endif
