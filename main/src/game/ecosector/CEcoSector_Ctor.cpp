/*
 * game/CEcoSector_Ctor.cpp - the constructor of CEcoSector (0x4975A0, thiscall, a byte and a dword; ret 8).
 *
 * The whole original is rebuilt here, from 0x4975A0 to the registry call and the epilogue (0x497D8F). The calls
 * to helpers that are not rebuilt go to their original addresses. The constructor calls
 * EcoVector::EraseQueues (0x4775A0) only when the vector at +0x188 holds more than 43 elements, which a fresh sector
 * never does; the other helpers are listed in the boundary below with their confidence in docs/eco-ctor-helpers.md.
 *
 * Boundary (original code, called at the original address):
 *  - 0x476FA0 (vector size), 0x4780A0
 *    (deque-style iterator advance, likely), 0x423B60 (EcoVector::InsertBytes, ported in EcoVector.cpp), (0x423B50, range destroy, no-op: EcoRangeDestroy),
 *    0x49E800 / 0x49E830 (byte copy and fill, verified), 0x488090 and 0x4A5A60 (the sub-object constructors),
 *    0x4A0080 (registry set, likely), 0x5B0242 (operator new) and 0x5AFEF6 (operator delete).
 *
 * Not reproduced: the SEH frame of the original (handler 0x5B5E02, prev/trylevel stores at esp+0x60..0x6C) and
 * the callee-saved registers. The byte argument is read as a byte, as the original does at 0x4975B8 and 0x4975E6.
 *
 * Layout findings (the sub-object at +0x22C/+0x230, see the comment at the sub-object calls below):
 *  - the sub-object at +0x22C is constructed by 0x488090 (sub-object size 0x14, up to +0x240); the destructor
 *    calls CSupplyKindTable::Destroy (0x49E120) with this+0x230, which is the sub-object's own member +4 (see CEcoSector_Dtor.cpp).
 */
#include "game/buildings/BuildingInfoMemory.hpp"
#include "game/info/CWeaponSideBarInfo.hpp"
#include "game/CPlayerManager.hpp"
#include "util/ByteRanges.hpp"
#include "s4.h"
#include "game/ecosector/CEcoSector_Ctor.hpp"
#include "game/ecosector/EcoVector.hpp"
#include "game/ecosector/EcoRangeDestroy.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/supply/CBuildingSupplyPriority.hpp"
#include "game/ecosector/CGoodTransportPriority.hpp"
#include "game/RaceKind.hpp"
#include "msvc6_deque.h"

/* the global byte table at 0x79483C (stride 12), read by the constructor's copy */
inline uint8_t *GlobalByteTable() { return reinterpret_cast<uint8_t *>((reinterpret_cast<uintptr_t>(&::game::info::CWeaponSideBarInfo::Instance()) + 0x14u)); }
/* entry 0 is at 0x79483C, entry 1 at 0x794848, entry 2 at 0x794854, entry 3 at 0x794860: the first byte of each */
inline uint8_t &GlobalByteTableEntry(uint32_t entry) { return GlobalByteTable()[12u * entry]; }

