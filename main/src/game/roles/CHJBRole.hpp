/* game/roles/CHJBRole.hpp - the CHJBRole class (RTTI CHJBRole; the HJB helper role). The vtable at +0 is 0x5C768C (RTTI offset 0);
   0x5C7674 is at +0x30 (RTTI offset 48). Only the slots rebuilt so far are here. */
#ifndef S4R_CHJBROLE_HPP
#define S4R_CHJBROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/map/CFogging.hpp"
#include "game/roles/settlers/CSquadLeaderRole.hpp"

namespace game::simulation {
class ObjectBase;
}

namespace io::stream { class TextWriter; }

class CHJBRole final : public game::roles::settlers::CSquadLeaderRole {
public:
    CHJBRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CHJBRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CHJBRole::Slot6());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CHJBRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CHJBRole::Slot3(settler);
    } /* 3 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CHJBRole::Slot7(settler);
    } /* 7 */
    int VirtualAdjustValue(int value) override
    {
        return this->CHJBRole::Slot17(value);
    } /* 17 */
    bool VirtualSlot33() override
    {
        return this->CHJBRole::Slot39();
    } /* 33 */

    static int32_t &GlobalReturned() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::hJBRole); } /* the value Slot6 returns (guess: a role id) */
    /* the squad leader ends at +0x74; its fields, and the second base CWarriorBehavior at +0x30, hold the rest of the role\'s state */
    uint32_t field74;   /* +0x74: printed by the dump (meaning not known) */
    uint32_t nextHealTick;          /* +0x78: the tick when slot 7 next adds health to the settler (a guess from the comparison) */
    uint32_t nextSearchTick;        /* +0x7C: the tick when slot 7 next runs the cell search (a guess from the comparison) */

    /* 0x44E600 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. It calls 0x45D250 (the squad
       leader's dump, by address) on this object, then ' ' 1 ' ' and the dwords +0x74, +0x78 and +0x7C (unsigned), each
       as ' ' value ' '. */
    void Dump(io::stream::TextWriter &stream);
    /* 0x44E550 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CSquadLeaderRole::Load (0x45D1A0) runs
       on this, under the unwind action CSquadLeaderRole::DestructorBody (0x44E530); then the vtable 0x5C768C at +0 and 0x5C7674 at +0x30,
       the version (must be 1; else the invalid-map exception) and the three dwords field74, nextHealTick and nextSearchTick. */
    CHJBRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x44E690 (thiscall, one argument: the settler; ret 4): the entry of the vtable 0x5C768C at slot 3 (by the vtable window of
       findptr; the header's older slot numbers are not checked). When the settler is not null, 0x45B710 runs on this with the
       settler (its shared goal setter, by address). Then, unless the settler's flag 0x04000000 (OutOfAction) is set, the global
       0x72C41C gets the settler's owner nibble (byte +0x20 >> 4), the global 0x629BC8 gets its id (word +0x08), and the virtual
       slot 0 of the object at the global pointer 0x629BCC runs with no argument. The name is a guess. */
    void Slot3(game::simulation::ObjectBase *settler);

    /* 0x44E6D0 (thiscall, one argument: the settler; ret 4; virtual slot 7 of the vtable 0x5C768C): the HJB's job step. Returns eax:
       the value of the sub-object's call, of 0x44EBD0, or the settler's position (as the original). The steps are in the .cpp. */
    uint32_t Slot7(game::simulation::ObjectBase *settler);

    /* 0x44E4A0 (thiscall, no arguments, ret; virtual slot 39): returns true. The name is a guess from the slot. */
    bool Slot39();

    /* 0x44E490 (thiscall, no arguments, ret; virtual slot 6): returns the dword at the global 0x629C6C (its name is not known).
       The name is a guess from the slot. */
    int32_t Slot6();

    /* 0x44E8E0 (thiscall, one argument: the amount, read from the stack; ret 4; virtual slot 17 of the second vtable 0x5C768C).
       goal = AdjustForGoal(amount) (0x452DF0, slot 17 of ISelectableSettlerRole, hooked); goal <= 0 -> 0; else step = goal <= 3 ? 1
       : goal - 3. The object of the id at the word +0x12 of this (CObjectList): none -> 0; its health at +0x21 <= 1 -> 0;
       else step < health ? step : health - 1. The name is a guess from the slot. */
    int32_t Slot17(int32_t amount);

    /* 0x44E450 (thiscall, no arguments; ret 0; returns this): the constructor. The base constructor CSquadLeaderRole::Construct
       (0x45D170, rebuilt as S4R_CSquadLeaderRole_Construct), the vptr 0x5C768C at +0, zero in the dwords +0x74, +0x78 and +0x7C,
       and the vptr 0x5C7674 at +0x30. The vptrs are the compiler's now. */
    CHJBRole *Construct();

    /* 0x44E4B0 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2 of the vtable 0x5C768C (at +0), the scalar
       deleting destructor. It calls DestructorBody, then frees the object only when bit 0 of the flags is set. */
    CHJBRole *ScalarDeleting(unsigned flags);

    /* 0x44E4D0 (thiscall, no arguments; ret 0): the body of the scalar deleting destructor. It stores the vtable 0x5C7730 at +0 and
       0x5C7718 at +0x30 (past the members declared here, as the original stores them), then tail-jumps to the soldier's
       destructor body 0x45B2D0 (called by address). */
    void DestructorBody();

    /* 0x44E940 (thiscall, one argument: the settler; ret 4; int result). The object is saved by the original but never used, so
       the member is static. The position for SetPosAndRegister (a packed cell, or the settler's position). The steps are in the .cpp. */
    static int32_t ChoosePosition(game::simulation::ObjectBase *settler);

    /* 0x44EAC0 (stdcall, three stack arguments: x, y, key; ret 0xC; returns the packed cell (y << 16) + x, or -1). ecx is not read,
       so the member is static. The only caller is ChoosePosition. The ring search (the steps are in the .cpp) finds the first cell
       of the key around (x, y). */
    static int32_t FindKeyCell(int32_t x, int32_t y, uint32_t key);

    /* 0x44EBD0 (thiscall, three stack arguments: the settler, fx, fy; ret 0xC; returns eax). The object is not used, so the member
       is static. Sends 0x2A to the logic's sender, runs the spiral search 0x51E280 and sends 0x38 with the found position. The
       steps are in the .cpp. */
    static uint32_t SendAndSearch(game::simulation::ObjectBase *settler, int32_t fx, int32_t fy);
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CHJBRole, field74) == 0x74, "field74");
static_assert(offsetof(CHJBRole, nextHealTick) == 0x78, "nextHealTick");
static_assert(offsetof(CHJBRole, nextSearchTick) == 0x7C, "nextSearchTick");
#pragma clang diagnostic pop

