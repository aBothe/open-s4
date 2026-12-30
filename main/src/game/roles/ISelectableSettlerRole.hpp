/* game/roles/ISelectableSettlerRole.hpp - the interface ISelectableSettlerRole (RTTI, vtable 0x5C80DC), a sibling of
   ISettlerRole: the functions the selectable role classes share (the flag word at +0x2C, the words at +0x14 and +0x20 by
   kind). The object layout is the settler role's 0x30 bytes (ISettlerRole.hpp); the flag word at +0x2C is the union
   member byte2C / walkStepX of ISettlerRole, read here as one word. CSaboteurRole (vtable 0x5C7F80, the interface part of
   that object) derives from this class.
   Used by: CGeologistRole (its flag functions are the same code, slots 23 to 26), CSaboteurRole.
   Shared with ISettlerRole (already hooked there): SetTask 0x444AA0, CheckGoal 0x459750.
   Shared with CDoorRole (already hooked there): slot 8 0x444A80, a no-op that returns 4. */
#ifndef S4R_ISELECTABLESETTLERROLE_HPP
#define S4R_ISELECTABLESETTLERROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"

/* ISelectableSettlerRole.cpp */

namespace game {
namespace roles {

class ISelectableSettlerRole : public ISettlerRole {
public:
    ISelectableSettlerRole() {}
    explicit ISelectableSettlerRole(Created) { Construct(); }

    /* the slots that differ from ISettlerRole's (0x5C80DC in the original) */
    void VirtualDump(io::stream::TextWriter &stream) override { this->ISelectableSettlerRole::Dump(stream); }          /* 1 */
    void VirtualSetWord20(uint32_t word) override { this->ISelectableSettlerRole::SetWord20(static_cast<uint16_t>(word)); } /* 12 */
    int VirtualAdjustValue(int value) override { return this->ISelectableSettlerRole::AdjustForGoal(value); } /* 17 */
    uint32_t VirtualFlags() override { return this->ISelectableSettlerRole::Flags(); }                        /* 23 */
    uint32_t VirtualSetFlags(uint32_t value) override { return this->ISelectableSettlerRole::SetFlags(value); } /* 24 */
    uint32_t VirtualAddFlags(uint32_t bits) override { return this->ISelectableSettlerRole::AddFlags(bits); } /* 25 */
    uint32_t VirtualClearFlags(uint32_t bits) override { return this->ISelectableSettlerRole::ClearFlags(bits); } /* 26 */

    /* the pointer at 0x005D78A0 read by the goal check (AdjustForGoal): its dword at +8 scales the value when the goal object's
       flag 0x200000 is set. Not identified: no class owns it, so it is kept with the check. */
    /* 0x452C70 (thiscall, no arguments; ret 0; returns this): the constructor. The ISettlerRole constructor 0x4586C0, then
       the vtable 0x5C80DC and the word +0x2C cleared. The constructors of CDoorRole, CDarkGardenerRole and the others
       that call it are still original. */
    ISelectableSettlerRole *Construct();

    /* 0x452CC0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor of the selectable roles.
       The base load ISettlerRole::Load (0x458710) first, then the vtable 0x5C80DC, a dword that the original reads and
       does not use, and the word +0x2C. */
    ISelectableSettlerRole &Load(io::stream::TextReader &stream);

    /* 0x452D30 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x458920
       (ISettlerRole, not rebuilt) first, then ' ' 1 ' ' and ' ' the flag word (+0x2C, 16 bits) ' '. */
    void Dump(io::stream::TextWriter &stream);

    /* 0x444A90 (thiscall, one argument: the word; ret 4): virtual slot 12 of the interface, sets the word at +0x20
       (the target object's id, see ISettlerRole::targetId) */
    void SetWord20(uint16_t value);

    /* 0x444AC0 (thiscall, no arguments; ret 0): virtual slot 19, returns false (name is a guess from the result) */
    bool ReturnFalse();

    /* 0x444AD0 (thiscall, no arguments; ret 0): virtual slot 22, returns 0 (name is a guess from the result) */
    int ReturnZero();

    /* 0x452D90 (thiscall, no arguments; ret 0): virtual slot 23, the flag word at +0x2C.
       Same code as CGeologistRole::Flags (CGeologistRole.cpp hooks it). */
    uint32_t Flags();

    /* 0x452DA0 (thiscall, one argument: the value; ret 4): virtual slot 24, the flag word at +0x2C = value (16 bits).
       Same code as CGeologistRole::SetFlags. */
    uint32_t SetFlags(uint32_t value);

    /* 0x452DB0 (thiscall, one argument: the bits; ret 4): virtual slot 25, the flag word |= bits; returns the word.
       Same code as CGeologistRole::AddFlags. */
    uint32_t AddFlags(uint32_t bits);