namespace game::ecosector {
namespace {

/* One of the sector's arrays: a tag byte, then begin, end and capacity (see CEcoSector_Dtor.cpp): the EcoVector header. */
using S4R_EcoCtorVector = EcoVector;
static_assert(sizeof(S4R_EcoCtorVector) == 0x10, "S4R_EcoCtorVector size");
static_assert(offsetof(S4R_EcoCtorVector, begin) == 0x4, "S4R_EcoCtorVector layout");
static_assert(offsetof(S4R_EcoCtorVector, end) == 0x8, "S4R_EcoCtorVector layout");
static_assert(offsetof(S4R_EcoCtorVector, capacity) == 0xC, "S4R_EcoCtorVector layout");

/* The constructor's locals that the original keeps in its frame at [esp+0x30] (48 bytes): the element that the
 * vector inserts copy (kind byte, then zeros), and the iterator that 0x4780A0 advances (this+0x0C is the cursor,
 * this+0x2C the remaining count, this+0x08 the end of the current node). */
struct S4R_EcoCtorElem48 {
    uint8_t  kind;      /* +0x00 (esp+0x30) */
    uint8_t  pad01[3];
    uint32_t d04;       /* +0x04 */
    uint32_t d08;       /* +0x08 */
    uint32_t d0C;       /* +0x0C */
    uint32_t d10;       /* +0x10 */
    uint32_t d14;       /* +0x14 */
    uint32_t d18;       /* +0x18 */
    uint32_t d1C;       /* +0x1C */
    uint32_t d20;       /* +0x20 */
    uint32_t d24;       /* +0x24 */
    uint32_t d28;       /* +0x28 */
    uint32_t d2C;       /* +0x2C */
};
static_assert(sizeof(S4R_EcoCtorElem48) == 0x30, "S4R_EcoCtorElem48 size");
static_assert(offsetof(S4R_EcoCtorElem48, d08) == 0x08, "S4R_EcoCtorElem48 layout");
static_assert(offsetof(S4R_EcoCtorElem48, d0C) == 0x0C, "S4R_EcoCtorElem48 layout");
static_assert(offsetof(S4R_EcoCtorElem48, d2C) == 0x2C, "S4R_EcoCtorElem48 layout");

/* The fields of CEcoSector that the constructor stores, at their original offsets (0x4975A0..0x497D8F). */
struct S4R_EcoSectorCtorLayout {
    uint32_t          vtbl;            /* +0x000: CPersistence (0x5C2224), then CEcoSector (0x5D6BBC) */
    uint32_t          f004;            /* +0x004 */
    uint32_t          f008;            /* +0x008: -1 (0xFFFFFFFF) */
    uint32_t          f00C;            /* +0x00C */
    uint16_t          sectorId;          /* +0x010: the word argument (dx at 0x497751) */
    uint8_t           owner;           /* +0x012: the byte argument */
    uint8_t           f013;            /* +0x013 (0x49775F) */
    uint8_t           f014;            /* +0x014 (0x497762) */
    uint8_t           f015;            /* +0x015 (0x49776B) */
    uint8_t           f016;            /* +0x016 (0x49776E) */
    uint8_t           pad017;
    uint16_t          f018;            /* +0x018 (0x497771) */
    uint16_t          f01A;            /* +0x01A (0x497775) */
    uint8_t           f01C;            /* +0x01C (0x497765) */
    uint8_t           f01D;            /* +0x01D (0x497768) */
    uint8_t           f01E;            /* +0x01E (0x497779) */
    uint8_t           pad01F;
    uint16_t          f020;            /* +0x020: 5 (0x49777C) */
    uint16_t          f022;            /* +0x022 (0x497782) */
    uint8_t           a024[0x0AA - 0x024];  /* +0x024: zero fill, 0x21 dwords and a word (0x49778D) */
    uint8_t           a0AA[0x130 - 0x0AA];  /* +0x0AA: zero fill, 0x21 dwords and a word (0x49779E) */
    uint8_t           a130[0x188 - 0x130];  /* +0x130: zero fill, 0x15 dwords and a word (0x4977B3) */
    S4R_EcoCtorVector kindQueues;            /* +0x188: tag = the byte argument (0x4975CE) */
    S4R_EcoCtorVector wordArrayRecords;            /* +0x198 */
    S4R_EcoCtorVector ownerIdPairs;            /* +0x1A8 */
    S4R_EcoCtorVector ownerIdValueRecords;            /* +0x1B8 */
    S4R_EcoCtorVector ownerKeyPairs;            /* +0x1C8 */
    uint8_t           a1D8[0x22C - 0x1D8];  /* +0x1D8: zero fill, 0x15 dwords (0x4977C8) */
    supply::CBuildingSupplyPriority supplyPriority;  /* +0x22C (constructor 0x488090) */
    CGoodTransportPriority transportPriority; /* +0x240 (constructor 0x4A5A60) */
    uint32_t          f2A4;            /* +0x2A4 (0x4977DC) */
    uint8_t           f2A8;            /* +0x2A8 (0x4977EC) */
    uint8_t           f2A9[2];         /* +0x2A9: a word zero (0x4977EF) */
    uint8_t           pad2AB;
    uint8_t           a2AC[0x302 - 0x2AC];  /* +0x2AC: zero fill, 0x15 dwords and a word (0x4977F9) */
    uint8_t           a302[0x358 - 0x302];  /* +0x302: zero fill, 0x15 dwords and a word (0x497809) */
    uint32_t          f358;            /* +0x358 (0x4978F3) */
    uint32_t          f35C;            /* +0x35C */
    uint16_t          f360;            /* +0x360 */
    uint8_t           pad362[2];
    S4R_EcoCtorVector roundRobinAmountsType15;            /* +0x364: the byte vector appended to in the loop at 0x497A6A (ebp) */
    S4R_EcoCtorVector roundRobinKeysType15;            /* +0x374 */
    uint8_t           f384;            /* +0x384: 0x64 (0x497786) */
    uint8_t           pad385[3];
    S4R_EcoCtorVector roundRobinAmountsType16;            /* +0x388 */
    S4R_EcoCtorVector roundRobinKeysType16;            /* +0x398 */
    S4R_EcoCtorVector storedDwordBytes;            /* +0x3A8 */
    uint32_t          zero3B8[4];      /* +0x3B8..0x3C4: four dwords zeroed at 0x497730..0x497742 (not named) */
};
static_assert(offsetof(S4R_EcoSectorCtorLayout, vtbl) == 0x000, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f004) == 0x004, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f008) == 0x008, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f00C) == 0x00C, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, sectorId) == 0x010, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, owner) == 0x012, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f013) == 0x013, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f016) == 0x016, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f018) == 0x018, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f01A) == 0x01A, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f01C) == 0x01C, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f01E) == 0x01E, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f020) == 0x020, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f022) == 0x022, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, a024) == 0x024, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, a0AA) == 0x0AA, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, a130) == 0x130, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, kindQueues) == 0x188, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, wordArrayRecords) == 0x198, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, ownerIdPairs) == 0x1A8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, ownerIdValueRecords) == 0x1B8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, ownerKeyPairs) == 0x1C8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, a1D8) == 0x1D8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, supplyPriority) == 0x22C, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, transportPriority) == 0x240, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f2A4) == 0x2A4, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f2A8) == 0x2A8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f2A9) == 0x2A9, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, a2AC) == 0x2AC, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, a302) == 0x302, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f358) == 0x358, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f35C) == 0x35C, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f360) == 0x360, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, roundRobinAmountsType15) == 0x364, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, roundRobinKeysType15) == 0x374, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, f384) == 0x384, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, roundRobinAmountsType16) == 0x388, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, roundRobinKeysType16) == 0x398, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, storedDwordBytes) == 0x3A8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorCtorLayout, zero3B8) == 0x3B8, "CEcoSector layout");

