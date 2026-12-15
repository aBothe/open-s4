/* game/ai/CAIDarkTribeSectorAI.hpp - CAIDarkTribeSectorAI (vtable 0x5F7178): the dark tribe AI of one sector. Its Load and Save
   call the CAISectorAI Load and Save (0x5101D0 and 0x510270) on the same object, which lays out the object up to +0x108, and
   then load or save eight embedded sub-objects at +0x108, +0x14C, +0x174, +0x19C, +0x1C4, +0x214, +0x1EC and +0x240.
   Rebuilt: Load (slot 5, 0x5116B0) and Save (slot 6, 0x511780), both stdcall with the object and the stream (ret 8). The other
   slots stay original: 0 (0x510410), 1 (0x511A90), 2 (0x5104C0), 3 (0x5104E0), 4 (the deleting destructor 0x511540), 7 (0x511880),
   8 (0x511520, a plain return), 9 (0x511530, returns false) and 10 (0x511AB0). The sub-objects' own code stays original.
   The inheritance from CAISectorAI is inferred from the base calls and the layout; it is not settled. Namespace game::ai. */
#ifndef S4R_CAIDARKTRIBESECTORAI_HPP
#define S4R_CAIDARKTRIBESECTORAI_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::sectors {
class CAIDarkTribeSectorAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x5116B0 (slot 5), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x511780 (slot 6), ret 8 */

    /* the offsets of the embedded sub-objects (each one's first dword is its vtable pointer); Load uses vtable slot 3 and
       Save uses slot 4 for each of them */
    enum : uint32_t {
        kPart108 = 0x108, kPart14C = 0x14C, kPart174 = 0x174, kPart19C = 0x19C,
        kPart1C4 = 0x1C4, kPart1EC = 0x1EC, kPart214 = 0x214, kPart240 = 0x240
    };

    uint32_t vptr;          /* +0x00: the vtable 0x5F7178 */
};
}

static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, vptr) == 0x00, "CAIDarkTribeSectorAI layout");

/* hook entry points (the rebuilt code of CAIDarkTribeSectorAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Load(game::ai::sectors::CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream); /* 0x5116B0 (slot 5) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Save(game::ai::sectors::CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream); /* 0x511780 (slot 6) */

#endif
