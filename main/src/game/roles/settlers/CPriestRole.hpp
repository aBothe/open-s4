/* game/roles/settlers/CPriestRole.hpp - the priest settler role (RTTI CPriestRole, vtable 0x5C7E0C, role id 9 = PRIEST), see s4.h.
   Rebuilt: the queue step (virtual slot 9, 0x452490), the logic step (slot 10, 0x4521E0), the event handler (slot 14,
   0x452510), the event assign (slot 11, 0x4520D0), the walker (slot 5, 0x452100), the small slots 0, 2, 3, 18 and 27.
   The stream loader constructor (0x451EC0, CPriestRole::Load, not a vtable slot) is rebuilt; the EH cleanup frame of the
   original (0x5B3634) is not. Also rebuilt: the dump (slot 1, 0x452030).
   Also rebuilt: slot 7 (0x452130, Slot7). Slots 17 and 23 to 26 are the functions of ISelectableSettlerRole (0x5C80DC),
   inherited unchanged; the base functions are those of ISettlerRole. */
#ifndef S4R_CPRIESTROLE_HPP
#define S4R_CPRIESTROLE_HPP

#include "config/MagicConfigTables.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "config/ConfigVariables.hpp"
#include "game/objects/SelectionMark.hpp"
#include "game/roles/settlers/PriestSpellCast.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/tasks/EntityTaskList.hpp"

/* CPriestRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CPriestRole final : public ISelectableSettlerRole {
public:
    CPriestRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CPriestRole(Created);                              /* the factory case PRIEST of CreateRole: the base constructor and an empty task list; selectedSpell is not set, as in the original */
    ~CPriestRole() override { DestroyBody(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CPriestRole::Slot0Value());
    } /* 0 */
    void VirtualDump(msvc6::OStream &stream) override
    {
        this->CPriestRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CPriestRole::WalkRegister(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CPriestRole::MakeWalker(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CPriestRole::Slot7(settler);
    } /* 7 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CPriestRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CPriestRole::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CPriestRole::Assign(reinterpret_cast<game::roles::RoleEvent *>(settler));
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CPriestRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CPriestRole::RoleId());
    } /* 18 */
    int VirtualSelectionMark(game::simulation::ObjectBase *) override
    {
        return static_cast<int>(this->CPriestRole::OwnSelectionMark());
    } /* 27 */

    static uint32_t &GlobalSlot0Value() { return reinterpret_cast<uint32_t &>(::game::persistence::PersistentClassIds::priestRole); } /* the role type id of slot 0 (the global of Slot0Value) */
    static int32_t &SpellRaiseBase() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_SpellCostIncrease); } /* the base of the spell raise in CastSpell (guess) */
    static int32_t &SpellLimitBase() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_SpellCostMaxIncrease); } /* the base of the spell limit in CastSpell (guess) */
    static int32_t &ThresholdValue() { return ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_DefaultSpellRange); }
    /* the dword table at 0x005D78EC: the row pointer of each race (the row holds the spell values; dword 2 + spell) */
    static const uint32_t *RowPointerTable() { return reinterpret_cast<const uint32_t *>(::config::MagicConfigTables::Rows(::config::MagicConfigTables::SpellRadii)); }
    /* the thiscall spell handlers, indexed by spell + 8 * race (dword table at 0x005D79C8) */
    static void *const *SpellHandlerTable() { return reinterpret_cast<void *const *>(0x005D79C8u); }
    /* 0x451E80 (slot 18, thiscall, no arguments; ret 0): the role id of the priest (9) */
    int RoleId() const { return static_cast<int>(game::roles::SettlerRoleId::PRIEST); }

    /* 0x451EA0 (slot 2, thiscall, one argument: the flags; ret 4): the scalar deleting destructor. The base destructor
       (0x451D90) runs, then the object is freed when bit 1 of the flags is set. Returns this. */
    CPriestRole *ScalarDelete(unsigned flags);

    /* 0x451EC0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load).
       ISelectableSettlerRole::Load (0x452CC0) first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the list
       sentinel at +0x34, the count +0x38 = 0, the target +0x3C = -1, the vtable 0x5C7E0C. The version (unsigned) must be 1 or
       2, else the settler exception; version 2 reads the target (int) into +0x3C. Then the count (unsigned) and the entries
       via ReadEntityObject and EntityTaskList::PushBack (the list counts them). The EH cleanup frame of the original
       (0x5B3634) is not rebuilt. */
    CPriestRole &Load(msvc6::IStream &stream);

    /* 0x452030 (slot 1, thiscall, one argument: the stream; ret 4): the debug dump. The base dump ISelectableSettlerRole::Dump
       (0x452D30) first, then ' ' 2 ' ', ' ' the target (int) ' ', ' ' the queue's count (unsigned) ' ', then each entry of
       the queue in order through the entry's own virtual slot 1 (CEntityTask::Write). */
    void Dump(msvc6::OStream &stream);

    /* 0x452490 (slot 9, thiscall, one argument: the settler; ret 4): the queue step. Advances the settler's queue cursor
       (+0x5C, list head +0x58); at the end of the queue the cursor goes to the list's first entry (or 0 without a list) and
       the target is cleared (-1). Then the logic step runs. */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x4521E0 (slot 10, thiscall, one argument: the settler; ret 4): the logic step, the switch on the role's state
       byte +4 (states 7, 10, 14, 16, 17 and 24; the others return) */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* 0x4520D0 (slot 11, thiscall, one argument: the event; ret 4): the event takes the settler id (ev +0x08) into the
       role's word +0x12, sets the event flags 0x32000 and registers the event at the walk (0x526010); the target is cleared */
    void Assign(RoleEvent *ev);

    /* 0x452510 (slot 14, thiscall, two arguments: the settler, the event; ret 8): the event handler (event types 3, 4,
       17, 24 and 25; other types set the settler's flag 0x80000000) */
    void HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev);

    /* 0x452840 (slot 27, thiscall, one argument that is not used; ret 4): returns the priest's selection mark */
    game::simulation::SelectionMark OwnSelectionMark() const { return game::simulation::SelectionMark::Priest; }

    /* 0x4520C0 (slot 3, thiscall, one argument; ret 4): the walk re-registration (0x526010) of the argument */
    void WalkRegister(void *arg);

    /* 0x451E90 (slot 0, thiscall, no arguments; ret 0): the dword at 0x629FE4 (its meaning is not known) */
    uint32_t Slot0Value() const;

    /* 0x452100 (slot 5, thiscall, one argument: the settler; ret 4): creates the settler's walker (0x5257F0 with type 0 and the
       settler's player, the byte at +0x20 shifted by 4), calls its slot 2 (CWalking::SetPosition) with (-1, 0) and returns it.
       The this pointer is not read. */
    void *MakeWalker(game::simulation::ObjectBase *settler);

    /* 0x452130 (slot 7, thiscall, one argument: the settler; ret 4). The role's state byte (+4) selects the case: state 6
       clears the settler's step remaining (+0x45), runs the base step (slot 4) and, when the target (+0x3C) is set and the
       distance from the target position (+0x18) to the settler is greater than the threshold 0x4B6D30(kind, target), runs the
       queue step (slot 9). State 0x10 looks the goal up (GoalTable::Lookup with the settler's kind and type word) and calls the
       settler's slot 28 with (the value, the type word). Other states do nothing. See CPriestRole.cpp */
    void Slot7(game::simulation::ObjectBase *settler);

    /* 0x451D90 (thiscall, no arguments; ret 0; not virtual): the destructor body that the scalar deleting destructor runs first.
       Stores the vtable 0x5C7E0C; unregisters the settler (its id at +0x12) from the walk (0x526040) unless its flag 0x8000 is set;
       when the target (+0x20) is an object of kind Vehicle or VehicleAlt, calls its virtual slot 31 with the settler's id; then
       frees the queue's nodes (operator delete; the size drops by one for each) and its sentinel, clears both, and runs
       ResetBaseVtable (0x452CB0). The EH frame of the original (0x5B3603) is not reproduced: it only cleans up while unwinding. */
    void DestroyBody();

    /* 0x4B6D30 (cdecl, two arguments: the race kind and the index; ret 0): the threshold of the distance check of Slot7 and
       LogicStep. 0x800 for the kind 2 with the index 4 and for the kind 4 with the index 7; else the global int at 0x795068
       (its name is not known) clamped to 5..50 (signed compares). Static. */
    static int32_t Threshold(uint32_t kind, int32_t index);

    /* 0x4B6E50 (cdecl, six arguments; ret 0; static; returns -1 without the mana, 0 when nothing is cast, 1 when the spell is
       cast or sent): casts the priest spell (0..7) of the player at (x, y). id is the casting priest or 0. Flags: 1 free,
       2 half price, 4 no range check, 0x8000000 the race is in bits 24..26, 0x10000000 only send it over the net object. */
    static int32_t CastSpell(int32_t player, int32_t spell, int32_t x, int32_t y, uint32_t flags, int32_t id);

    /* 0x4B7230 (cdecl, two arguments: the race and the spell; ret 0; static). The name is a guess. */
    static int32_t SpellDuration(int32_t race, int32_t spell);

    /* 0x4B71A0 (cdecl, two arguments: the race and the spell; ret 0; static; draws a random number). The name is a guess. */
    static int32_t SpellAmount(int32_t race, int32_t spell);

    /* the role's own fields (from +0x30; +0x18 to +0x2C are the ISettlerRole fields) */
    game::tasks::EntityTaskList queue; /* +0x30: the role's task list */
    int      selectedSpell;   /* +0x3C: the spell chosen for the cast (0 to 7, passed as the spell of CastSpell and Threshold); -1 = none (the constructor sets -1) */
};

