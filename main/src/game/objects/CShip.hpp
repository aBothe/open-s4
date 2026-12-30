/* game/objects/CShip.hpp - the ship base of the map (vtable 0x5CA4E4; the transport and the ferry ship derive from it, and it from CVehicle).
   Its step 0x467600 is the shared ship step: two flags of the game (bytes 0x794C02 and 0x794BCC) run the helper 0x470E50 (not
   rebuilt) first; the helper 0x46A020 (not rebuilt) runs next. A ship with a non-zero byte at +0x65 runs its virtual slot 46 (vtable
   +0xB8, not named yet); otherwise the sprite of the ship is drawn through the graphics object at 0xA32A1C (resources::CGfxManager, the
   rebuilt GfxGetImage30) and the globals 0x732F60..0x732F65, 0x732CAE, 0x732CAC and 0x732CF4 are set from the ship's fields.
   The step returns 0x732C98. The layout of the ship's own fields is not decoded; the offsets are named by their use in the step. */
#ifndef S4R_CSHIP_HPP
#define S4R_CSHIP_HPP

#include "msvc6.h"
#include "game/objects/DrawRecord.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/tasks/CEntityEvent.hpp"

namespace game::simulation {

class CShip : public CVehicle {
public:
    /* The constructors, 0x467400 and 0x467510. */
    CShip(int32_t x, int32_t y, uint32_t player, uint32_t id, uint32_t type, int32_t heading, uint32_t finished);
    explicit CShip(io::stream::TextReader &stream);

    /* The virtual table 0x5CA4E4: what it changes of CVehicle's. The destructor is CVehicle's (0x467500 is a jump to it). */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;      /* 1: 0x4675A0 */
    DrawRecord *UpdateImage() override;                          /* 5: 0x467600 */
    void VirtualStepWalk() override;                             /* 36: 0x467730 */
    void VirtualSlot37(uint32_t argument) override;              /* 37: 0x4674C0 */
    void VirtualSlot38() override;                               /* 38: 0x4674D0 */
    void VirtualApplyCurrentRecord() override;                   /* 47: 0x4677B0 */
    void VirtualRegisterCell(uint32_t position) override;        /* 49: 0x467BC0 */
    void VirtualUnregisterCell(uint32_t position) override;      /* 50: 0x467C00 */
    void VirtualMove(uint32_t argument) override;                /* 54: 0x4678C0 */

    /* 0x731EF4 (byte): the ship's event flags, or'ed in by the ship events (shared with CCart and CVehicle) */
    static uint8_t &EventFlag() { static uint8_t flag; return flag; }
    /* 0x467600 (thiscall, no arguments; ret 0): the shared ship step, virtual slot of CShip 0x5CA4E4 (not known; called by the
       ship's own slot 5). Returns 0x732C98. */
    DrawRecord *StepAndDraw();

    /* 0x4677B0 (thiscall, no arguments; ret 0): virtual slot 47 of CShip 0x5CA4E4 and of CFerryShip 0x5CA328 (the base
       CVehicle slot is pure). The record at the index byte +0x6C (1-based, in the 24-byte table whose first entry is at +0x8C)
       goes to ApplyRecord. With no record, slot 36 runs. Otherwise the kind byte +0x67 (6..36) selects: kinds 6 and 7 walk
       the walker (+0x54, slot 2) to the record's position (y << 16) + x, after the kind byte is set from the type's +0x24;
       kind 8 first copies this's position into the record when one of its words is negative; kind 17 runs slot 36 only;
       kind 36 clears the flag 0x100 of field14 and calls 0x46C350 with the id (no slot 36); other kinds apply the null
       record (ApplyRecord(null)) and run slot 36. */
    void ApplyCurrentRecord();

    /* 0x467730 (thiscall, no arguments; ret 0; CShip vtable slot 36): a timer at +0xA4 (an int) is stamped with the clock
       (the dword at +0x20 of the object at 0xA32A04) every 20 units: then CVehicle::FindNearbyMarkedObject runs and a found id
       goes to AddHealthStep. The kind byte (+0x67) then picks the walker work: 6 (slot 3 of the walker) and 0x11 (slot 4)
       feed AdvanceWalkResult with 0; 0x1B runs StepRecordRing. See CShip.cpp. The name is a guess from the behaviour. */
    void StepTimerAndWalker();

    /* 0x467500 (thiscall; ret 0): the destructor. The vtable is set to CShip 0x5CA4E4 by the compiler; the base destructor
       0x469250 (CVehicle, not rebuilt) finishes the object. A plain member, not a C++ destructor, while CShip writes the exe's
       vtables: a C++ destructor would store a vtable of the DLL and run the destructors of IAnimatedEntity and ObjectBase
       after the base body. */
    void DestroyShip() noexcept(false);

    /* 0x467510 (thiscall, one argument: the stream; ret 4): the load constructor of a ship from a save. The base load 0x469300
       (CVehicle, not rebuilt) runs first, then the vtable CShip 0x5CA4E4, the version (must be 1, else the invalid-map
       exception of the original is thrown) and one int at +0xA4. */

    /* 0x4675A0 (thiscall, one argument: the stream; ret 4): the save side of the ship. The base writer 0x469610 (CVehicle,
       not rebuilt) runs first; then the fields as ' ' 1 ' ' (the int at +0xA4) ' ', the mirror of ConstructForLoad
       (version 1, then the int). Its throw is not part of the write. */
    void Write(io::stream::TextWriter &stream);

