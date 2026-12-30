/* game/objects/CMayaWarShip.hpp - CMayaWarShip (RTTI name; primary vtable 0x5CB544, slot 0). The Maya kind of the warship:
   the object is a CWarShip, and this class holds no fields of its own that are named yet. The kind getter, the destructor and the save writer are rebuilt:
   ReturnKindWord (0x46DB70) returns the dword at 0x62C518, a constant of the Maya kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CMAYAWARSHIP_HPP
#define S4R_CMAYAWARSHIP_HPP

#include "msvc6.h"

namespace io::stream { class TextReader; class TextWriter; }

#include "game/objects/CWarShip.hpp"
namespace game::simulation {

class CMayaWarShip final : public CWarShip {
public:
    /* The constructors, 0x46DB20 and 0x46DBC0: the base constructor, then the kind's vtable 0x5CB544 (and the mixin's
       0x5CB52C); the destructor is the base's. */
    CMayaWarShip(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CMayaWarShip(io::stream::TextReader &stream);

    /* what this kind changes of the base's table */
    int SaveClassId() override;                                   /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1 */
    uint32_t VirtualClassConstant() override;                      /* 55 */

    /* 0x46DC50 (thiscall, one stack argument: the stream; ret 4; virtual slot 1): CWarShip::SaveKindRecord. */
    void Save(io::stream::TextWriter &stream);
    /* 0x46DB20 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the constructor of this kind. The warship
       constructor 0x46CE80 (thiscall, seven arguments, ret 0x1C; not rebuilt, called by address) runs first. Then the
       kind's vtable 0x005CB544 goes to +0 and 0x005CB52C to +0xA8. */
    /* 0x46DB70 (thiscall, no arguments; ret 0; virtual slot 0 of CMayaWarShip 0x5CB544): returns the dword at 0x62C518 (the
       Maya kind's constant; the name is a guess) */
    /* 0x46DBC0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor of the Maya kind. See
       CWarShip::LoadKindRecord: the vtable 0x5CB544 and the mixin's 0x5CB52C. */
    uint32_t ReturnKindWord();
    /* 0x46DB80 (thiscall, no arguments; ret 0; a vtable slot of CMayaWarShip): returns 8 (mov eax, 8). The name is a guess. */
    uint32_t ReturnEight();
    /* 0x46DB90 (thiscall, one stack argument: the flags, ret 4): the scalar deleting destructor. DtorBody (0x46DBB0, a jump to
       CWarShip::DtorBody) runs; when bit 0 of the flags is set the object is released by the free helper 0x46D170 (called by
       address, cdecl: the object). Returns the object. */
    void *DeletingDestructor(uint32_t flags);
};

}

game::simulation::CMayaWarShip *CC_THISCALL S4R_CMayaWarShip_ConstructForLoad(game::simulation::CMayaWarShip *self, void *stream); /* 0x46DBC0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CMayaWarShip_ReturnKindWord(game::simulation::CMayaWarShip *self); /* 0x46DB70 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CMayaWarShip_ReturnEight(game::simulation::CMayaWarShip *self); /* 0x46DB80 (thiscall, ret 0) */
void *CC_THISCALL S4R_CMayaWarShip_DeletingDestructor(game::simulation::CMayaWarShip *self, uint32_t flags); /* 0x46DB90 (thiscall, ret 4) */
void CC_THISCALL S4R_CMayaWarShip_Save(game::simulation::CMayaWarShip *self, io::stream::TextWriter *stream); /* 0x46DC50 (thiscall, ret 4) */
game::simulation::CMayaWarShip *CC_THISCALL S4R_CMayaWarShip_Construct(game::simulation::CMayaWarShip *self, int32_t x, uint32_t y,
                                 uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished); /* 0x46DB20 (thiscall, ret 0x1C) */

#endif
