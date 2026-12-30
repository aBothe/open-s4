/* game/objects/CStone.hpp - a stone of the decorative objects (RTTI CStone, vtable 0x5C2CF4), derived from IDecoObject.
   Rebuilt and hooked: the class word of slot 0 (0x412730, ClassWord; the dword at 0x626CC4), the scalar deleting destructor
   of slot 2 (0x412740, ScalarDeleting; the pool free is CDecoObjects::FreeBlock, 0x40DD40) and the destructor
   helper 0x4127E0 (Destruct: the vtable store; when buildOver is TooBig, the terrain byte of the object's cell (the table
   at 0x681E0C) is cleared; then the decorative interface's destructor 0x40D800).
   The original helper has an EH frame (handler 0x5B1BB8); nothing in its body throws, so the rebuild does not reproduce it.
   Rebuilt and hooked: the image update of slot 5 (0x4129A0, StepAndDraw).
   Also rebuilt and hooked: the debug dump of slot 1 (0x4128C0, Dump), the constructor 0x412760 (Construct) and the load constructor 0x412840 (ConstructForLoad).
   Also rebuilt (not yet tested in game): the placed constructor 0x412690 (ConstructPlaced).
   Not rebuilt (still original): the other slots (0x412A10, 0x412AB0, ...). */
#ifndef S4R_CSTONE_HPP
#define S4R_CSTONE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/IDecoObject.hpp"

namespace io::stream { class TextReader; }

namespace game::simulation {

class CDecoObject;

class CStone final : public IDecoObject {
public:
    /* the virtual slots that differ from IDecoObject's */
    int SaveClassId() override;                              /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;   /* 1: 0x4128C0 */
    DrawRecord *UpdateImage() override;                      /* 5: 0x4129A0 */
    void ApplyDamage(int amount) override;                   /* 8: 0x412720 */
    void EntitySlot9(int value) override;                    /* 9: 0x412A10 */
    unsigned EntitySlot15() override;                        /* 15: 0x412AB0 */
    int32_t EntitySlot28(int32_t value) override;            /* 28: 0x412AA0 */
    void TickLogic() override;                               /* 25: 0x412A00 */
    virtual void EntitySlot29();                             /* 29: 0x412710 */
    /* slot 2: the terrain byte of the cell is cleared when the stone cannot be built over */
    ~CStone() override;
    /* the block goes back to the deco pool */
    static void operator delete(void *block);

    /* 0x412730 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626CC4 */
    int ClassWord();
    /* 0x626CC4 (dword): the value ClassWord() returns (the class word of slot 0) */
    static int &StoredClassWord() { return ::game::persistence::PersistentClassIds::stone; }

    /* 0x4129A0 (thiscall, no arguments; ret 0; virtual slot 5): the image update. When the byte at +0x21 (the health byte, the
       stone's count) is zero it returns 0; else it calls GfxGetObjectImage on the manager 0xA32A1C (image 0x732C98, job = the word
       at +0x26, frame 0, dir = the byte), sets 0x732F60 to 0x10, 0x732CAE to 0 and 0x732F62 to 1 when (field14 & 0x80100) == 0x100,
       else 0, and returns 0x732C98. The name is a guess. */
    DrawRecord *StepAndDraw();

    /* 0x412AB0 (thiscall, no arguments; ret 0; virtual slot 15): returns the constant 32 */
    int32_t ReturnThirtyTwo();

    /* 0x412AA0 (thiscall, one argument, unused; ret 4; virtual slot 28): returns the word at +0x0C (the decorative object's word, see CDecoObject::LookupWord0C), zero-extended */
    uint16_t ReturnWord0C(int32_t unused);

    /* 0x412A00 (thiscall, no arguments; ret 0; virtual slot 25, LogicUpdate): the stone has no tick work, the original is a bare ret */
    void LogicUpdate();

    /* 0x412720 (thiscall, one argument, unused; ret 4; virtual slot 8): a no-op. The name is a guess. */
    void NoOpSlot8(int32_t unused);