/* the registry object (ecx of 0x4A0080) and the global byte table at 0x79483C (stride 12) */

/* the kind table at 0x7D19B4 (stride 48): the first dword of the entry selected by the byte argument */
uint32_t KindOf(uint8_t kindByte)
{
    return static_cast<uint32_t>(::game::CPlayerManager::Info(kindByte).race);
}

/* a row of the 70384-byte-stride tables at 0x691890 and 0x691540: base + kind * 4399 * 16 (0x112F0). The row holds
 * the signed count at +0x39 and 16-byte entries from +0x3E: the value byte at +0 and a flag byte at +1. */
uint8_t *TableRow(uint32_t base, uint32_t kind)
{
    return (uint8_t *)(uintptr_t)(base + kind * 0x112F0u);
}

/* rep stosd (dwords, eax = 0), then stosw when word is set: the zero fills of 0x49778D..0x497822 */
void ZeroFill(uint8_t *dst, uint32_t dwords, bool word)
{
    uint32_t bytes = dwords * 4u + (word ? 2u : 0u);
    for (uint32_t i = 0; i < bytes; ++i)
        dst[i] = 0;
}

/* The byte vector append of 0x497A73..0x497BEB (the vector at +0x374) and 0x497BEB..0x497D3D (the one at +0x364):
 * insert(end, 1, &value). The insertion point is always the end (both call sites pass the end), so the shifting
 * branches of the original (0x497BA7 and 0x497D00, which need end - pos >= 1) cannot run and are not reproduced. */
