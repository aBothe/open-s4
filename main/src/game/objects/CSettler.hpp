/* game/objects/CSettler.hpp - the settler object (RTTI CSettler, vtable 0x5C8238), a MovingEntity with the settler's role object.
   The role (an ISettlerRole subclass, see game/roles/) is owned when the byte at +0x60 is set: the destructor then deletes
   it through its virtual slot 2. The walker of the settler is the MovingEntity's walker (+0x54), whose owner flag is the
   byte at +0x50. The creation constructor 0x453180 (with a trace and an SEH frame) stays original; the debug dump (slot 1,
   Write, 0x4538D0) is rebuilt, and so is the draw record (slot 5, FillDrawRecord, 0x4540A0). */
#pragma once

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/DrawRecord.hpp"

namespace game {
namespace roles {
class ISettlerRole;
}
}

namespace game::simulation {

class CSettler : public MovingEntity {
public:
    /* the kinds of the object table that are of this class (CObjectList::Get) */
    static constexpr bool AcceptsKind(ObjectKind kind) { return kind == ObjectKind::Settler; }

    /* the virtual slots, in the order of the exe's vtable 0x5C8238; the others are the base's */
    int SaveClassId() override { return ReturnGlobal62A044(); }                                  /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override { Write(stream); }                     /* 1 */
    void EntitySlot4() override { ReleaseFromWorld(); }                                          /* 4 */
    DrawRecord *UpdateImage() override { return reinterpret_cast<DrawRecord *>(FillDrawRecord()); } /* 5 */
    unsigned ApplyHealing(int amount) override { return AddHealthCapped(amount); }               /* 6 */
    void ApplyDamage(int amount) override { TakeDamage(amount); }                                /* 8 */
    unsigned EntitySlot11() override { return HealthCap(); }                                     /* 11 */
    void EntitySlot17(int first, int second) override { ReleaseKindFlag(first, second); }        /* 17 */
    unsigned EntitySlot18(int value) override { return KindObjectId(value); }                    /* 18 */
    uint32_t ReceiveEvent(void *event) override;                                                 /* 20: 0x471130 */
    unsigned EntitySlot21() override { return RoleSlot23(); }                                    /* 21 */
    unsigned EntitySlot22(int value) override { return RoleSlot24(value); }                      /* 22 */
    unsigned EntitySlot23(int value) override { return RoleSlot25(value); }                      /* 23 */
    unsigned EntitySlot24(int value) override { return RoleSlot26(value); }                      /* 24 */
    void TickLogic() override { LogicUpdate(); }                                                 /* 25 */
    void ReactToEvent(game::tasks::CEntityEvent *event) override                                 /* 27 */
    {
        RoleSlot14ForSettler(static_cast<int>(reinterpret_cast<uintptr_t>(event)));
    }
    void AssignTaskList(game::tasks::EntityTaskList *list, int word) override                    /* 28 */
    {
        SetGoal(list, static_cast<unsigned>(word));
    }
    virtual uint32_t RoleSlot19();                                                               /* 29: 0x4533E0 */
    virtual uint32_t RoleSlot22();                                                               /* 30: 0x453430 */

    /* 0x453490 (thiscall, two arguments: the word for +0x0C, the id; ret 8): the constructor of a settler that is loaded
       from a save. The kind byte (+0x0A) is set to 0 here; the loader sets it. */
    CSettler(uint16_t word0C, int id);

    /* 0x4536F0 (thiscall, one argument: the stream; ret 4): the stream constructor, the reverse of Write.
       MovingEntity::Read, an empty role and a null task first; then the version (must be 1), the word +0x48,
       the index of the current task (only when the word is not 0xFFFF) and the role's kind and record. The task list comes
       from the goal table (the word +0x48, else the type), and the role's slot 3 gets the settler. */
    explicit CSettler(io::stream::TextReader &stream);

    /* 0x453180 (thiscall, seven arguments: x, y, the sub-type word, the player, the owned flag, the role, the id; ret 0x1C):
       the creation constructor that places a settler. The original's order is kept (see CSettler.cpp). */
    CSettler(unsigned x, unsigned y, unsigned subType, unsigned player, uint8_t owned, game::roles::ISettlerRole *newRole, int id);