    /* 0x412710 (thiscall, no arguments; ret 0; virtual slot 29): a bare ret. The name is a guess. */
    void NoOpSlot29();
    /* 0x412A10 (thiscall, one argument, unused; ret 4; virtual slot 9): the count goes down by one (the health byte, +0x21). At
       zero the object is removed through 0x40EA10 (thiscall on the deco manager, the id as its argument). Otherwise the cell's
       terrain byte takes the new count in its low nibble (the high nibble is kept), and the cell marks are set again at the
       stone's position with SetCellMarks. The name is a guess. */
    void CountDown(int32_t unused);
    /* 0x4128C0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The interface's record (0x40D9A0)
       first, then 1. Nothing else. */
    void Dump(io::stream::TextWriter &os);
    /* 0x412760 (thiscall, four stack arguments: the source, the id, x, y; ret 0x10; returns this): the constructor of a stone made
       from a deco object (Landscape::GrowStone, called by address). The interface constructor 0x40D770 runs first on the source
       (as its record), then the vptr, the job word at +0x26 (GfxObjectFirstJob of the type at +0x0C) and the health byte copied
       from the source's byte at +0x21. */
    CStone(const CDecoObject *source, int id, int x, int y);
    /* 0x412840 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The interface's load 0x40D910 runs
       first (CDecoObject::InterfaceLoad); then the vptr, and the version (must be 1; else the invalid-map exception). */
    explicit CStone(io::stream::TextReader &stream);
    /* 0x412690 (thiscall, five stack arguments: x, y, word0C, count, id; ret 0x14; returns this): the constructor of a stone placed on
       the map. The base constructor gets the flag 1 and the id (the fifth argument); the job of word0C goes to graphicsJob and the count
       (the fourth argument, low byte) to the health byte at +0x21. The callers pass (x, y, word0C, count, id). */
    CStone(int x, int y, int word0C, int count, int id);
};

static_assert(sizeof(CStone) == 0x48, "CStone size");

}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CStone_ClassWord(game::simulation::CStone *self);
game::simulation::CStone *CC_THISCALL S4R_CStone_ScalarDeleting(game::simulation::CStone *self, unsigned flags);
int32_t CC_THISCALL S4R_CStone_ReturnThirtyTwo(game::simulation::CStone *self);
int32_t CC_THISCALL S4R_CStone_ReturnWord0C(game::simulation::CStone *self, int32_t unused);
void CC_THISCALL S4R_CStone_Destruct(game::simulation::CStone *self);
void CC_THISCALL S4R_CStone_LogicUpdate(game::simulation::CStone *self); /* 0x412A00 */
void CC_THISCALL S4R_CStone_NoOpSlot8(game::simulation::CStone *self, int32_t unused); /* 0x412720 */
void CC_THISCALL S4R_CStone_NoOpSlot29(game::simulation::CStone *self); /* 0x412710 */
void CC_THISCALL S4R_CStone_CountDown(game::simulation::CStone *self, int32_t unused); /* 0x412A10 */
game::simulation::DrawRecord *CC_THISCALL S4R_CStone_StepAndDraw(game::simulation::CStone *self); /* 0x4129A0 */
void CC_THISCALL S4R_CStone_Dump(game::simulation::CStone *self, void *stream); /* 0x4128C0 */
game::simulation::CStone *CC_THISCALL S4R_CStone_Construct(game::simulation::CStone *self, const game::simulation::CDecoObject *source, int id, int x, int y); /* 0x412760 (ret 0x10; returns this) */
game::simulation::CStone *CC_THISCALL S4R_CStone_ConstructForLoad(game::simulation::CStone *self, void *stream); /* 0x412840 (ret 4; returns this) */
game::simulation::CStone *CC_THISCALL S4R_CStone_ConstructPlaced(game::simulation::CStone *self, int x, int y, int word0C, int count, int id); /* 0x412690 (ret 0x14; returns this) */

#endif
