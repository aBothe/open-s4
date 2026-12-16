/* game/ai/CAIDarkTribeSectorAI.hpp - CAIDarkTribeSectorAI (vtable 0x5F7178): the dark tribe AI of one sector. Its Load and Save
   call the CAISectorAI Load and Save (0x5101D0 and 0x510270) on the same object, which lays out the object up to +0x108, and
   then load or save eight embedded sub-objects at +0x108, +0x14C, +0x174, +0x19C, +0x1C4, +0x214, +0x1EC and +0x240.
   Rebuilt: Load (slot 5, 0x5116B0) and Save (slot 6, 0x511780), both stdcall with the object and the stream (ret 8), and slot 1
   (0x511A90, stdcall with the object, ret 4), which calls 0x510480 on the object and then slot 1 of the sub-object at +0x414;
   slot 8 (0x511520, a plain return) and slot 9 (0x511530, returns false), both thiscall with no arguments. Slot 0 (0x510410) is a static member:
   stdcall with one pointer, which calls vtable slot 4 of a non-null object with the argument 1. The other
   slots stay original: 2 (0x5104C0), 3 (0x5104E0), 7 (0x511880), and 10 (0x511AB0; the record dispatch is Slot10). The sub-objects' own code stays original.
   Slot 4 (0x511540) is rebuilt as ScalarDtor: DtorBody (0x511560) sets the vptr, releases the part pointed to at +0x414, the RawVector at
   +0x404 (0x50A140), 5 and 8 sub-objects, then the base body 0x5104F0. The SEH frame of the original is not kept.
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
    void Slot1();                                                                          /* 0x511A90 (slot 1), stdcall, ret 4 */
    static void Slot0(void *obj);                                                          /* 0x510410 (slot 0), stdcall, ret 4: static, no this */
    void Slot8();                                                                          /* 0x511520 (slot 8), ret 0: a plain return */
    bool Slot9();                                                                          /* 0x511530 (slot 9), ret 0: returns false */
    bool Slot10(const uint32_t *record);                                                   /* 0x511AB0 (slot 10), thiscall, ret 4: dispatch on record[0] */                                                                          /* 0x511530 (slot 9), ret 0: returns false */
    CAIDarkTribeSectorAI *ScalarDtor(uint32_t flags);                                      /* 0x511540 (slot 4, thiscall, ret 4) */
    void DtorBody();                                                                       /* 0x511560: thiscall, no argument, ret 0 */

    /* a vector whose element type is not settled: begin at +4, end at +8, storage end at +0xC (MSVC6). Release frees the storage. */
    struct RawVector {
        uint32_t pad0;
        void *begin;
        void *end;
        void *cap;
        void Release();     /* 0x50A140: thiscall, no argument, ret 0 */
    };

    /* the offsets of the embedded sub-objects (each one's first dword is its vtable pointer); Load uses vtable slot 3 and
       Save uses slot 4 for each of them */
    enum : uint32_t {
        kPart108 = 0x108, kPart14C = 0x14C, kPart174 = 0x174, kPart19C = 0x19C,
        kPart1C4 = 0x1C4, kPart1EC = 0x1EC, kPart214 = 0x214, kPart240 = 0x240,
        kPart26C = 0x26C, kPart2BC = 0x2BC, kPart30C = 0x30C, kPart35C = 0x35C, kPart3AC = 0x3AC,
        kPart404 = 0x404,       /* a RawVector (its begin at +4), released by 0x50A140 */
        kPart414 = 0x414   /* a POINTER to the part, not the part itself; slot 1 calls its vtable slot 1 with the vtable in ecx and the part as the stack argument */
    };

    uint32_t vptr;          /* +0x00: the vtable 0x5F7178 */
};
}

static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, vptr) == 0x00, "CAIDarkTribeSectorAI layout");

/* hook entry points (the rebuilt code of CAIDarkTribeSectorAI.cpp; stdcall with the object and the stream, ret 8) */
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI::RawVector, begin) == 0x04, "RawVector layout");
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Load(game::ai::sectors::CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream); /* 0x5116B0 (slot 5) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Save(game::ai::sectors::CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream); /* 0x511780 (slot 6) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Slot1(game::ai::sectors::CAIDarkTribeSectorAI *self);                              /* 0x511A90 (slot 1, ret 4) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Slot0(void *obj);                                                                  /* 0x510410 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot8(game::ai::sectors::CAIDarkTribeSectorAI *self);                             /* 0x511520 (slot 8, ret 0) */
bool CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot9(game::ai::sectors::CAIDarkTribeSectorAI *self);                             /* 0x511530 (slot 9, ret 0) */
bool CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot10(game::ai::sectors::CAIDarkTribeSectorAI *self, const uint32_t *record); /* 0x511AB0 (slot 10, ret 4) */
game::ai::sectors::CAIDarkTribeSectorAI *CC_THISCALL S4R_CAIDarkTribeSectorAI_ScalarDtor(game::ai::sectors::CAIDarkTribeSectorAI *self, uint32_t flags); /* 0x511540 (slot 4, ret 4) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_RawVector_Release(game::ai::sectors::CAIDarkTribeSectorAI::RawVector *self); /* 0x50A140 (thiscall, ret 0) */

#endif