/* the class adds fields to ISettlerRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CPriestRole, queue) == 0x30, "queue");
static_assert(offsetof(CPriestRole, selectedSpell) == 0x3C, "selectedSpell");
#pragma clang diagnostic pop
static_assert(sizeof(CPriestRole) == 0x40, "the priest role object is allocated with 0x40 bytes (push 0x40 in 0x45614F)");

}
}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CPriestRole_QueueStep(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CPriestRole_LogicStep(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CPriestRole_Assign(game::roles::settlers::CPriestRole *self, game::roles::RoleEvent *ev);
void CC_THISCALL S4R_CPriestRole_HandleEvent(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
int CC_THISCALL S4R_CPriestRole_RoleId(game::roles::settlers::CPriestRole *self);
game::roles::settlers::CPriestRole *CC_THISCALL S4R_CPriestRole_ScalarDelete(game::roles::settlers::CPriestRole *self, unsigned flags);
uint32_t CC_THISCALL S4R_CPriestRole_Slot0Value(game::roles::settlers::CPriestRole *self);
void CC_THISCALL S4R_CPriestRole_WalkRegister(game::roles::settlers::CPriestRole *self, void *arg);
int CC_THISCALL S4R_CPriestRole_OwnSelectionMark(game::roles::settlers::CPriestRole *self, int unused);
void *CC_THISCALL S4R_CPriestRole_Load(game::roles::settlers::CPriestRole *self, void *stream);
void *CC_THISCALL S4R_CPriestRole_MakeWalker(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler); /* 0x452100, ret 4 */
void CC_THISCALL S4R_CPriestRole_Dump(game::roles::settlers::CPriestRole *self, void *stream); /* 0x452030, ret 4 */
void CC_THISCALL S4R_CPriestRole_Slot7(game::roles::settlers::CPriestRole *self, game::simulation::ObjectBase *settler); /* 0x452130, ret 4 */
void CC_THISCALL S4R_CPriestRole_DestroyBody(game::roles::settlers::CPriestRole *self); /* 0x451D90, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_AffectInArea(game::roles::settlers::PriestSpellCast *self, uint32_t playerMask,
                                                     uint32_t classBits, uint32_t effectBit, int32_t unitEffect,
                                                     int32_t areaEffect); /* 0x4B4DC0, ret 0x14 */
