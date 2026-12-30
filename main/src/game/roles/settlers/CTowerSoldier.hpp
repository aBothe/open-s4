/* game/roles/settlers/CTowerSoldier.hpp - the tower soldier's settler role (RTTI CTowerSoldier, vtable 0x5C9A1C).
   Derives from ISettlerRole (0x30 bytes). The stream constructor reads four bytes (+0x2C to +0x2F) and a dword (+0x30). Rebuilt: the default constructor 0x45E820 (Construct), the stream constructor 0x45E8B0 (Load) and the scalar deleting destructor 0x45E880.
   The other CTowerSoldier functions (0x45E850 to 0x45F580, except 0x45F540 SetAssignment) are not rebuilt yet. */
#ifndef S4R_CTOWERSOLDIER_HPP
#define S4R_CTOWERSOLDIER_HPP

#include "game/RingStepTable.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "msvc6.h"
#include "game/roles/SettlerRoleId.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/map/MapPosition.hpp"
#include "game/movement/CWalking.hpp"

/* CTowerSoldier.cpp */

namespace game {
namespace roles {
namespace settlers {

class CTowerSoldier final : public ISettlerRole {
public:
    CTowerSoldier() {}                                   /* the load path: the loaders fill the fields */
    explicit CTowerSoldier(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CTowerSoldier::TypeId());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CTowerSoldier::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CTowerSoldier::Slot3(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CTowerSoldier::CreateWalk(settler);
    } /* 5 */
    void VirtualStepTarget(game::simulation::ObjectBase *settler) override
    {
        this->CTowerSoldier::Slot6(settler);
    } /* 6 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CTowerSoldier::Slot7(settler);
    } /* 7 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CTowerSoldier::ReleaseStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CTowerSoldier::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CTowerSoldier::Reset(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CTowerSoldier::ConvertEventIntoGoal(settler, static_cast<const uint8_t *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CTowerSoldier::Release(settler, value);
    } /* 16 */
    int VirtualAdjustValue(int value) override
    {
        this->CTowerSoldier::Slot17(value);
        return static_cast<int>(lastEventTick); /* the original leaves the tick in eax */
    } /* 17 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CTowerSoldier::Kind());
    } /* 18 */

    static uint32_t &RivalFirstWord() { return GAME_VAR(uint32_t, ::game::RingStepTable::Bytes(0x08u)); } /* the first word of the rival range in FindRivalTarget (guess) */
    static uint16_t &RivalLastWord() { return GAME_VAR(uint16_t, ::game::RingStepTable::Bytes(0x56u)); } /* the last word of the rival range in FindRivalTarget (guess) */
    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::towerSoldier; }
    /* 0x45E8B0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor. ISettlerRole::Load
       (0x458710) first, then the vtable 0x5C9A1C at +0x00; the version (unsigned) must be 1, else the settler exception
       (ThrowSettlerLoadError); then the bytes +0x2C, +0x2D, +0x2E and +0x2F (each a 16-bit read, low byte kept) and the
       dword +0x30 (unsigned). */
    CTowerSoldier &Load(io::stream::TextReader &stream);

    /* 0x45E880 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. The base
       destructor 0x45E8A0 stores the ISettlerRole vtable (0x5C67A8) at +0x00; with bit 0 of the flags the object is
       freed with game_delete. */
    CTowerSoldier *ScalarDelete(unsigned flags);

    /* 0x45E820 (thiscall, no arguments; ret 0; returns this): the default constructor. ISettlerRole::Construct (0x4586C0)
       first, then the vtable 0x5C9A1C at +0x00; the bytes +0x2C to +0x2F and the dword +0x30 become 0. */
    CTowerSoldier *Construct();

    /* 0x45E870 (virtual slot 0, thiscall, no arguments; ret 0): the type id, the global at 0x62C0C0 (read at each call) */
    int TypeId();

    /* 0x45E850 (virtual slot 7, thiscall, one argument: the target object; ret 4): empty in the original (a bare ret 4) */
    void Slot7(game::simulation::ObjectBase *target);

    /* 0x45E860 (virtual slot 18, thiscall, no arguments; ret 0): the kind, the constant 0x16 */
    game::roles::SettlerRoleId Kind();

    /* 0x45EA60 (virtual slot 3, thiscall, one argument: the settler; ret 4): empty in the original */
    /* 0x45E990 (virtual slot 1, thiscall, one argument: the stream; ret 4): the debug dump. The base dump (0x458920) runs
       first, then " 1 " (the version), then the bytes +0x2C to +0x2F as ints and the dword +0x30 as unsigned, each
       surrounded by spaces. */
    void Dump(io::stream::TextWriter &stream);

