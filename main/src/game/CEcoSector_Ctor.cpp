/*
 * game/CEcoSector_Ctor.cpp - the constructor of CEcoSector (0x4975A0, thiscall, a byte and a dword; ret 8).
 *
 * PARTIAL, AND NOT HOOKED. The rebuilt body covers the original from 0x4975A0 to 0x49775F (the stores before the
 * flag bytes): the CPersistence vtable (0x5C2224), the vectors with their tag bytes (48-byte elements, see
 * CEcoSector_Dtor.cpp), the two sub-objects (0x488090 at +0x22C and 0x4A5A60 at +0x240, both with the table's kind),
 * the owner byte, the word at +0x10, the CEcoSector vtable (0x5D6BBC at 0x497748), and the zeroed fields. The rest of
 * the constructor is TODO (listed below). The original is one function, so a hook would replace all of it and leave
 * the sector half-built: no kHooks line is added until the constructor is complete.
 *
 * Known differences from the original (kept for the TODO work):
 *  - the original reads the table index from the full dword at [esp+4] (0x497669: mov eax,[esp+0x70]); the rebuild
 *    takes the byte argument, so an index with upper bits set is not reproduced.
 *  - the SEH frame (handler 0x5B5E02) and the callee-saved registers are not reproduced.
 *
 * TODO (remaining pieces, original addresses):
 *  0x49775F..0x497786  the byte and word stores of the fields +0x13..+0x22 and the byte at +0x384 (= 0x64)
 *  0x49778D..0x497822  the zero fills (rep stosd / stosw) of the arrays at +0x24, +0xAA, +0x130, +0x1D8, +0x2A4,
 *                      +0x2AC and +0x302, and the stores to [esp+0x30..0x5C] and to +0x2A9, +0x2AC
 *  0x49782E..0x4978F3  the vector at +0x188: size (0x476FA0), insert of 43 - size (0x476FD0), or erase of the
 *                      tail (0x4775A0) and the deque advance (0x4780A0)
 *  0x4978F3..0x497A27  the vector fills at +0x358 and the byte-vector inserts (0x423B60) over the table at 0x691890
 *  0x497A27..0x497D61  the copy loop of the 0x79483C byte table and the loop over the table at 0x691540
 *                      (0x49E800, 0x49E830, 0x5B0242, 0x5AFEF6, 0x423B50, 0x497D41 branch)
 *  0x497D61..0x497D8F  the registry call 0x4A0080 (ecx = 0x779890, pushed: 1, this, the low byte of the dword),
 *                      then the epilogue (ret 8)
 */
#include "s4.h"
#include "game/CEcoSector_Ctor.hpp"

namespace game {
namespace {

/* One of the sector's arrays: a tag byte, then begin, end and capacity (see CEcoSector_Dtor.cpp). */
struct S4R_EcoCtorVector {
    uint8_t  tag;       /* +0 */
    uint8_t  pad1[3];
    uint32_t begin;     /* +4 */
    uint32_t end;       /* +8 */
    uint32_t capacity;  /* +0xC */
};
static_assert(sizeof(S4R_EcoCtorVector) == 0x10, "S4R_EcoCtorVector size");
static_assert(offsetof(S4R_EcoCtorVector, begin) == 0x4, "S4R_EcoCtorVector layout");
static_assert(offsetof(S4R_EcoCtorVector, end) == 0x8, "S4R_EcoCtorVector layout");
static_assert(offsetof(S4R_EcoCtorVector, capacity) == 0xC, "S4R_EcoCtorVector layout");

/* The fields of CEcoSector that the constructor stores in the part rebuilt here, at their original offsets. */
struct S4R_EcoSectorCtorLayout {
    uint32_t          vtbl;            /* +0x000: CPersistence (0x5C2224), then CEcoSector (0x5D6BBC) */
    uint32_t          f004;            /* +0x004 */
    uint32_t          f008;            /* +0x008: -1 (0xFFFFFFFF) */
    uint32_t          f00C;            /* +0x00C */
    uint16_t          word10;          /* +0x010: the word argument (dx at 0x497751) */
    uint8_t           owner;           /* +0x012: the byte argument */
    uint8_t           pad013[0x188 - 0x013];
    S4R_EcoCtorVector v188;            /* +0x188: tag = the byte argument (0x4975CE) */
    S4R_EcoCtorVector v198;            /* +0x198 */
    S4R_EcoCtorVector v1A8;            /* +0x1A8 */
    S4R_EcoCtorVector v1B8;            /* +0x1B8 */
    S4R_EcoCtorVector v1C8;            /* +0x1C8 */
    uint8_t           pad1D8[0x22C - 0x1D8];
    uint8_t           sub22C[0x240 - 0x22C];  /* +0x22C: CBuildingSupplyPriority (0x488090) */
    uint8_t           sub240[0x364 - 0x240];  /* +0x240: CGoodTransportPriority (0x4A5A60) */
    S4R_EcoCtorVector v364;            /* +0x364 */
    S4R_EcoCtorVector v374;            /* +0x374 */
    uint8_t           pad384[0x388 - 0x384];
    S4R_EcoCtorVector v388;            /* +0x388 */
    S4R_EcoCtorVector v398;            /* +0x398 */
    S4R_EcoCtorVector v3A8;            /* +0x3A8 */
    uint32_t          zero3B8[4];      /* +0x3B8..0x3C4: four dwords zeroed at 0x497730..0x497742 (not named) */
};
static_assert(offsetof(S4R_EcoSectorCtorLayout, vtbl) == 0x000, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f004) == 0x004, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f008) == 0x008, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f00C) == 0x00C, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, word10) == 0x010, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, owner) == 0x012, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v188) == 0x188, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v198) == 0x198, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v1A8) == 0x1A8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v1B8) == 0x1B8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v1C8) == 0x1C8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, sub22C) == 0x22C, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, sub240) == 0x240, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v364) == 0x364, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v374) == 0x374, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v388) == 0x388, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v398) == 0x398, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, v3A8) == 0x3A8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, zero3B8) == 0x3B8, "CEcoSector layout");