void ByteAppend1(S4R_EcoCtorVector *v, uint8_t value)
{
    uint8_t tmp = value;                                          /* 0x497A89 / 0x497BF3: the value byte */
    const uint32_t pos = v->end;
    if (v->capacity - v->end >= 1) {                              /* 0x497A94 / 0x497BE5 side: room left */
        util::CopyBytes(pos, pos, pos + 1);                  /* 0x497B6A: empty range (no bytes) */
        util::FillBytes(pos, 1, (uint32_t)(uintptr_t)&tmp);  /* 0x497B77 */
        v->end = pos + 1;                                         /* 0x497BE5 (inc [end]) */
        return;
    }
    /* reallocate: 0x497AB9..0x497B5C (begin is the first field) */
    const uint32_t oldBegin = v->begin;
    const uint32_t oldEnd = v->end;
    const uint32_t oldSize = oldBegin != 0 ? oldEnd - oldBegin : 0;
    const uint32_t grow = (oldBegin != 0 && oldEnd - oldBegin > 1) ? oldEnd - oldBegin : 1;
    int32_t newCount = (int32_t)(oldSize + grow);
    if (newCount < 0)
        newCount = 0;
    const uint32_t newBuf = (uint32_t)(uintptr_t)game_new((size_t)newCount);  /* 0x497AC6: operator new */
    const uint32_t p = util::CopyBytes(oldBegin, oldEnd, newBuf);       /* copy the old bytes */
    util::FillBytes(p, 1, (uint32_t)(uintptr_t)&tmp);                   /* the new byte at p */
    util::CopyBytes(oldEnd, v->end, p + 1);                             /* the suffix (empty) */
    game::ecosector::EcoRangeDestroy(v, oldBegin, v->end);                   /* 0x497B16 (0x423B50): no-op */
    game_delete((void *)(uintptr_t)oldBegin);                               /* 0x497B1F */
    v->capacity = newBuf + (uint32_t)newCount;
    v->begin = newBuf;
    v->end = newBuf + oldSize + 1;
}

}  // namespace
}  // namespace game

using game::ecosector::ByteAppend1;
using game::ecosector::KindOf;
using game::ecosector::TableRow;
using game::ecosector::ZeroFill;