    /* 0x4534D0 (thiscall, six arguments: x, y, the type index, the owned flag, the role, the id; ret 0x18): the creation
       of a settler with its role. The rebuilt order is the original's; the role's slot 11 gets the settler itself (BUGS.md
       row 142, kept). The original's SEH frame is not reproduced. */
    CSettler(unsigned x, unsigned y, unsigned typeIndex, uint8_t owned, game::roles::ISettlerRole *newRole, int id);

    /* 0x4535E0 (the destructor body; slot 2 is 0x453470): when the role is owned (+0x60 set and the role object non-null)
       its slot 2 runs with 1 (the role is freed); then MovingEntity::Destruct. The original's EH frame (handler 0x5B36E8)
       is not reproduced, as in MovingEntity::Destruct. */
    ~CSettler();
    /* the block goes back to the settler pool (FreeBlock) */
    static void operator delete(void *block) { FreeBlock(block); }

    /* 0x453440 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x62A044 (not named yet) */
    int32_t ReturnGlobal62A044();
    /* the dword at 0x62A044, returned by slot 0 (ReturnGlobal62A044); its meaning is not known yet */
    static int32_t &Global62A044() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::settler); }

    /* 0x454810 (thiscall, no arguments; ret 0; virtual slot 11): the health cap of the settler's type. The byte of the
       table at 0x72E14A (4 bytes per entry) at index 11 * word0C + 770 * (the low nibble of playerAndRace), the same table that
       CreateAndPlace reads. The name is a guess. */
    uint8_t HealthCap();

    /* 0x454510 (thiscall, no arguments; ret 0): virtual slot 25, the settler's work of one tick. Unless flag bit 26 (0x4000000)
       is set: with flag bit 7 set (cleared first) the role's slot 15 gets the settler and its answer ends the tick; then, when
       no event was handled (ConvertEventIntoGoal), the role's slot 6 gets the settler. */
    void LogicUpdate();

    /* 0x453400 (thiscall, one argument; ret 4; virtual slot 22): the role's virtual slot 24 with the argument; returns the
       role's answer (eax, passed through). The names of the role's slots 24, 25 and 26 are guesses (the base returns 0). */
    uint32_t RoleSlot24(int arg);
    /* 0x453410 (thiscall, one argument; ret 4; virtual slot 23): the role's virtual slot 25 with the argument; returns its answer */
    uint32_t RoleSlot25(int arg);
    /* 0x453420 (thiscall, one argument; ret 4; virtual slot 24): the role's virtual slot 26 with the argument; returns its answer */
    uint32_t RoleSlot26(int arg);

    /* 0x453450 (thiscall, one argument; ret 4; virtual slot 27): the role's virtual slot 14 with (the settler, the argument);
       returns the role's answer. The name is a guess. */
    uint32_t RoleSlot14ForSettler(int arg);

    /* the three forwards below (thiscall, no arguments; ret 0) are tail jumps into the role's slot in the exe */
    /* 0x4533E0 (virtual slot 29): the role's virtual slot 19 (0x444AC0 in the base, which sets only al) */
    /* (declared with the virtual slots above) */
    /* 0x453430 (virtual slot 30): the role's virtual slot 22 (0x444AD0 in the base: xor eax, eax) */
    /* 0x4533F0 (virtual slot 21): the role's virtual slot 23 (0x444AE0 in the base; 0x452D90 in CPioneerRole, mov ax, [ecx+2Ch]) */
    uint32_t RoleSlot23();

    /* 0x453FB0 (thiscall, two stack arguments: the goal, a task list (or null), and the word for +0x48; ret 8; void; virtual
       slot 28): the goal setter. Nothing when the flag 0x4000000 (OutOfAction) is set. With a goal: +0x48 gets the word, +0x58
       the list, +0x5C the list's first task (the sentinel's next), and the role's slot 10 (LogicStep) runs. Without one: the
       goal table (0xA32A24) is asked for (the kind = low nibble of playerAndRace, the word = the type), and when it has an answer the
       settler sends its own goal (GoalTable::SendOwnGoal). It is void because the OutOfAction exit leaves eax as the caller
       put it, so no value can be returned there. Callers: Create, and the goal table through slot 28. */
    void SetGoal(game::tasks::EntityTaskList *goal, unsigned word);

    /* 0x454720 (thiscall, two stack arguments: the kind and the value; ret 8; virtual slot 17): the role's virtual slot 20
       with (kind, value). Then, when kind is 0, the flag 0x20 (ObjectFlags::Bit5) is set for a value above 0 and cleared
       otherwise. Returns the role's answer when kind is not 0, else the new flags. The name is a guess. */
    int32_t ReleaseKindFlag(int roleKind, int value);

    /* 0x454760 (thiscall, one argument; ret 4; virtual slot 18): the role's virtual slot 21 with the kind; returns its answer
       (the object id of the kind: 0 none, 0xFFFF no object). The name is a guess. */
    uint32_t KindObjectId(int roleKind);

    /* 0x4539D0 (thiscall, no arguments; ret 0; virtual slot 4): the settler leaves the world. The flag 0x10000000 is cleared and,
       for a type below 0x43 with a zero low nibble in the flags and bit 15 clear, set again. Then: the walk is released
       (0x526040, when the list link is not 0xFFFF), the logic update is released (0x476940 with logicUpdateSlot and the id),
       and the role's slot 16 gets (the settler, -1). For a type below 0x43 the event path runs when the flags allow it (a low
       nibble of zero needs the role's slot 18 to answer 0x12; bit 8 must be set): a random count of 1, 2 or 3 goes to the
       event manager's sender (0xA32A28, its +0x24 object, slot 5) with the cell, 0x29 and the owner. Last, the settler is released
       from the settler manager by its id (0x455570, CSettlers::ReleaseById). Returns the flags with 0x10000000 cleared. The name is a
       guess. */
    ObjectFlags ReleaseFromWorld();

    /* 0x454790 (thiscall, one argument: the amount of the hit; ret 4): virtual slot 8, the settler's damage. The role's
       virtual slot 17 (ISelectableSettlerRole::AdjustForGoal, 0x452DF0) turns the amount into the damage, which
       ObjectBase::SubHealth takes from the settler's health. Called by the fight (the caller is not rebuilt yet). */
    void TakeDamage(int amount);

    /* 0x4547B0 (thiscall, one argument: the amount; ret 4; returns the health): virtual slot 6, the settler's override of
       ObjectBase::AddHealth (0x472890, the base). The cap is HealthCap(). Unless the amount is negative, the sum of the health
       (+0x21) and the amount is stored and returned when it is at most the cap. Otherwise (a negative amount, or a sum above the
       cap) the health becomes the cap, and the cap is returned. The original tests the sign with `jl`, so the negative case
       takes the cap branch; kept as it is. The name is a guess. */
    unsigned AddHealthCapped(int amount);

    /* 0x4546F0 (thiscall, one stack argument; ret 4): an empty body; the argument is not read. Owner by its neighbours (TakeDamage
       0x454790 and AddHealthCapped 0x4547B0 are settler methods); the name only says it is a no-op. */
    void NoOpWithOneArgument(uint32_t unusedA);

    /* 0x454770 (thiscall, no arguments; ret 0): loads the role at +0x64 into ecx and calls 0x459770 on it with the argument 3
       (its ret 4 pops the argument). The name says what it forwards; the purpose of the role method is not known. */
    void ForwardToRoleWithArgument3();

    /* 0x454780 (thiscall, no arguments; ret 0): the same as ForwardToRoleWithArgument3 with the argument 4. */
    void ForwardToRoleWithArgument4();

    /* 0x453AF0 (thiscall, two stack arguments: the owned flag and the role, an auto_ptr by value; ret 8; void): the
       settler's change to a flee role. The role (+0x60 owned flag, +0x64 pointer) and the +0x50 auto_ptr are assigned as
       MSVC6 auto_ptr operator= does; the new role's slot 11 gets the settler, then its slot 5 makes the task object that
       goes into +0x50. The SEH frame of the original (handler 0x5B3740) guards only temporaries whose owned flags are
       cleared on every path, so no cleanup runs and it is not reproduced. */
    void AssignFleeRole(unsigned ownsArg, game::roles::ISettlerRole *roleArg);

    /* 0x4540A0 (thiscall, no arguments; ret 0; virtual slot 5): the settler's draw record. Runs the role's WalkStep, then
       fills the record at 0x732C98 (GfxGetSettlerImage) and the draw globals (see CSettler.cpp); returns 0x732C98, or 0
       (nothing written) when the flags do not pass the gate. */
    uintptr_t *FillDrawRecord();

    /* 0x4544B0 (thiscall, one stack argument: the target image record; ret 4; returns eax, which is the flags word when the settler
       is not visible (bit 0x100 clear) and else the truncated role float at +0x28). Runs the role's WalkStep on the settler first.
       When visible: the settler's image (0x585F20 on the global at 0xA32A1C: the race, the gfx job word, the frame byte and the
       heading byte) and the two words +8 and +0xC of the record from the role's walk floats (see CSettler.cpp). Called on objects
       of the shared table, which are settlers (the role at +0x64 is an ISettlerRole). */
    __attribute__((noinline)) uint32_t StoreTargetImage(game::simulation::DrawRecord::TargetImage *out);

    /* 0x4538D0 (thiscall, one argument: the stream; ret 4; virtual slot 1, the object's Save): a debug dump. MovingEntity::Write
       first, then ' ' 1 ' ', then ' ' word48 ' ' (the word +0x48 as a signed short). When word48 is not 0xFFFF: ' ' index ' ', the
       index being the position of the task +0x5C in the task list +0x58 (the nodes counted as a byte before the task; the list's
       size when the task is not in it). Then ' ' kind ' ' with the role's slot 18 (a byte; 0x17 becomes 0x18 when the role's
       slot 33 answers nonzero), and last the role's slot 1 with the stream. The eax left at the exit is the one of that slot 1
       call, as in the original. The name is a guess. */
    void Write(io::stream::TextWriter &stream);

    /* 0x4536B0 (cdecl, one argument: the block; ret 0): the settler pool's free. The pool at 0x72C450 has the BlockPool
       layout; with its debug flag the block is checked first (0x588910, kept original), then it goes to the free head. */
    static void FreeBlock(void *block);

    /* 0x453640 (cdecl, one argument: the size; ret 0; returns the block): the settler pool's alloc (the size check of the
       original is not reproduced; see CSettler.cpp) */
    static void *AllocBlock(int size);

    /* 0x453C50 (thiscall, three arguments: the new type, two byte flags; ret 0xC): the settler's change to another type.
       Nothing when OutOfAction is set, outside an eco sector or in another player's sector. A change to type 1 first puts
       the old type's tool (the table byte +0x05) down nearby. The settler is taken out of the counts, gets the new type,
       its flags and a new role (the CHJBRole for the cheat's first settler of type 0x2C), and is counted again. With
       sendGoal it sends its own goal; with addToSector (and class 0) it goes into the sector's list of the type. Last the
       health becomes the new type's cap and the AI manager gets event 0x16 (player, id, new type << 16 | old type). The
       name is a guess. */
    void ChangeType(unsigned newType, uint8_t sendGoal, uint8_t addToSector);

    /* 0x453F20 (thiscall, two stack arguments: the new type and the building id; ret 8; void). Nothing when OutOfAction is set.
       Otherwise ChangeType(newType, sendGoal 1, addToSector 0), then the role's slot 12 (CallSetWord20) gets the building id (the
       role is read after the change: the change can give a new role), then the settler gets the CEntityEvent {0x5C2524, event 1,
       type 0, data0 = building id, 0, 0} through its vtable slot 20. No caller is in the image (no call, vtable slot or immediate
       refers to 0x453F20), so the name is a guess and eax at exit is not used. The original's EH frame (FuncInfo 0x60FE00) has one
       unwind action (0x5B3770: store the event's vtable, 0x41A220) and nothing runs on the normal path: not reproduced. */
    void ChangeTypeForBuilding(unsigned newType, unsigned buildingId);

    uint8_t roleOwned;                /* +0x60: nonzero when the role object belongs to the settler (freed with it) */
    game::roles::ISettlerRole *role;   /* +0x64: the settler's role object (its vtable is the role's class) */
};