/* the sub-object constructors at their original addresses (thiscall, one dword argument, ret 4) */
#define ORIG_488090_SupplyPriorityCtor ((void *(CC_THISCALL *)(void *, uint32_t))0x00488090)
#define ORIG_4A5A60_GoodTransportCtor ((void *(CC_THISCALL *)(void *, uint32_t))0x004A5A60)

/* the kind table at 0x7D19B4 (stride 48): the first dword of the entry selected by the byte argument */
uint32_t KindOf(uint8_t kindByte)
{
    return *(uint32_t *)(uintptr_t)(0x007D19B4u + (uint32_t)kindByte * 48u);
}

}  // namespace
}  // namespace game

/* 0x4975A0 (thiscall, a byte and a dword; ret 8): partial, see the header comment (not hooked) */
void CC_THISCALL S4R_CEcoSector_Ctor(void *self, uint8_t kindByte, uint32_t flagWord)
{
    game::S4R_EcoSectorCtorLayout *s = (game::S4R_EcoSectorCtorLayout *)self;
    const uint32_t zero = 0;

    s->vtbl = 0x005C2224;                                    /* 0x4975C8: CPersistence vtable */
    s->v188.tag = kindByte;                                  /* 0x4975CE: byte at +0x188 */
    s->v188.begin = s->v188.end = s->v188.capacity = zero;   /* 0x4975D4..0x4975E0 */
    s->v198.tag = kindByte;                                  /* 0x4975EE */
    s->v198.begin = s->v198.end = s->v198.capacity = zero;   /* 0x4975F4..0x497600 */
    s->v1A8.tag = kindByte;                                  /* 0x497610 */
    s->v1A8.begin = s->v1A8.end = s->v1A8.capacity = zero;   /* 0x49760A..0x497616 */
    s->v1B8.tag = kindByte;                                  /* 0x49762C */
    s->v1B8.begin = s->v1B8.end = s->v1B8.capacity = zero;   /* 0x497626..0x497638 */
    s->v1C8.tag = kindByte;                                  /* 0x497648 */
    s->v1C8.begin = s->v1C8.end = s->v1C8.capacity = zero;   /* 0x497642..0x497654 */

    /* 0x49765A..0x497689: the sub-object at +0x22C, then the one at +0x240, both with the table's kind */
    uint32_t kind = KindOf(kindByte);
    ORIG_488090_SupplyPriorityCtor(s->sub22C, kind);         /* 0x49767C: call 0x488090 */
    kind = KindOf(kindByte);                                 /* 0x497681: mov edi,[edi], read again */
    ORIG_4A5A60_GoodTransportCtor(s->sub240, kind);          /* 0x49768F: call 0x4A5A60 */

    s->v364.tag = kindByte;                                  /* 0x497698..0x4976A7 */
    s->v364.begin = s->v364.end = s->v364.capacity = zero;
    s->v374.tag = kindByte;                                  /* 0x4976B4: the vector at +0x374 */
    s->v374.begin = s->v374.end = s->v374.capacity = zero;   /* 0x4976AA..0x4976C0 */
    s->v388.tag = kindByte;                                  /* 0x4976D0 */
    s->v388.begin = s->v388.end = s->v388.capacity = zero;   /* 0x4976CA..0x4976DC */
    s->v398.tag = kindByte;                                  /* 0x4976EC */
    s->v398.begin = s->v398.end = s->v398.capacity = zero;   /* 0x4976E6..0x4976F8 */
    s->v3A8.tag = kindByte;                                  /* 0x497702 */
    s->v3A8.begin = s->v3A8.end = s->v3A8.capacity = zero;   /* 0x497708..0x497714 */

    s->owner = kindByte;                                     /* 0x497723: mov byte [esi+0x12], al */
    for (int i = 0; i < 4; ++i)                              /* 0x497730..0x497742 */
        s->zero3B8[i] = zero;
    s->vtbl = 0x005D6BBC;                                    /* 0x497748: the CEcoSector vtable */
    s->f00C = zero;                                          /* 0x49774E */
    s->word10 = (uint16_t)flagWord;                          /* 0x497751: mov word [esi+0x10], dx */
    s->f004 = zero;                                          /* 0x497755 */
    s->f008 = 0xFFFFFFFFu;                                   /* 0x497758 */
    /* 0x49775F..0x497786 (the byte and word stores of +0x13..+0x22 and +0x384): TODO, see the header comment */
}