/* 0x4975A0 (thiscall, a byte and a dword; ret 8): the constructor of CEcoSector. Returns this (eax at 0x497D87). */
void *CC_THISCALL S4R_CEcoSector_Ctor(void *self, uint8_t kindByte, uint32_t flagWord)
{
    game::ecosector::S4R_EcoSectorCtorLayout *s = (game::ecosector::S4R_EcoSectorCtorLayout *)self;
    const uint32_t zero = 0;

    s->vtbl = 0x005C2224u;                                    /* 0x4975C8: CPersistence vtable */
    s->kindQueues.tag = kindByte;                                  /* 0x4975CE: byte at +0x188 */
    s->kindQueues.begin = s->kindQueues.end = s->kindQueues.capacity = zero;   /* 0x4975D4..0x4975E0 */
    s->wordArrayRecords.tag = kindByte;                                  /* 0x4975EE */
    s->wordArrayRecords.begin = s->wordArrayRecords.end = s->wordArrayRecords.capacity = zero;   /* 0x4975F4..0x497600 */
    s->ownerIdPairs.tag = kindByte;                                  /* 0x497610 */
    s->ownerIdPairs.begin = s->ownerIdPairs.end = s->ownerIdPairs.capacity = zero;   /* 0x49760A..0x497616 */
    s->ownerIdValueRecords.tag = kindByte;                                  /* 0x49762C */
    s->ownerIdValueRecords.begin = s->ownerIdValueRecords.end = s->ownerIdValueRecords.capacity = zero;   /* 0x497626..0x497638 */
    s->ownerKeyPairs.tag = kindByte;                                  /* 0x497648 */
    s->ownerKeyPairs.begin = s->ownerKeyPairs.end = s->ownerKeyPairs.capacity = zero;   /* 0x497642..0x497654 */

    /* 0x49765A..0x497689: the sub-object at +0x22C (0x14 bytes, to +0x240), then the one at +0x240, both with the
     * table's kind. +0x230 is not a separate field: it is sub+4 of the +0x22C object (0x22C + 4), which the
     * destructor hands to CSupplyKindTable::Destroy (CEcoSector_Dtor.cpp). */
    uint32_t kind = KindOf(kindByte);
    S4R_CBuildingSupplyPriority_Construct(&s->supplyPriority, static_cast<game::RaceKind>(kind));         /* 0x49767C: call 0x488090 */
    kind = KindOf(kindByte);                                 /* 0x497681: mov edi,[edi], read again */
    S4R_CGoodTransportPriority_Ctor(&s->transportPriority, static_cast<game::RaceKind>(kind));          /* 0x49768F: call 0x4A5A60 */

    s->roundRobinAmountsType15.tag = kindByte;                                  /* 0x497698..0x4976A7 */
    s->roundRobinAmountsType15.begin = s->roundRobinAmountsType15.end = s->roundRobinAmountsType15.capacity = zero;
    s->roundRobinKeysType15.tag = kindByte;                                  /* 0x4976B4: the vector at +0x374 */
    s->roundRobinKeysType15.begin = s->roundRobinKeysType15.end = s->roundRobinKeysType15.capacity = zero;   /* 0x4976AA..0x4976C0 */
    s->roundRobinAmountsType16.tag = kindByte;                                  /* 0x4976D0 */
    s->roundRobinAmountsType16.begin = s->roundRobinAmountsType16.end = s->roundRobinAmountsType16.capacity = zero;   /* 0x4976CA..0x4976DC */
    s->roundRobinKeysType16.tag = kindByte;                                  /* 0x4976EC */
    s->roundRobinKeysType16.begin = s->roundRobinKeysType16.end = s->roundRobinKeysType16.capacity = zero;   /* 0x4976E6..0x4976F8 */
    s->storedDwordBytes.tag = kindByte;                                  /* 0x497702 */
    s->storedDwordBytes.begin = s->storedDwordBytes.end = s->storedDwordBytes.capacity = zero;   /* 0x497708..0x497714 */

    s->owner = kindByte;                                     /* 0x497723: mov byte [esi+0x12], al */
    for (int i = 0; i < 4; ++i)                              /* 0x497730..0x497742 */
        s->zero3B8[i] = zero;
    s->vtbl = 0x005D6BBCu;                                    /* 0x497748: the CEcoSector vtable */
    s->f00C = zero;                                          /* 0x49774E */
    s->sectorId = (uint16_t)flagWord;                          /* 0x497751: mov word [esi+0x10], dx */
    s->f004 = zero;                                          /* 0x497755 */
    s->f008 = 0xFFFFFFFFu;                                   /* 0x497758 */

    /* 0x49775F..0x497786: the byte and word stores (ebx = 0) */
    s->f013 = 0;                                             /* 0x49775F */
    s->f014 = 0;                                             /* 0x497762 */
    s->f01C = 0;                                             /* 0x497765 */
    s->f01D = 0;                                             /* 0x497768 */
    s->f015 = 0;                                             /* 0x49776B */
    s->f016 = 0;                                             /* 0x49776E */
    s->f018 = 0;                                             /* 0x497771 */
    s->f01A = 0;                                             /* 0x497775 */
    s->f01E = 0;                                             /* 0x497779 */
    s->f020 = 5;                                             /* 0x49777C */
    s->f022 = 0;                                             /* 0x497782 */
    s->f384 = 0x64;                                          /* 0x497786 */

    /* 0x49778D..0x497822: the zero fills (rep stosd, then stosw where the original has one) */
    game::ecosector::ZeroFill(s->a024, 0x21, true);                     /* 0x497793..0x497795 */
    game::ecosector::ZeroFill(s->a0AA, 0x21, true);                     /* 0x4977A8..0x4977AA */
    game::ecosector::ZeroFill(s->a130, 0x15, true);                     /* 0x4977BD..0x4977BF */
    game::ecosector::ZeroFill(s->a1D8, 0x15, false);                    /* 0x4977D2 */
    s->f2A4 = zero;                                          /* 0x4977DC */
    s->f2A8 = 0;                                             /* 0x4977EC: byte at [edx+4] */
    s->f2A9[0] = 0;                                          /* 0x4977EF: word at +0x2A9 */
    s->f2A9[1] = 0;
    game::ecosector::ZeroFill(s->a2AC, 0x15, true);                     /* 0x4977F9..0x4977FB */
    game::ecosector::ZeroFill(s->a302, 0x15, true);                     /* 0x497809..0x497818 */

    /* the 48-byte local at [esp+0x30]: the kind byte, then zeros (0x49781A..0x49782A) */
    game::ecosector::S4R_EcoCtorElem48 elem;
    for (uint32_t *d = &elem.d04, *e = &elem.d2C + 1; d != e; ++d)
        *d = zero;
    elem.kind = kindByte;                                    /* 0x49781A: mov byte [esp+0x30], cl */

    /* 0x49782E..0x4978B7: the vector at +0x188 is filled to 43 elements (0x476FA0 size, EcoVector::InsertQueues),
     * or truncated when it holds more (EcoVector::EraseQueues) */
    {
        const uint32_t begin = s->kindQueues.begin;
        const uint32_t end = s->kindQueues.end;
        uint32_t size = 0;
        if (begin != 0)
            size = (uint32_t)((int32_t)(end - begin) / 48);  /* 0x497843..0x49785C: the magic multiply, /48 */
        if (size < 43) {
            /* 0x49788F: EcoVector::InsertQueues (0x476FD0) */
            s->kindQueues.InsertQueues(end, 43 - size, reinterpret_cast<const msvc6::DequeRecord<uint16_t> *>(&elem));
        } else if (static_cast<int32_t>(size) > 43) {                /* 0x497898..0x4978A0: the signed count of 0x476FA0 (EcoVector::Count48), the vector unchanged */
            /* 0x4978B2: erase(begin+0x810, end); EcoVector::EraseQueues (0x4775A0) */
            s->kindQueues.EraseQueues(begin + 43 * 48, end);
        }
    }

    /* 0x4978B7..0x4978F1: the loop over the count at [esp+0x5C] (0 here, so it does not run) */
    while (elem.d2C != 0) {
        elem.d0C += 2;                                       /* 0x4978CC */
        elem.d2C -= 1;                                       /* 0x4978CF */
        if (elem.d2C == 0 || elem.d0C == elem.d08)           /* 0x4978D8, 0x4978E2 */
            S4R_DequePopFront(reinterpret_cast<msvc6::DequeRecord<uint16_t> *>(&elem));                  /* 0x4978E8: deque advance, likely */
    }

    /* 0x4978F3..0x497A27: the zeroed record at +0x358 and the two row loops */
    s->f358 = zero;                                          /* 0x4978FF */
    s->f35C = zero;                                          /* 0x497901 */
    s->f360 = 0;                                             /* 0x497904: mov word [ecx+8], ax */

    /* row of the table at 0x691890 for the owner's kind: its entries go to the vectors at +0x398, +0x388, +0x3A8 */
    {
        uint8_t *row = game::ecosector::TableRow((::game::buildings::BuildingInfoAddress() + 0x48E0u), KindOf(s->owner));
        const int32_t n = (int8_t)row[0x39];                 /* 0x497932: signed count */
        for (int32_t i = 0; i < n; ++i) {
            const uint8_t *entry = row + 0x3E + 16 * i;     /* 0x49793B: [esp+0x10] */
            if (entry[1] == 0) {                             /* 0x497942 */
                uint8_t value = entry[0];                    /* 0x49794D: the value byte */
                s->roundRobinKeysType16.InsertBytes(s->roundRobinKeysType16.end, 1, &value);      /* 0x497961 */
                uint8_t zeroByte = 0;
                s->roundRobinAmountsType16.InsertBytes(s->roundRobinAmountsType16.end, 1, &zeroByte);   /* 0x49797E */
                s->storedDwordBytes.InsertBytes(s->storedDwordBytes.end, 1, &zeroByte);   /* 0x49799B */
            }
        }
    }

    /* 0x4979BC..0x4979FA: the table bytes at 0x79483C and 0x794848 (and 0x794854, 0x794860 for a 4-byte vector) */
    {
        const uint32_t begin3 = s->storedDwordBytes.begin;
        if (begin3 != 0 && s->storedDwordBytes.end - begin3 == 4) {       /* 0x4979C4..0x4979D1 */
            GlobalByteTableEntry(2) = 0;                     /* 0x4979D5 */
            GlobalByteTableEntry(0) = 0x32;                  /* 0x4979DB */
            GlobalByteTableEntry(1) = 0x32;                  /* 0x4979E0 */
            GlobalByteTableEntry(3) = 0;                     /* 0x4979E5 */
        } else {
            GlobalByteTableEntry(2) = 0;                     /* 0x4979EF */
            GlobalByteTableEntry(0) = 0x32;                  /* 0x4979F5 */
            GlobalByteTableEntry(1) = 0x32;                  /* 0x4979FA */
        }
    }

    /* 0x497A01..0x497A25: copy the table at 0x79483C (stride 12) into the vector at +0x3A8, byte by byte */
    {
        const uint32_t begin3 = s->storedDwordBytes.begin;
        if (begin3 != 0) {
            const uint32_t n = s->storedDwordBytes.end - begin3;
            const uint8_t *src = GlobalByteTable();
            uint8_t *dst = (uint8_t *)(uintptr_t)begin3;
            for (uint32_t k = 0; k < n; ++k, src += 12)
                dst[k] = *src;
        }
    }

    /* 0x497A27..0x497D5B: the row of the table at 0x691540 for the owner's kind. An entry with flag 0 appends its
     * value to the vector at +0x374 and a zero byte to the vector at +0x364 (ebp) */
    {
        uint8_t *row = game::ecosector::TableRow((::game::buildings::BuildingInfoAddress() + 0x4590u), KindOf(s->owner));
        const int32_t n = (int8_t)row[0x39];                 /* 0x497A5A: signed count */
        for (int32_t i = 0; i < n; ++i) {
            const uint8_t *entry = row + 0x3E + 16 * i;     /* 0x497A63: [esp+0x1C] */
            if (entry[1] == 0) {                             /* 0x497A6A */
                game::ecosector::ByteAppend1(&s->roundRobinKeysType15, entry[0]);       /* 0x497A73..0x497BE5 */
                game::ecosector::ByteAppend1(&s->roundRobinAmountsType15, 0);              /* 0x497BEB..0x497D3A (ebp = +0x364) */
            }
        }
    }

    /* 0x497D61..0x497D8F: the registry set (ecx = 0x779890), pushed in the order 1, this, the dword flag; the
     * callee's first argument is the last pushed (the flag dword, not truncated). Epilogue: eax = this. */
    S4R_CEcoSectorManager_SetSlot(&game::ecosector::CEcoSectorManager::Instance(), (int)(flagWord), reinterpret_cast<game::ecosector::CEcoSector *>(self), 1);
    return self;
}