static_assert(offsetof(CSettler, roleOwned) == 0x60, "roleOwned");
static_assert(offsetof(CSettler, role) == 0x64, "role");

}

/* the hook entries (thiscall unless noted) */
void CC_THISCALL S4R_CSettler_ChangeType(game::simulation::CSettler *self, unsigned newType, unsigned sendGoal, unsigned addToSector); /* 0x453C50 (ret 0xC) */
void CC_THISCALL S4R_CSettler_ChangeTypeForBuilding(game::simulation::CSettler *self, unsigned newType, unsigned buildingId); /* 0x453F20 (ret 8) */
game::simulation::CSettler *CC_THISCALL S4R_CSettler_ConstructForLoad(game::simulation::CSettler *self, unsigned word0C, int id);
void CC_THISCALL S4R_CSettler_Destruct(game::simulation::CSettler *self);
game::simulation::CSettler *CC_THISCALL S4R_CSettler_ConstructFromStream(game::simulation::CSettler *self, io::stream::TextReader *stream); /* 0x4536F0 (ret 4) */
game::simulation::CSettler *CC_THISCALL S4R_CSettler_ScalarDeleting(game::simulation::CSettler *self, unsigned flags);
game::simulation::CSettler *CC_THISCALL S4R_CSettler_Create(game::simulation::CSettler *self, unsigned x, unsigned y, unsigned typeIndex, unsigned owned, game::roles::ISettlerRole *role, int id);
game::simulation::CSettler *CC_THISCALL S4R_CSettler_CreateAndPlace(game::simulation::CSettler *self, unsigned x, unsigned y, unsigned subType, unsigned player, unsigned owned, game::roles::ISettlerRole *role, int id);
void CC_CDECL S4R_CSettler_FreeBlock(void *block);
void CC_THISCALL S4R_CSettler_LogicUpdate(game::simulation::CSettler *self);
uint32_t CC_THISCALL S4R_CSettler_RoleSlot24(game::simulation::CSettler *self, int arg); /* 0x453400 */
uint32_t CC_THISCALL S4R_CSettler_RoleSlot25(game::simulation::CSettler *self, int arg); /* 0x453410 */
uint32_t CC_THISCALL S4R_CSettler_RoleSlot26(game::simulation::CSettler *self, int arg); /* 0x453420 */
uint32_t CC_THISCALL S4R_CSettler_RoleSlot14ForSettler(game::simulation::CSettler *self, int arg); /* 0x453450 */
uint32_t CC_THISCALL S4R_CSettler_RoleSlot19(game::simulation::CSettler *self); /* 0x4533E0 (slot 29) */
uint32_t CC_THISCALL S4R_CSettler_RoleSlot22(game::simulation::CSettler *self); /* 0x453430 (slot 30) */
uint32_t CC_THISCALL S4R_CSettler_RoleSlot23(game::simulation::CSettler *self); /* 0x4533F0 (slot 21) */
void CC_THISCALL S4R_CSettler_SetGoal(game::simulation::CSettler *self, game::tasks::EntityTaskList *goal, unsigned word); /* 0x453FB0 */
int32_t CC_THISCALL S4R_CSettler_ReleaseKindFlag(game::simulation::CSettler *self, int roleKind, int value); /* 0x454720 */
uint32_t CC_THISCALL S4R_CSettler_KindObjectId(game::simulation::CSettler *self, int roleKind); /* 0x454760 */
game::simulation::ObjectFlags CC_THISCALL S4R_CSettler_ReleaseFromWorld(game::simulation::CSettler *self); /* 0x4539D0 */
int32_t CC_THISCALL S4R_CSettler_ReturnGlobal62A044(game::simulation::CSettler *self);
int32_t CC_THISCALL S4R_CSettler_HealthCap(game::simulation::CSettler *self);
void CC_THISCALL S4R_CSettler_TakeDamage(game::simulation::CSettler *self, int amount);
void CC_THISCALL S4R_CSettler_Write(game::simulation::CSettler *self, io::stream::TextWriter *stream); /* 0x4538D0 */
unsigned CC_THISCALL S4R_CSettler_AddHealthCapped(game::simulation::CSettler *self, int amount); /* 0x4547B0 */
void CC_THISCALL S4R_CSettler_NoOpWithOneArgument(game::simulation::CSettler *self, uint32_t unusedA); /* 0x4546F0 (ret 4) */
void CC_THISCALL S4R_CSettler_ForwardToRoleWithArgument3(game::simulation::CSettler *self); /* 0x454770 (ret 0) */
void CC_THISCALL S4R_CSettler_ForwardToRoleWithArgument4(game::simulation::CSettler *self); /* 0x454780 (ret 0) */
void CC_THISCALL S4R_CSettler_AssignFleeRole(game::simulation::CSettler *self, unsigned ownsArg, game::roles::ISettlerRole *roleArg);
void *CC_CDECL S4R_CSettler_AllocBlock(int size);
uintptr_t *CC_THISCALL S4R_CSettler_FillDrawRecord(game::simulation::CSettler *self); /* 0x4540A0 (slot 5) */
uint32_t CC_THISCALL S4R_CSettler_StoreTargetImage(game::simulation::CSettler *self, game::simulation::DrawRecord::TargetImage *out); /* 0x4544B0 (ret 4) */