    /* 0x45EAC0 (virtual slot 10, thiscall, one argument: the settler; ret 4): the logic step. The cursor (+0x5C plus 8)
       goes to SetCursor; state 16 sets the settler's task to byte +0x06, state 17 to 1. */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* 0x45EF60 (thiscall, two arguments: the settler, the position of the settler; ret 8): the nearest walker cell of
       the settler's owner around pos (0x51D150, the original). When there is one, word +0x22 gets the id of the object
       there when its kind (+0x0A) is 1 (else 0) and the settler's byte +0x44 gets the direction of the cell from the
       settler (HexSector). Returns true when a cell was found. */
    bool FindWalkerTarget(game::simulation::ObjectBase *settler, game::map::MapPosition pos);

    /* 0x45F030 (virtual slot 14, thiscall, two arguments: the settler and the event (the event id at +4, its position at
       +0x10); ret 8): converts the event into a goal. The event id minus 7 selects a case through the byte table at
       0x45F21C (events 7 and 9: the goal of the settler's kind; 15: the walker cell found by FindWalkerTarget, else the
       role state is kept and the function returns; 25: the walker report; other events: the settler's task unless its
       state bit 29 is set, after the log 0x4F69B0). Sends: 0x4F69B0 (the log), settler virtual slot 28 (the goal), the
       dispatcher's virtual slot 11 at 0x65F01C (the common tail), all at their original addresses. */
    void ConvertEventIntoGoal(game::simulation::ObjectBase *settler, const uint8_t *event);

    void Slot3(game::simulation::ObjectBase *settler);

    /* 0x45EA70 (virtual slot 11, thiscall, one argument: the settler; ret 4): the reset. The role's word +0x12 takes the
       settler's id (+0x08), the settler's byte +0x46 becomes 10, and the role's bytes +0x2C, +0x2D and +0x2E become 0 */
    void Reset(game::simulation::ObjectBase *settler);

    /* 0x45EEF0 (virtual slot 16, thiscall, two arguments: the settler, the value; ret 8; returns false): when the role's
       word +0x20 (the target object's id) is not 0, the target's role (its +0x58 pointer) gets the settler's id through its
       virtual slot 20, then the word +0x20 becomes 0. The value is not read. Bug of the original kept: a target id without
       an object crashes (the role is read from a null object). */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x45F580 (virtual slot 17, thiscall, one argument; ret 4): the dword +0x20 of the object at the global 0xA32A04 is
       copied to the role's +0x30 (lastEventTick). The argument is not read. */
    void Slot17(int unused);

    /* 0x45F540 (thiscall, three arguments: the index (byte), the mode (dword), the flag (byte); ret 0xC): the index goes to the
       byte +0x2C, the low byte of the mode to +0x2D and the flag to +0x2E; then lastEventTick becomes 0, or, when the mode is 3, the
       clock's tick (the same value as Slot17). Returns eax: the mode for the other modes, the clock object's pointer for mode 3.
       The original calls it on any settler role; CMilitaryBuildingRole::AssignSlot passes a tower soldier's role (the one
       whose +0x30 field exists). */
    uint32_t SetAssignment(uint8_t index, uint32_t mode, uint8_t flag);

    /* 0x45EEA0 (virtual slot 9, thiscall, one argument: the settler; ret 4): the release step on the settler's +0x5C
       cursor (the same as CSlaveRole::ReleaseStep): the cursor moves to the next node; when that equals the node at the
       record's +4, the cursor is set to the node after it (0 when the settler's record at +0x58 is 0); then the logic step
       (virtual slot 10) runs */
    void ReleaseStep(game::simulation::ObjectBase *settler);

    /* 0x45EA90 (virtual slot 5, thiscall, one argument: the settler; ret 4; returns the walk): a new walk of the settler's
       kind (byte +0x20 >> 4), positioned at (-1, 0). The same as CSlaveRole::CreateWalk. */
    game::movement::CWalking *CreateWalk(game::simulation::ObjectBase *settler);

