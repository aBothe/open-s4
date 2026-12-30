/* game/objects/CTrojanWarShip.hpp - CTrojanWarShip (RTTI name; primary vtable 0x5CB640, slot 0). The Trojan kind of the warship:
   the object is a CWarShip, and this class holds no fields of its own that are named yet. The kind getter, the destructor and the save writer are rebuilt:
   ReturnKindWord (0x46DCD0) returns the dword at 0x62C51C, a constant of the Trojan kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CTROJANWARSHIP_HPP
#define S4R_CTROJANWARSHIP_HPP

#include "msvc6.h"

namespace io::stream { class TextReader; class TextWriter; }

#include "game/objects/CWarShip.hpp"
namespace game::simulation {

class CTrojanWarShip final : public CWarShip {
public:
    /* The constructors, 0x46DC80 and 0x46DD10: the base constructor, then the kind's vtable 0x5CB640 (and the mixin's
       0x5CB628); the destructor is the base's. */
    CTrojanWarShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CTrojanWarShip(io::stream::TextReader &stream);

    /* what this kind changes of the base's table */
    int SaveClassId() override;                                   /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1 */

    /* 0x46DDA0 (thiscall, one stack argument: the stream; ret 4; virtual slot 1): CWarShip::SaveKindRecord. */
    void Save(io::stream::TextWriter &stream);
    /* 0x46DC80 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the constructor of this kind. The warship
       constructor 0x46CE80 (thiscall, seven arguments, ret 0x1C; not rebuilt, called by address) runs first. Then the
       kind's vtable 0x005CB640 goes to +0 and 0x005CB628 to +0xA8. */
    /* 0x46DCD0 (thiscall, no arguments; ret 0; virtual slot 0 of CTrojanWarShip 0x5CB640): returns the dword at 0x62C51C (the
       Trojan kind's constant; the name is a guess) */
    /* 0x46DD10 (thiscall, one argument: the stream; ret 4; returns this): the load constructor of the Trojan kind. See
       CWarShip::LoadKindRecord: the vtable 0x5CB640 and the mixin's 0x5CB628. */
    uint32_t ReturnKindWord();
    /* 0x46DCE0 (thiscall, one stack argument: the flags, ret 4): the scalar deleting destructor. DtorBody (0x46DD00, a jump to
       CWarShip::DtorBody) runs; when bit 0 of the flags is set the object is released by the free helper 0x46D170 (called by
       address, cdecl: the object). Returns the object. */
    void *DeletingDestructor(uint32_t flags);
};

}

game::simulation::CTrojanWarShip *CC_THISCALL S4R_CTrojanWarShip_ConstructForLoad(game::simulation::CTrojanWarShip *self, void *stream); /* 0x46DD10 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CTrojanWarShip_ReturnKindWord(game::simulation::CTrojanWarShip *self); /* 0x46DCD0 (thiscall, ret 0) */
void *CC_THISCALL S4R_CTrojanWarShip_DeletingDestructor(game::simulation::CTrojanWarShip *self, uint32_t flags); /* 0x46DCE0 (thiscall, ret 4) */
void CC_THISCALL S4R_CTrojanWarShip_Save(game::simulation::CTrojanWarShip *self, io::stream::TextWriter *stream); /* 0x46DDA0 (thiscall, ret 4) */
game::simulation::CTrojanWarShip *CC_THISCALL S4R_CTrojanWarShip_Construct(game::simulation::CTrojanWarShip *self, int32_t x, uint32_t y,
                                 uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished); /* 0x46DC80 (thiscall, ret 0x1C) */

#endif
