/* game/roles/settlers/CMushroomFarmerRole.hpp - the mushroom farmer settler role (RTTI CMushroomFarmerRole, vtable 0x5C7B54, role id
   0xF = MUSHROOMFARMER). No own fields are named yet: the rebuilt functions use the ISettlerRole fields only (state, targetId,
   and the settler's id and flags through the pointer).
   Rebuilt: the queue step (virtual slot 9, 0x450A90), the release (slot 16, 0x450CD0), the type id (slot 18, 0x450570) and the walker (slot 5, 0x4506D0).
   Also rebuilt: the logic step (slot 10, 0x4508D0) and the goal handler (slot 14, 0x450AC0).
   Still the original code: the slots 8 (0x450850),
   7 (0x450700), 11 (0x4506C0), 15 (0x450D10) and the slots 0 to 1 (0x450580, 0x450650). Slot 3 (0x4506B0) and the constructor (0x450550) are rebuilt; slot 2 (0x450590, the scalar
   deleting destructor) is rebuilt, and its body 0x4505B0 is ISettlerRole::SetVtableOnly. */
#ifndef S4R_CMUSHROOMFARMERROLE_HPP
#define S4R_CMUSHROOMFARMERROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"

/* CMushroomFarmerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CMushroomFarmerRole final : public ISettlerRole {
public:
    CMushroomFarmerRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CMushroomFarmerRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CMushroomFarmerRole::ReturnGlobal629F40());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CMushroomFarmerRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CMushroomFarmerRole::ReregisterWalker(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CMushroomFarmerRole::MakeWalker(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CMushroomFarmerRole::WorkStep(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CMushroomFarmerRole::Update(settler);
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CMushroomFarmerRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CMushroomFarmerRole::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CMushroomFarmerRole::ReregisterWalkerSlot11(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CMushroomFarmerRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualStepSector(game::simulation::ObjectBase *settler) override
    {
        return static_cast<uint8_t>(this->CMushroomFarmerRole::ReturnFalse(static_cast<int>(reinterpret_cast<uintptr_t>(settler))));
    } /* 15 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CMushroomFarmerRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CMushroomFarmerRole::TypeId());
    } /* 18 */

    static int32_t &GlobalReturned() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::mushroomFarmerRole); } /* the value ReturnGlobal629F40 returns (guess: a role id) */
    /* 0x450580 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x629F40 (not named yet) */
    int32_t ReturnGlobal629F40();

    /* 0x450D10 (virtual slot 15; one argument; ret 4): xor al, al: returns false */
    bool ReturnFalse(int32_t unused);

    /* 0x4506B0 (thiscall, one argument: the walker object; ret 4; virtual slot 3): passes the argument to the cdecl
       registration of CWalking (0x526010, Reregister) and returns nothing. */
    void ReregisterWalker(void *walker);

    /* 0x4506D0 (thiscall, one argument: the settler; ret 4; virtual slot 5): creates the settler's walker (0x5257F0 with type 0
       and the settler's player, the byte at +0x20 shifted by 4), calls its slot 2 (CWalking::SetPosition) with (-1, 0) and
       returns the walker. The this pointer is not read. */
    void *MakeWalker(game::simulation::ObjectBase *settler);

    /* 0x4506C0 (thiscall, one argument: the walker object; ret 4; virtual slot 11): the same forwarder as slot 3, passing the
       argument to the cdecl registration of CWalking (0x526010). The name is a guess. */
    void ReregisterWalkerSlot11(void *walker);

    /* 0x450550 (thiscall, no arguments; ret 0; returns this): the factory's constructor (type 0xF). The ISettlerRole
       constructor 0x4586C0, then the vtable 0x5C7B54 and the dword +0x2C cleared */
    CMushroomFarmerRole *Construct();

    /* 0x450A90 (thiscall, one argument: the settler; ret 4). Virtual slot 9: the queue step. The current node moves to its
       next node; when it is the list's end the role's state becomes 0x11 (the settler's state switch), otherwise the logic
       step (slot 10) runs with the settler. */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x4508D0 (thiscall, one argument: the settler; ret 4). Virtual slot 10: the logic step. Sets the settler's cursor from its
       current task record, then runs the state switch: walks to a target (states 7, 10, 33; 14 walks back to the previous position),
       the timed waits (13, 16, 25 and 21, 22), 17 takes a random delay from the shared random generator, 24 clears the walk
       and calls the target building role's slot 19 with the settler's id. Other states are traced and end. */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* 0x450AC0 (thiscall, two arguments: the settler, the event; ret 8). Virtual slot 14: the goal events (type 1 an object goal,
       2 an object goal with an optional entity, 6 a goal with the entity dword, 9 release; the others set the EventPending flag).
       Without a target (targetId zero) the release path runs: the role's slot 16 with -1, then the goal finder's slot 1 with (id, 0). */
    void HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

    /* 0x450CD0 (thiscall, two arguments: the settler, the value; ret 8). Virtual slot 16, the release: when the role's target
       object (targetId) is set, that object's slot 16 gets the settler's id; then the settler's slot 26 is called. The value
       is not read. Returns 0. The base release (0x459470) is not called by this role. */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x450570 (thiscall, no arguments; ret 0). Virtual slot 18: the role id of the mushroom farmer (0xF). */
    /* 0x4505C0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. ISettlerRole::Load (0x458710) runs
       first; its unwind action is ISettlerRole::SetVtableOnly (0x444C30). Then the vtable 0x5C7B54 and the version: 1 clears the
       dword +0x2C, 2 reads it (unsigned); any other version is the invalid-map exception. */
    CMushroomFarmerRole *ConstructForLoad(io::stream::TextReader &stream);
    int TypeId();

    /* 0x450590 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Its body
       0x4505B0 is ISettlerRole::SetVtableOnly; the object is freed (0x5AFEF6) only when bit 0 of the flags is set. */
    CMushroomFarmerRole *ScalarDeleting(unsigned flags);

    /* 0x450700 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the work step (a guess of the name from its
       use). State 6 clears the settler's byte at +0x45 and runs the base step (slot 4). States 0x10 and 0x19 take from the
       counter at +0x06 (the byte at +0x07 is the limit) and pass the amount to the settler's RegisterForLogicUpdate while the counter
       stays above 0. At 0: state 0x10 damages the object of the id at +0x22 (its slot 8 with 1, SubHealth), state 0x19 calls
       the deco pool (0x40E9A0, boundary, not rebuilt) with the position and clears the dword at +0x2C; then the queue step
       (slot 9) runs with the settler. Calls the object's SubHealth through its slot 8. */
    void WorkStep(game::simulation::ObjectBase *settler);

    /* 0x450850 (thiscall, one argument: the settler; ret 4). Virtual slot 8: the update of the settler's frame byte (+0x24)
       (the name is from the trace text "MushroomfarmerRole - Update unknown task"). State 0x0D: frame = (elapsedTicks + frame) % the
       byte at +0x07 (a division by zero when that byte is 0, as in the original). State 0x15: frame -= the byte at +0x08.
       State 0x16: frame += the byte at +0x08; when the sum is not below the byte at +0x07, frame becomes 0. Other states:
       the trace and nothing else. */
    void Update(game::simulation::ObjectBase *settler);

    /* 0x450650 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x458920
       (ISettlerRole, called by address), then ' ' 2 ' ' and ' ' the dword +0x2C (unsigned) ' ' */
    void Dump(io::stream::TextWriter &stream);
};

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CMushroomFarmerRole *CC_THISCALL S4R_CMushroomFarmerRole_Construct(game::roles::settlers::CMushroomFarmerRole *self);
void CC_THISCALL S4R_CMushroomFarmerRole_QueueStep(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CMushroomFarmerRole_LogicStep(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler); /* 0x4508D0, ret 4 */
void CC_THISCALL S4R_CMushroomFarmerRole_HandleEvent(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev); /* 0x450AC0, ret 8 */
uint8_t CC_THISCALL S4R_CMushroomFarmerRole_Release(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler, int value);
int CC_THISCALL S4R_CMushroomFarmerRole_TypeId(game::roles::settlers::CMushroomFarmerRole *self);
void CC_THISCALL S4R_CMushroomFarmerRole_WorkStep(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CMushroomFarmerRole_Update(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler); /* 0x450850 */
void CC_THISCALL S4R_CMushroomFarmerRole_Dump(game::roles::settlers::CMushroomFarmerRole *self, void *stream); /* 0x450650, ret 4 */
game::roles::settlers::CMushroomFarmerRole *CC_THISCALL S4R_CMushroomFarmerRole_ConstructForLoad(game::roles::settlers::CMushroomFarmerRole *self, void *stream); /* 0x4505C0 (ret 4; returns this) */
int32_t CC_THISCALL S4R_CMushroomFarmerRole_ReturnGlobal629F40(game::roles::settlers::CMushroomFarmerRole *self);
int32_t CC_THISCALL S4R_CMushroomFarmerRole_ReturnFalse(game::roles::settlers::CMushroomFarmerRole *self, int32_t unused);
void CC_THISCALL S4R_CMushroomFarmerRole_ReregisterWalker(game::roles::settlers::CMushroomFarmerRole *self, void *walker); /* 0x4506B0 */
void CC_THISCALL S4R_CMushroomFarmerRole_ReregisterWalkerSlot11(game::roles::settlers::CMushroomFarmerRole *self, void *walker); /* 0x4506C0 */
void *CC_THISCALL S4R_CMushroomFarmerRole_MakeWalker(game::roles::settlers::CMushroomFarmerRole *self, game::simulation::ObjectBase *settler); /* 0x4506D0, ret 4 */
game::roles::settlers::CMushroomFarmerRole *CC_THISCALL S4R_CMushroomFarmerRole_ScalarDeleting(game::roles::settlers::CMushroomFarmerRole *self, unsigned flags); /* 0x450590 */

#endif
