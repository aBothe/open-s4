/* game/objects/CRomanWarShip.hpp - CRomanWarShip (RTTI name; primary vtable 0x5CB34C, the secondary one at +0xA8 is 0x5CB334).
   The Roman kind of the warship: the object is a CWarShip, and this class holds no fields of its own that are named yet. Rebuilt:
   the kind getter (slot 0), the save writer (slot 1) and the scalar deleting destructor (slot 2). Not rebuilt: the constructor
   0x46D890, which reads the record from a stream (exception frame).
   Namespace game::simulation. */
#ifndef S4R_CROMANWARSHIP_HPP
#define S4R_CROMANWARSHIP_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"

namespace io::stream { class TextReader; class TextWriter; }

#include "game/objects/CWarShip.hpp"
namespace game::simulation {

class CRomanWarShip final : public CWarShip {
public:
    /* The constructors, 0x46D800 and 0x46D890: the base constructor, then the kind's vtable 0x5CB34C (and the mixin's
       0x5CB334); the destructor is the base's. */
    CRomanWarShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CRomanWarShip(io::stream::TextReader &stream);

    /* what this kind changes of the base's table */
    int SaveClassId() override;                                   /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1 */

    /* 0x0046D800 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the constructor of this kind. The warship
       constructor 0x46CE80 (thiscall, seven arguments, ret 0x1C; not rebuilt, called by address) runs first. Then the
       kind's vtable 0x005CB34C goes to +0 and the mixin vtable 0x005CB334 to +0xA8. */
    /* 0x46D890 (thiscall, one argument: the stream; ret 4; returns this): the load constructor of the Roman kind. The warship's
       stream constructor and the unwind action are in CWarShip::LoadKindRecord, which stores this kind's vtable 0x5CB34C and the
       mixin's 0x5CB334. */
    /* 0x46D850 (thiscall, no arguments; ret 0; virtual slot 0): returns the dword at 0x62C510 (the Roman kind's constant; the
       name is a guess) */
    uint32_t ReturnKindWord();
    /* the dword at 0x62C510 (the Roman kind's constant, returned by ReturnKindWord); the name is a guess */
    static uint32_t &Global62C510() { return reinterpret_cast<uint32_t &>(::game::persistence::PersistentClassIds::romanWarShip); }
    /* 0x46D920 (thiscall, one stack argument: the stream; ret 4; virtual slot 1): CWarShip::SaveKindRecord. */
    void Save(io::stream::TextWriter &stream);
    /* 0x46D860 (thiscall, one stack argument: the flags, ret 4; virtual slot 2): the scalar deleting destructor.
       CWarShip::DtorBody runs (the original reaches it through the jump at 0x46D880); when bit 0 of the flags is set the object
       is released by the free helper 0x46D170. Returns the object. */
    void *DeletingDestructor(uint32_t flags);
};

}

game::simulation::CRomanWarShip *CC_THISCALL S4R_CRomanWarShip_ConstructForLoad(game::simulation::CRomanWarShip *self, void *stream); /* 0x46D890 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CRomanWarShip_ReturnKindWord(game::simulation::CRomanWarShip *self); /* 0x46D850 (thiscall, ret 0) */
void CC_THISCALL S4R_CRomanWarShip_Save(game::simulation::CRomanWarShip *self, io::stream::TextWriter *stream); /* 0x46D920 (thiscall, ret 4) */
void *CC_THISCALL S4R_CRomanWarShip_DeletingDestructor(game::simulation::CRomanWarShip *self, uint32_t flags); /* 0x46D860 (thiscall, ret 4) */

game::simulation::CRomanWarShip *CC_THISCALL S4R_CRomanWarShip_Construct(game::simulation::CRomanWarShip *self, int32_t x, uint32_t y, uint32_t player, uint32_t id,
                                 uint32_t type, uint32_t heading, uint32_t finished); /* 0x0046D800 (thiscall, ret 0x1C) */

#endif