    /* 0x45EB00 (virtual slot 6, thiscall, one argument: the settler; ret 4): the state machine of the role. State 16 with a
       target (word +0x22, flag 0x2000000 at its +0x14) sends the value of the settler's building table to the target
       (virtual slot 7) and, when the target belongs to the local player, adds an alert (AlertSlots::Add), then stores the
       tick in +0x30. State 16 and 17 switch on the byte +0x2D: 0 does nothing, 1 takes a neighbour building (else the
       rival case), 2 takes a rival target, 3 takes a building or a walker cell after a delay (lastEventTick + 45 ticks). Other
       values, and the default, send the settler its own goal (state 16) or a random task (state 17). Bug of the original
       kept: the object of word +0x20 is read without a null check. */
    void Slot6(game::simulation::ObjectBase *settler);

    /* 0x45EF30 (thiscall, one argument: the settler; ret 4): word +0x22 is cleared, then the role of the object at word
       +0x20 (its +0x58 pointer) gets the settler's word +8 through its virtual slot 19. */
    void NotifyTargetRole(game::simulation::ObjectBase *settler);

    /* 0x45F000 (thiscall, one argument: the settler; ret 4): when FindWalkerTarget finds a walker cell for the settler's
       position, the virtual slot 9 (ReleaseStep) runs with the settler; otherwise NotifyTargetRole runs. */
    void WalkOrNotify(game::simulation::ObjectBase *settler);

    uint32_t lastEventTick;   /* +0x30 (the first field of the class itself; the base is 0x30 bytes): unsigned, read by the stream constructor */
};

static_assert(sizeof(ISettlerRole) == 0x30, "the base is 0x30 bytes");
static_assert(offsetof(CTowerSoldier, lastEventTick) == 0x30, "CTowerSoldier lastEventTick");

/* 0x45F230 (cdecl, two arguments: the player index, the position (x in the low word, y in the high word, signed); ret: the
   id of the object found, or 0). Used by the tower soldier's state machine (slot 6) and slot 14. The name is a guess from
   the use. */
int FindNeighbourBuilding(int player, uint32_t pos);

/* 0x45F320 (cdecl, two arguments: the group, the position (x low word, y high word, signed); ret 0): the target of the
   tower soldiers for a group (see the source for the three searches). The name is a guess from the use. */
int FindRivalTarget(int group, map::MapPosition pos);

} /* namespace settlers */
} /* namespace roles */
} /* namespace game */

/* hook thunks (GameStart.cpp) */
game::roles::settlers::CTowerSoldier *CC_THISCALL S4R_CTowerSoldier_ScalarDelete(game::roles::settlers::CTowerSoldier *self, unsigned flags);
void *CC_THISCALL S4R_CTowerSoldier_Load(game::roles::settlers::CTowerSoldier *self, void *stream);
int CC_THISCALL S4R_CTowerSoldier_TypeId(game::roles::settlers::CTowerSoldier *self);
void CC_THISCALL S4R_CTowerSoldier_Slot7(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *target);
int CC_THISCALL S4R_CTowerSoldier_Kind(game::roles::settlers::CTowerSoldier *self);
uint8_t CC_THISCALL S4R_CTowerSoldier_Release(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, int value);
void CC_THISCALL S4R_CTowerSoldier_Slot17(game::roles::settlers::CTowerSoldier *self, int unused);
void CC_THISCALL S4R_CTowerSoldier_ReleaseStep(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler);
uint32_t CC_THISCALL S4R_CTowerSoldier_SetAssignment(game::roles::settlers::CTowerSoldier *self, uint8_t index, uint32_t mode, uint8_t flag); /* 0x45F540 (ret 0xC) */
int CC_CDECL S4R_FindNeighbourBuilding(int player, uint32_t pos);
int CC_CDECL S4R_FindRivalTarget(int group, uint32_t pos);
void CC_THISCALL S4R_CTowerSoldier_Dump(game::roles::settlers::CTowerSoldier *self, void *stream);
void CC_THISCALL S4R_CTowerSoldier_LogicStep(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CTowerSoldier_Slot14(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, const uint8_t *event);
uint8_t CC_THISCALL S4R_CTowerSoldier_FindWalkerTarget(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, int pos);
void CC_THISCALL S4R_CTowerSoldier_Slot3(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CTowerSoldier_Reset(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler);
game::movement::CWalking *CC_THISCALL S4R_CTowerSoldier_CreateWalk(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CTowerSoldier_Slot6(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CTowerSoldier_NotifyTargetRole(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CTowerSoldier_WalkOrNotify(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler);
game::roles::settlers::CTowerSoldier *CC_THISCALL S4R_CTowerSoldier_Construct(game::roles::settlers::CTowerSoldier *self);

#endif /* S4R_CTOWERSOLDIER_HPP */