    /* 0x452DD0 (thiscall, one argument: the bits; ret 4): virtual slot 26, the flag word &= ~bits; returns the word.
       Same code as CGeologistRole::ClearFlags. */
    uint32_t ClearFlags(uint32_t bits);

    /* 0x459410 (thiscall, two arguments: the kind, the value; ret 8): virtual slot 20. Kind 0 sets the word at +0x20,
       kind 2 sets the word at +0x14, other kinds do nothing. */
    void SetByKind(int kind, int value);

    /* 0x459440 (thiscall, one argument: the kind; ret 4): virtual slot 21. Kind 0 returns the word at +0x20, kind 2 the
       word at +0x14, other kinds 0 (zero-extended words). */
    uint32_t GetByKind(int kind);

    /* 0x452DF0 (thiscall, one argument: the value; ret 4; returns an int): virtual slot 17, the goal check of the
       settler's target. Returns 0 for a value <= 0 and for a goal object with flag 0x20000000 (the dword at +4);
       returns the value when there is no goal object (the goal is the object of the id at +0x12 in the object table).
       Otherwise the value is scaled when the goal object's flag 0x200000 (+0x14) is set, reduced by 1 for kind 3,
       or by the row of the kind in the byte table 0x72E8DC when the goal's word +0x0C is 0x2C, and it is at least 1.
       The names are guesses from the code. */
    int AdjustForGoal(int value);

    /* 0x452CB0 (thiscall, no arguments; ret 0): the base destructor body; stores the ISettlerRole vtable 0x5C67A8 at +0 */
    void ResetBaseVtable();

    /* 0x452C90 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. Runs the base
       destructor body and frees the object when bit 0 of the flags is set (game_delete, 0x5AFEF6). */
    ISelectableSettlerRole *ScalarDeleting(unsigned flags);

    /* the word at +0x2C (the same bytes as ISettlerRole::byte2C and walkStepX) */
    uint16_t &Word2C();
};

static_assert(offsetof(ISelectableSettlerRole, linkedObjectId) == 0x14, "linkedObjectId");
static_assert(offsetof(ISelectableSettlerRole, targetId) == 0x20, "targetId");
static_assert(sizeof(ISelectableSettlerRole) == 0x30, "the interface adds no fields to ISettlerRole");

}
}

/* the hook entries (thiscall) */
game::roles::ISelectableSettlerRole *CC_THISCALL S4R_ISelectableSettlerRole_Construct(game::roles::ISelectableSettlerRole *self);
void *CC_THISCALL S4R_ISelectableSettlerRole_Load(game::roles::ISelectableSettlerRole *self, void *stream);
void CC_THISCALL S4R_ISelectableSettlerRole_SetWord20(game::roles::ISelectableSettlerRole *self, int value);
uint8_t CC_THISCALL S4R_ISelectableSettlerRole_ReturnFalse(game::roles::ISelectableSettlerRole *self);
int CC_THISCALL S4R_ISelectableSettlerRole_ReturnZero(game::roles::ISelectableSettlerRole *self);
uint32_t CC_THISCALL S4R_ISelectableSettlerRole_Flags(game::roles::ISelectableSettlerRole *self);
uint32_t CC_THISCALL S4R_ISelectableSettlerRole_SetFlags(game::roles::ISelectableSettlerRole *self, uint32_t value);
uint32_t CC_THISCALL S4R_ISelectableSettlerRole_AddFlags(game::roles::ISelectableSettlerRole *self, uint32_t bits);
uint32_t CC_THISCALL S4R_ISelectableSettlerRole_ClearFlags(game::roles::ISelectableSettlerRole *self, uint32_t bits);
void CC_THISCALL S4R_ISelectableSettlerRole_SetByKind(game::roles::ISelectableSettlerRole *self, int kind, int value);
uint32_t CC_THISCALL S4R_ISelectableSettlerRole_GetByKind(game::roles::ISelectableSettlerRole *self, int kind);
int CC_THISCALL S4R_ISelectableSettlerRole_AdjustForGoal(game::roles::ISelectableSettlerRole *self, int value);
void CC_THISCALL S4R_ISelectableSettlerRole_ResetBaseVtable(game::roles::ISelectableSettlerRole *self);
game::roles::ISelectableSettlerRole *CC_THISCALL S4R_ISelectableSettlerRole_ScalarDeleting(game::roles::ISelectableSettlerRole *self, unsigned flags);
void CC_THISCALL S4R_ISelectableSettlerRole_Dump(game::roles::ISelectableSettlerRole *self, void *stream); /* 0x452D30 */

#endif
