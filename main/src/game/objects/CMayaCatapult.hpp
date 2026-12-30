/* game/objects/CMayaCatapult.hpp - CMayaCatapult (RTTI name; its mixin pair is at vtable 0x5CA04C). The Maya kind of the
   catapult: the object is a CCatapult, and this class holds no fields of its own that are named yet. Only the getter is
   rebuilt here: ReturnKindWord (0x464A00) returns the dword at 0x62C218, a constant of the Maya kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CMAYACATAPULT_HPP
#define S4R_CMAYACATAPULT_HPP

#include "msvc6.h"

namespace io::stream { class TextReader; class TextWriter; }

#include "game/objects/CCatapult.hpp"
namespace game::simulation {

class CMayaCatapult final : public CCatapult {
public:
    /* The constructors, 0x4649B0 and 0x464A50: the base constructor, then the kind's vtable 0x5CA064 (and the mixin's
       0x5CA04C); the destructor is the base's. */
    CMayaCatapult(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished);
    explicit CMayaCatapult(io::stream::TextReader &stream);
    static void operator delete(void *block) { FreeBlock(block); }

    /* what this kind changes of the base's table */
    int SaveClassId() override;                                   /* 0 */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;        /* 1 */
    int VirtualConstantFour() override;                            /* 57 */

    /* 0x464A50 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. CCatapult::ConstructForLoad (0x463850)
       runs first; then the kind's vtable 0x5CA064 at +0x00, the mixin vtable 0x5CA04C at the mixin (+0xB0), and the version (must be 1). */
    /* 0x4649B0 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the constructor of this kind. The catapult
       constructor 0x463700 (not hooked; called by address on this with the seven arguments) runs first. Then the
       kind's vtable 0x005CA064 goes to +0 and the mixin vtable 0x005CA04C to +0xB0. */
    /* 0x464A00 (thiscall, no arguments; ret 0): returns the dword at 0x62C218 (the Maya kind's constant; the name is a guess) */
    uint32_t ReturnKindWord();
    /* 0x464A40 (thiscall, no arguments; ret 0): the Maya body. A jump to CCatapult::DtorBody (0x463830) with the same this. */
    void DtorBody();
    /* 0x464A20 (thiscall, one stack argument: the flags, ret 4): the scalar deleting destructor. DtorBody runs; when bit 0 of the
       flags is set the object is released by the free helper 0x464B80 (called by address, cdecl: the object). Returns the object. */
    void *DeletingDestructor(uint32_t flags);
    /* 0x464B80 (cdecl, one argument: the block; ret 0): the free of the block to the pool at 0x731EF8. The same code as
       util::BlockPool::FreeShipPool (0x4653A0), CRomanCatapult::FreeBlock and CWarShip::FreeBlock; kept as its own member. Static. */
    static void FreeBlock(void *block);
    /* 0x464A10 (thiscall, no arguments; ret 0; virtual slot 57 of CMayaCatapult 0x5CA064): returns 8, the class constant of the
       Maya kind (the catapult base's constant is 4, see CCatapult) */
    uint32_t ClassConstant();
    /* 0x464AE0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CCatapult::Dump (0x463940)
       runs on this, then ' ' 1 ' '. */
    void Dump(io::stream::TextWriter &os);
};


}

uint32_t CC_THISCALL S4R_CMayaCatapult_ReturnKindWord(game::simulation::CMayaCatapult *self); /* 0x464A00 (thiscall, ret 0) */
void CC_THISCALL S4R_CMayaCatapult_DtorBody(game::simulation::CMayaCatapult *self); /* 0x464A40 (thiscall, ret 0) */
void *CC_THISCALL S4R_CMayaCatapult_DeletingDestructor(game::simulation::CMayaCatapult *self, uint32_t flags); /* 0x464A20 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_CMayaCatapult_ClassConstant(game::simulation::CMayaCatapult *self); /* 0x464A10 (thiscall, ret 0) */

void CC_THISCALL S4R_CMayaCatapult_Dump(game::simulation::CMayaCatapult *self, void *stream); /* 0x464AE0 (thiscall, ret 4) */
void CC_CDECL S4R_CMayaCatapult_FreeBlock_464B80(void *block); /* 0x464B80 (cdecl, ret 0) */

game::simulation::CMayaCatapult *CC_THISCALL S4R_CMayaCatapult_Construct(game::simulation::CMayaCatapult *self, int32_t x, uint32_t y, uint32_t player, uint32_t id,
                                 uint32_t type, uint32_t heading, uint32_t finished); /* 0x4649B0 (thiscall, ret 0x1C) */

game::simulation::CMayaCatapult *CC_THISCALL S4R_CMayaCatapult_ConstructForLoad(game::simulation::CMayaCatapult *self, void *stream); /* 0x464A50 (ret 4; returns this) */

#endif
