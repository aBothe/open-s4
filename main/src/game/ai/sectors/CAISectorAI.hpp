/* game/ai/CAISectorAI.hpp - CAISectorAI (vtable 0x5F7060): the AI of one sector. Its vtable has seven code slots: 0 (0x510410,
   the deleting helper), 1 (a pure-virtual stub at 0x5B037A), 2 (0x5104C0), 3 (0x5104E0), 4 (the deleting destructor 0x5101B0),
   5 (Load, 0x5101D0) and 6 (Save, 0x510270). The other slots are pure-virtual stubs. Rebuilt: Load (slot 5) and Save (slot 6),
   both stdcall with the object and the stream (ret 8). Slot 2 (0x5104C0, writes the pair 0, 0x20 to its last argument) and
   slot 3 (0x5104E0, returns 0) are rebuilt as thiscall functions. The object holds an embedded sub-object at +0x08, fifteen item pointers
   at +0x20, an embedded sub-object at +0x5C and a 0x20-byte block at +0xE8. The sub-objects' own code and the items' code stay
   original. The field names are guesses from the code; the spans are only those the rebuilt code uses. Namespace game::ai. */
#ifndef S4R_CAISECTORAI_HPP
#define S4R_CAISECTORAI_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::sectors {
class CAISectorAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x5101D0 (slot 5), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x510270 (slot 6), ret 8 */
    void Slot2(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t *out); /* 0x5104C0 (slot 2, ret 0x14) */
    uint32_t Slot3(uint32_t a, uint32_t b, uint32_t c);                  /* 0x5104E0 (slot 3, ret 0xC) */
    bool Slot10(uint32_t a);                                             /* 0x5104B0 (slot 10, ret 4): the stub, returns false */
    static void Slot0(void *p);                                          /* 0x510410 (slot 0, ret 4): deleting helper, calls p->vtable[4](1) when p is not null */
    CAISectorAI *ScalarDtor(uint32_t flags);                            /* 0x5101B0 (slot 4, ret 4) */

    uint32_t vptr;          /* +0x00: the vtable 0x5F7060 */
    uint8_t  pad04[0x4];    /* +0x04: not used by the rebuilt code */
    uint8_t  sub08[0x18];   /* +0x08: an embedded sub-object (its own vptr at +0x08; its vt slot 0 is Load's call, slot 1 Save's) */
    void    *items[0xF];    /* +0x20: fifteen item pointers (each item's vt slot 0 loads it, slot 1 saves it; item +0xC is an int) */
    uint8_t  sub5C[0x8C];   /* +0x5C: an embedded sub-object (vt slot 0 loads it with the stream, slot 1 saves it) */
    uint8_t  block0E8[0x20];/* +0xE8: a 0x20-byte block, read and written as raw bytes */
};
}

static_assert(offsetof(game::ai::sectors::CAISectorAI, vptr) == 0x00, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, sub08) == 0x08, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, items) == 0x20, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, sub5C) == 0x5C, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, block0E8) == 0xE8, "CAISectorAI layout");

/* hook entry points (the rebuilt code of CAISectorAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAISectorAI_Load(game::ai::sectors::CAISectorAI *self, io::stream::CMemStream *stream); /* 0x5101D0 (slot 5) */
void CC_STDCALL S4R_CAISectorAI_Save(game::ai::sectors::CAISectorAI *self, io::stream::CMemStream *stream); /* 0x510270 (slot 6) */
void CC_THISCALL S4R_CAISectorAI_Slot2(game::ai::sectors::CAISectorAI *self, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t *out); /* 0x5104C0 (slot 2, ret 0x14) */
bool CC_THISCALL S4R_CAISectorAI_Slot10(game::ai::sectors::CAISectorAI *self, uint32_t a); /* 0x5104B0 (slot 10, ret 4) */
uint32_t CC_THISCALL S4R_CAISectorAI_Slot3(game::ai::sectors::CAISectorAI *self, uint32_t a, uint32_t b, uint32_t c); /* 0x5104E0 (slot 3, ret 0xC) */
void CC_STDCALL S4R_CAISectorAI_Slot0(void *p); /* 0x510410 (slot 0, ret 4): deleting helper, calls p->vtable[4](1) when p is not null */
game::ai::sectors::CAISectorAI *CC_THISCALL S4R_CAISectorAI_ScalarDtor(game::ai::sectors::CAISectorAI *self, uint32_t flags); /* 0x5101B0 (slot 4, ret 4) */

#endif