    /* 0x4674C0 (thiscall, one argument: ignored; ret 4; CShip vtable slot 37): an empty slot of the ship (the transport ship
       shares the same slot function pattern in its own table; the name is a guess). */
    void NoOp37(uint32_t arg);

    /* 0x4674D0 (thiscall, no arguments; ret; CShip vtable slot 38): an empty slot of the ship, the bare return that sits
       just before the deleting destructor 0x4674E0. The name is a guess. */
    void NoOp38();

    /* 0x46A8F0 (thiscall, one argument: the event; ret 4; CShip vtable slot 27). Event 0xD runs the helper 0x46A520 with
       (data1, data2, data0). Event 0x11 of type 0xD runs it with (x, y, data0), x the low word of data1 and y the high word.
       The helper gets this in ecx, as the original does. Each result byte is ORed into the global bool 0x731EF4. Other events
       do nothing. The name is a guess; the CEntityEvent header calls this slot ConvertEventIntoGoal, but this override returns nothing. */
    void HandleEvent(const game::tasks::CEntityEvent *ev);

    /* 0x467BC0 (thiscall, one argument: the packed position; ret 4; CShip vtable slot 49, shared with the transport ship): registers
       the position with CShipSearch::RegisterAndMark, then stores the object's id (the word at +8) in the cell's id table (0x681E08)
       at the index y * width + x. The name is a guess. */
    void RegisterCellAndSetId(uint32_t pos);

    /* 0x467C00 (thiscall, one argument: the packed position; ret 4; CShip vtable slot 50, shared with the transport ship): removes
       the position with CShipSearch::RemoveAndRecompute, sets the cell's id word to 0, then, when the object's player (the high
       nibble of the byte at +0x20) is the local player (0x7D2080), shows text message 0x9A7 at the object's own position (+0x18).
       The name is a guess. */
    void UnregisterCellAndClearId(uint32_t pos);

    /* 0x4678C0 (thiscall, one argument: the direction byte; ret 4; CShip vtable slot 54): moves the ship to the neighbour cell
       in direction arg & 0xF (directions 6 and up only write the byte). The walker (+0x54) must accept the cell through its
       virtual slots 5 and 6, and CShipSearch::RemoveAndRegister must take the move. On success the cell ids change, the
       heading turns when it differs, the position is set, the step byte (+0x45) is cleared and the registry is updated at
       the old position. Every failure writes the argument byte to +0x64; a refused registry move ORs 0x88 first. The name
       is a guess. */
    void MoveToNeighbour(uint32_t arg);

    /* 0x467400 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the ship constructor. CVehicle::ConstructCreated
       (0x468F60) runs first with the seven arguments; then timerA4 is 0, the vtable 0x5CA4E4 goes to +0, RegisterCellAndSetId
       (0x467BC0) runs on the packed position (+0x18). When the low byte of finished is 0: the CWalking registration (0x526010, cdecl,
       this), QueueWalkTasks (0x46A520, low word, signed high word, 0) on the position, and ApplyCurrentRecord (0x4677B0). The argument
       names follow ConstructCreated; the derived ship constructors pass their own names. */

    uint32_t timerA4;   /* +0xA4: the tick of the last search for a marked object */
};
static_assert(offsetof(CShip, timerA4) == 0xA4, "timerA4");
static_assert(sizeof(CShip) == 0xA8, "the ship part is 0xA8 bytes");

}

/* the hook entries (thiscall) */
game::simulation::DrawRecord *CC_THISCALL S4R_CShip_StepAndDraw(game::simulation::CShip *self);
void CC_THISCALL S4R_CShip_ApplyCurrentRecord(game::simulation::CShip *self);
void CC_THISCALL S4R_CShip_StepTimerAndWalker(game::simulation::CShip *self);
game::simulation::CShip *CC_THISCALL S4R_CShip_ConstructForLoad(game::simulation::CShip *self, io::stream::TextReader *stream);
game::simulation::CShip *CC_THISCALL S4R_CShip_Construct(game::simulation::CShip *self, int32_t x, int32_t y, uint32_t player, uint32_t id,
                                                         uint32_t type, int32_t heading, uint32_t finished); /* 0x467400 (thiscall, ret 0x1C) */
void CC_THISCALL S4R_CShip_Write(game::simulation::CShip *self, io::stream::TextWriter *stream);
void CC_THISCALL S4R_CShip_Dtor(game::simulation::CShip *self);
void CC_THISCALL S4R_CShip_NoOp37(game::simulation::CShip *self, uint32_t arg);
void CC_THISCALL S4R_CShip_NoOp38(game::simulation::CShip *self);
void CC_THISCALL S4R_CShip_HandleEvent(game::simulation::CShip *self, const game::tasks::CEntityEvent *ev);
void CC_THISCALL S4R_CShip_RegisterCellAndSetId(game::simulation::CShip *self, uint32_t pos);
void CC_THISCALL S4R_CShip_UnregisterCellAndClearId(game::simulation::CShip *self, uint32_t pos);
void CC_THISCALL S4R_CShip_MoveToNeighbour(game::simulation::CShip *self, uint32_t arg);
/* 0x4674E0 (thiscall, one argument: the flags, bit 0 frees the object; ret 4): the deleting destructor */
game::simulation::CShip *CC_THISCALL S4R_CShip_DeletingDtor(game::simulation::CShip *self, int flags);

#endif