int32_t CC_THISCALL S4R_PriestSpellCast_NoSpell(game::roles::settlers::PriestSpellCast *self); /* 0x4B4ED0, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_CreatePresents(game::roles::settlers::PriestSpellCast *self); /* 0x4B4EE0, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_ConvertGoods(game::roles::settlers::PriestSpellCast *self); /* 0x4B5180, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_ConvertTerrain(game::roles::settlers::PriestSpellCast *self); /* 0x4B5340, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_AddFish(game::roles::settlers::PriestSpellCast *self); /* 0x4B5500, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_MarkOwnUnitsBit21(game::roles::settlers::PriestSpellCast *self); /* 0x4B56E0, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_StrikeWithLightning(game::roles::settlers::PriestSpellCast *self); /* 0x4B5700, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_ConvertEnemySoldiers(game::roles::settlers::PriestSpellCast *self); /* 0x4B5830, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_AddOre(game::roles::settlers::PriestSpellCast *self); /* 0x4B59B0, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_SummonAnimals(game::roles::settlers::PriestSpellCast *self); /* 0x4B5BA0, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_StunEnemies(game::roles::settlers::PriestSpellCast *self); /* 0x4B5D10, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_MarkOwnUnitsBit20(game::roles::settlers::PriestSpellCast *self); /* 0x4B5D30, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_MarkEnemiesBit22(game::roles::settlers::PriestSpellCast *self); /* 0x4B5D50, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_StrikeBuilding(game::roles::settlers::PriestSpellCast *self); /* 0x4B5D70, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_MarkPlants(game::roles::settlers::PriestSpellCast *self); /* 0x4B5EA0, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_TeleportEnemies(game::roles::settlers::PriestSpellCast *self); /* 0x4B5FE0, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_UpgradeSoldiers(game::roles::settlers::PriestSpellCast *self); /* 0x4B6370, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_PlantDecorations(game::roles::settlers::PriestSpellCast *self); /* 0x4B6550, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_UpdateDecoArea(game::roles::settlers::PriestSpellCast *self); /* 0x4B6710, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_TeleportPile(game::roles::settlers::PriestSpellCast *self); /* 0x4B67C0, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_FillMinePiles(game::roles::settlers::PriestSpellCast *self); /* 0x4B6950, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_ShieldMilitaryBuildings(game::roles::settlers::PriestSpellCast *self); /* 0x4B6A40, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_MarkOwnPlayerUnitsBit27(game::roles::settlers::PriestSpellCast *self); /* 0x4B6B00, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_DisarmEnemies(game::roles::settlers::PriestSpellCast *self); /* 0x4B6B30, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_RevealArea(game::roles::settlers::PriestSpellCast *self); /* 0x4B6CF0, ret 0 */
int32_t CC_THISCALL S4R_PriestSpellCast_TurnEnemiesIntoAnimals(game::roles::settlers::PriestSpellCast *self); /* 0x4B6260, ret 0 */
int32_t CC_CDECL S4R_CPriestRole_Threshold(uint32_t kind, int32_t index); /* 0x4B6D30, cdecl, ret 0 */
int32_t CC_CDECL S4R_CPriestRole_CastSpell(int32_t player, int32_t spell, int32_t x, int32_t y, uint32_t flags, int32_t id); /* 0x4B6E50, cdecl, ret 0 */
int32_t CC_CDECL S4R_CPriestRole_SpellDuration(int32_t race, int32_t spell); /* 0x4B7230, cdecl, ret 0 */
int32_t CC_CDECL S4R_CPriestRole_SpellAmount(int32_t race, int32_t spell); /* 0x4B71A0, cdecl, ret 0 */
int32_t *CC_CDECL S4R_PriestSpellCast_GetConvertGoods(uint32_t race, int32_t *source, int32_t *target); /* 0x4B73E0, cdecl, ret 0, eax = target */

#endif
