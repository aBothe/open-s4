/* game/objects/CTrojanWarShip.hpp - CTrojanWarShip (RTTI name; primary vtable 0x5CB640, slot 0). The Trojan kind of the warship:
   the object is a CWarShip, and this class holds no fields of its own that are named yet. The kind getter, the destructor and the save writer are rebuilt:
   ReturnKindWord (0x46DCD0) returns the dword at 0x62C51C, a constant of the Trojan kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CTROJANWARSHIP_HPP
#define S4R_CTROJANWARSHIP_HPP

#include "msvc6.h"

namespace msvc6 { class OStream; }

namespace game::simulation {

class CTrojanWarShip {
public:
    /* 0x46DDA0 (thiscall, one stack argument: the stream; ret 4; virtual slot 1): CWarShip::SaveKindRecord. */
    void Save(msvc6::OStream &stream);
    /* 0x46DCD0 (thiscall, no arguments; ret 0; virtual slot 0 of CTrojanWarShip 0x5CB640): returns the dword at 0x62C51C (the
       Trojan kind's constant; the name is a guess) */
    uint32_t ReturnKindWord();
    /* 0x46DCE0 (thiscall, one stack argument: the flags, ret 4): the scalar deleting destructor. DtorBody (0x46DD00, a jump to
       CWarShip::DtorBody) runs; when bit 0 of the flags is set the object is released by the free helper 0x46D170 (called by
       address, cdecl: the object). Returns the object. */
    void *DeletingDestructor(uint32_t flags);
};

}

uint32_t CC_THISCALL S4R_CTrojanWarShip_ReturnKindWord(game::simulation::CTrojanWarShip *self); /* 0x46DCD0 (thiscall, ret 0) */
void *CC_THISCALL S4R_CTrojanWarShip_DeletingDestructor(game::simulation::CTrojanWarShip *self, uint32_t flags); /* 0x46DCE0 (thiscall, ret 4) */
void CC_THISCALL S4R_CTrojanWarShip_Save(game::simulation::CTrojanWarShip *self, msvc6::OStream *stream); /* 0x46DDA0 (thiscall, ret 4) */

#endif
