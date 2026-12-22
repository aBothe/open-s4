/* game/objects/CRomanWarShip.hpp - CRomanWarShip (RTTI name; primary vtable 0x5CB34C, the secondary one at +0xA8 is 0x5CB334).
   The Roman kind of the warship: the object is a CWarShip, and this class holds no fields of its own that are named yet. Rebuilt:
   the kind getter (slot 0), the save writer (slot 1) and the scalar deleting destructor (slot 2). Not rebuilt: the constructor
   0x46D890, which reads the record from a stream (exception frame).
   Namespace game::simulation. */
#ifndef S4R_CROMANWARSHIP_HPP
#define S4R_CROMANWARSHIP_HPP

#include "msvc6.h"

namespace msvc6 { class OStream; }

namespace game::simulation {

class CRomanWarShip {
public:
    /* 0x46D850 (thiscall, no arguments; ret 0; virtual slot 0): returns the dword at 0x62C510 (the Roman kind's constant; the
       name is a guess) */
    uint32_t ReturnKindWord();
    /* 0x46D920 (thiscall, one stack argument: the stream; ret 4; virtual slot 1): CWarShip::SaveKindRecord. */
    void Save(msvc6::OStream &stream);
    /* 0x46D860 (thiscall, one stack argument: the flags, ret 4; virtual slot 2): the scalar deleting destructor.
       CWarShip::DtorBody runs (the original reaches it through the jump at 0x46D880); when bit 0 of the flags is set the object
       is released by the free helper 0x46D170. Returns the object. */
    void *DeletingDestructor(uint32_t flags);
};

}

uint32_t CC_THISCALL S4R_CRomanWarShip_ReturnKindWord(game::simulation::CRomanWarShip *self); /* 0x46D850 (thiscall, ret 0) */
void CC_THISCALL S4R_CRomanWarShip_Save(game::simulation::CRomanWarShip *self, msvc6::OStream *stream); /* 0x46D920 (thiscall, ret 4) */
void *CC_THISCALL S4R_CRomanWarShip_DeletingDestructor(game::simulation::CRomanWarShip *self, uint32_t flags); /* 0x46D860 (thiscall, ret 4) */

#endif
