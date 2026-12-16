/* game/ai/CAINormalSectorAI.hpp - CAINormalSectorAI (vtable 0x5F7324): the normal AI of one sector. Its Load and Save call the
   CAISectorAI Load and Save (0x5101D0 and 0x510270) on the same object, which lays out the object up to +0x108, and then load
   or save twenty-five embedded sub-objects at offsets from +0x108 to +0xD28. Rebuilt: Load (slot 5, 0x512E80) and Save (slot 6,
   0x513070), both stdcall with the object and the stream (ret 8). The other slots stay original: 0 (0x510410), 1 (0x513BF0),
   2 (0x5104C0), 3 (0x5104E0), 4 (the deleting destructor 0x512CD0), 7 (0x5134A0), 8 (0x513DE0) and
   10 (0x5136E0). Slot 9 (0x512CC0, returns true) is rebuilt as a thiscall member with no arguments. The sub-objects' own code stays original. The inheritance is inferred from the base calls and from the object
   layout continuing after the base's block at +0xE8; it is not settled. Namespace game::ai. */
#ifndef S4R_CAINORMALSECTORAI_HPP
#define S4R_CAINORMALSECTORAI_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::sectors {
class CAINormalSectorAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x512E80 (slot 5), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x513070 (slot 6), ret 8 */
    bool Slot9();                                                                          /* 0x512CC0 (slot 9), ret 0: returns true */

    /* the offsets of the embedded sub-objects (each one's first dword is its vtable pointer): group 1 (Load through vtable
       slot 0, Save through slot 1) and group 2 (Load through slot 3, Save through slot 4) */
    enum : uint32_t {
        kPart108 = 0x108, kPart294 = 0x294, kPart420 = 0x420, kPart5AC = 0x5AC,
        kPart738 = 0x738, kPart8C4 = 0x8C4, kPart914 = 0x914, kPart964 = 0x964,
        kPart9B4 = 0x9B4, kPartA04 = 0xA04, kPartA54 = 0xA54, kPartAA4 = 0xAA4,
        kPartAF4 = 0xAF4, kPartB44 = 0xB44, kPartB70 = 0xB70, kPartB98 = 0xB98,
        kPartBC0 = 0xBC0, kPartBE8 = 0xBE8, kPartC14 = 0xC14, kPartC3C = 0xC3C,
        kPartC84 = 0xC84, kPartCB0 = 0xCB0, kPartCD8 = 0xCD8, kPartD00 = 0xD00,
        kPartD28 = 0xD28
    };

    uint32_t vptr;          /* +0x00: the vtable 0x5F7324 */
};
}

static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, vptr) == 0x00, "CAINormalSectorAI layout");

/* hook entry points (the rebuilt code of CAINormalSectorAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAINormalSectorAI_Load(game::ai::sectors::CAINormalSectorAI *self, io::stream::CMemStream *stream); /* 0x512E80 (slot 5) */
void CC_STDCALL S4R_CAINormalSectorAI_Save(game::ai::sectors::CAINormalSectorAI *self, io::stream::CMemStream *stream); /* 0x513070 (slot 6) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot9(game::ai::sectors::CAINormalSectorAI *self);                                  /* 0x512CC0 (slot 9, ret 0) */

#endif