/* the hook entries (thiscall) */
CHJBRole *CC_THISCALL S4R_CHJBRole_Construct(CHJBRole *self); /* 0x44E450 */
CHJBRole *CC_THISCALL S4R_CHJBRole_ConstructForLoad(CHJBRole *self, void *stream); /* 0x44E550 (thiscall, ret 4) */
void CC_THISCALL S4R_CHJBRole_Dump(CHJBRole *self, void *stream); /* 0x44E600 */
void CC_THISCALL S4R_CHJBRole_Slot3(CHJBRole *self, game::simulation::ObjectBase *settler); /* 0x44E690 */
uint32_t CC_THISCALL S4R_CHJBRole_Slot7(CHJBRole *self, game::simulation::ObjectBase *settler); /* 0x44E6D0 */
bool CC_THISCALL S4R_CHJBRole_Slot39(CHJBRole *self);
int32_t CC_THISCALL S4R_CHJBRole_Slot6(CHJBRole *self);
int32_t CC_THISCALL S4R_CHJBRole_Slot17(CHJBRole *self, int32_t amount);
CHJBRole *CC_THISCALL S4R_CHJBRole_ScalarDeleting(CHJBRole *self, unsigned flags); /* 0x44E4B0 */
void CC_THISCALL S4R_CHJBRole_DestructorBody(CHJBRole *self); /* 0x44E4D0 */
int32_t CC_THISCALL S4R_CHJBRole_ChoosePosition(CHJBRole *self, game::simulation::ObjectBase *settler); /* 0x44E940 */
uint32_t CC_THISCALL S4R_CHJBRole_SendAndSearch(CHJBRole *self, game::simulation::ObjectBase *settler, int32_t fx, int32_t fy); /* 0x44EBD0 */
int32_t CC_STDCALL S4R_CHJBRole_FindKeyCell(int32_t x, int32_t y, uint32_t key); /* 0x44EAC0, ret 0xC */

#endif
