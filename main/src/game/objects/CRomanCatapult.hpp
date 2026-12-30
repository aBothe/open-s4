/* game/objects/CRomanCatapult.hpp - CRomanCatapult (RTTI name; its mixin pair is at vtable 0x5C9E44). The Roman kind of the
   catapult: the object is a CCatapult, and this class holds no fields of its own that are named yet. Only the Roman kind's
   body is rebuilt here: DtorBody (0x4645B0) is a jump to the CCatapult base body (0x463830), so it forwards the call with the
   same object. The name of the class is the RTTI name; the layout is the CCatapult's. Namespace game::simulation. */
#ifndef S4R_CROMANCATAPULT_HPP
#define S4R_CROMANCATAPULT_HPP

#include "msvc6.h"

namespace io::stream { class TextReader; class TextWriter; }

#include "game/objects/CCatapult.hpp"
namespace game::simulation {

class CRomanCatapult final : public CCatapult {
public:
    /* The constructors, 0x464530 and 0x4645C0: the base constructor, then the kind's vtable 0x5C9E5C (and the mixin's
       0x5C9E44); the destructor is the base's. */
    CRomanCatapult(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CRomanCatapult(io::stream::TextReader &stream);
    static void operator delete(void *block) { FreeBlock(block); }

    /* what this kind changes of the base's table */
    int SaveClassId() override;                                   /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1 */

    /* 0x4645C0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CCatapult::ConstructForLoad (0x463850)
       runs first; then the kind's vtable 0x5C9E5C at +0x00, the mixin vtable 0x5C9E44 at the mixin (+0xB0), and the version (must be 1). */
    /* 0x464530 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the constructor of this kind. The catapult
       constructor 0x463700 (thiscall, seven arguments, ret 0x1C; not rebuilt, called by address) runs first. Then the kind's
       vtable 0x005C9E5C goes to +0 and the mixin vtable 0x005C9E44 to +0xB0. */
    /* 0x4645B0 (thiscall, no arguments; ret 0): the Roman body. A jump to CCatapult::DtorBody (0x463830) with the same this. */
    void DtorBody();
    /* 0x464580 (thiscall, no arguments; ret 0): returns the dword at 0x62C210, a constant of the Roman kind (the name is a guess) */
    uint32_t ReturnKindWord();
    /* 0x464590 (thiscall, one stack argument: the flags, ret 4): the scalar deleting destructor. DtorBody runs; when bit 0 of the
       flags is set the object is released by the free helper 0x4646F0 (called by address, cdecl: the object). Returns the object. */
    void *DeletingDestructor(uint32_t flags);
    /* 0x4646F0 (cdecl, one argument: the block; ret 0): the free of the block to the pool at 0x731EF8. The same code as
       util::BlockPool::FreeShipPool (0x4653A0) and CWarShip::FreeBlock (0x46D170); kept as its own member. Static. */
    static void FreeBlock(void *block);
    /* 0x464650 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CCatapult::Dump (0x463940)
       runs on this, then ' ' 1 ' '. */
    void Dump(io::stream::TextWriter &os);
};


}

void CC_THISCALL S4R_CRomanCatapult_DtorBody(game::simulation::CRomanCatapult *self); /* 0x4645B0 (thiscall, ret 0) */
game::simulation::CRomanCatapult *CC_THISCALL S4R_CRomanCatapult_Construct(game::simulation::CRomanCatapult *self, int32_t x, uint32_t y,
                                 uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished); /* 0x464530 (thiscall, ret 0x1C) */
uint32_t CC_THISCALL S4R_CRomanCatapult_ReturnKindWord(game::simulation::CRomanCatapult *self); /* 0x464580 (thiscall, ret 0) */
void *CC_THISCALL S4R_CRomanCatapult_DeletingDestructor(game::simulation::CRomanCatapult *self, uint32_t flags); /* 0x464590 (thiscall, ret 4) */

void CC_THISCALL S4R_CRomanCatapult_Dump(game::simulation::CRomanCatapult *self, void *stream); /* 0x464650 (thiscall, ret 4) */
void CC_CDECL S4R_CRomanCatapult_FreeBlock_4646F0(void *block); /* 0x4646F0 (cdecl, ret 0) */
game::simulation::CRomanCatapult *CC_THISCALL S4R_CRomanCatapult_ConstructForLoad(game::simulation::CRomanCatapult *self, void *stream); /* 0x4645C0 (ret 4; returns this) */

#endif
