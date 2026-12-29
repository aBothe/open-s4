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
#include "game/ecosector/CEcoSector.hpp"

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

/* 0x4975A0 (thiscall, a byte and a dword; ret 8): the constructor of CEcoSector */
CEcoSector::CEcoSector(uint8_t kindByte, uint32_t index)
{
    const uint32_t zero = 0;

    kindQueues.tag = kindByte;                                  /* 0x4975CE: byte at +0x188 */
    kindQueues.begin = kindQueues.end = kindQueues.capacity = zero;   /* 0x4975D4..0x4975E0 */
    wordArrayRecords.tag = kindByte;                                  /* 0x4975EE */
    wordArrayRecords.begin = wordArrayRecords.end = wordArrayRecords.capacity = zero;   /* 0x4975F4..0x497600 */
    ownerIdPairs.tag = kindByte;                                  /* 0x497610 */
    ownerIdPairs.begin = ownerIdPairs.end = ownerIdPairs.capacity = zero;   /* 0x49760A..0x497616 */
    ownerIdValueRecords.tag = kindByte;                                  /* 0x49762C */
    ownerIdValueRecords.begin = ownerIdValueRecords.end = ownerIdValueRecords.capacity = zero;   /* 0x497626..0x497638 */
    ownerKeyPairs.tag = kindByte;                                  /* 0x497648 */
    ownerKeyPairs.begin = ownerKeyPairs.end = ownerKeyPairs.capacity = zero;   /* 0x497642..0x497654 */

    /* 0x49765A..0x497689: the sub-object at +0x22C (0x14 bytes, to +0x240), then the one at +0x240, both with the
     * table's kind. +0x230 is not a separate field: it is sub+4 of the +0x22C object (0x22C + 4), which the
     * destructor hands to CSupplyKindTable::Destroy (CEcoSector_Dtor.cpp). */
    uint32_t kind = KindOf(kindByte);
    ::new (static_cast<void *>(&supplyPriority)) supply::CBuildingSupplyPriority(static_cast<game::RaceKind>(kind));         /* 0x49767C: call 0x488090 */
    kind = KindOf(kindByte);                                 /* 0x497681: mov edi,[edi], read again */
    S4R_CGoodTransportPriority_Ctor(&transportPriority, static_cast<game::RaceKind>(kind));          /* 0x49768F: call 0x4A5A60 */

    roundRobinAmountsType15.tag = kindByte;                                  /* 0x497698..0x4976A7 */
    roundRobinAmountsType15.begin = roundRobinAmountsType15.end = roundRobinAmountsType15.capacity = zero;
    roundRobinKeysType15.tag = kindByte;                                  /* 0x4976B4: the vector at +0x374 */
    roundRobinKeysType15.begin = roundRobinKeysType15.end = roundRobinKeysType15.capacity = zero;   /* 0x4976AA..0x4976C0 */
    roundRobinAmountsType16.tag = kindByte;                                  /* 0x4976D0 */
    roundRobinAmountsType16.begin = roundRobinAmountsType16.end = roundRobinAmountsType16.capacity = zero;   /* 0x4976CA..0x4976DC */
    roundRobinKeysType16.tag = kindByte;                                  /* 0x4976EC */
    roundRobinKeysType16.begin = roundRobinKeysType16.end = roundRobinKeysType16.capacity = zero;   /* 0x4976E6..0x4976F8 */
    storedDwordBytes.tag = kindByte;                                  /* 0x497702 */
    storedDwordBytes.begin = storedDwordBytes.end = storedDwordBytes.capacity = zero;   /* 0x497708..0x497714 */

    owner = kindByte;                                     /* 0x497723: mov byte [esi+0x12], al */
    for (int i = 0; i < 4; ++i)                              /* 0x497730..0x497742 */
        dwords3B8[i] = zero;
    aiEventData = zero;                                          /* 0x49774E */
    sectorId = (uint16_t)index;                          /* 0x497751: mov word [esi+0x10], dx */
    cellCount = zero;                                          /* 0x497755 */
    savedCellIndex = 0xFFFFFFFFu;                                   /* 0x497758 */

    /* 0x49775F..0x497786: the byte and word stores (ebx = 0) */
    byte13 = 0;                                             /* 0x49775F */
    flagClaimCount = 0;                                             /* 0x497762 */
    boardClaimCount = 0;                                             /* 0x497765 */
    stoneClaimCount = 0;                                             /* 0x497768 */
    diggerClaimCount = 0;                                             /* 0x49776B */
    builderClaimCount = 0;                                             /* 0x49776E */
    diggerClaimAmount = 0;                                             /* 0x497771 */
    builderClaimAmount = 0;                                             /* 0x497775 */
    limitMargin = 0;                                             /* 0x497779 */
    word20 = 5;                                             /* 0x49777C */
    settlerSlotCount = 0;                                             /* 0x497782 */
    byte384 = 0x64;                                          /* 0x497786 */

    /* 0x49778D..0x497822: the zero fills (rep stosd, then stosw where the original has one) */
    ZeroFill(reinterpret_cast<uint8_t *>(words24), 0x21, true);                     /* 0x497793..0x497795 */
    ZeroFill(reinterpret_cast<uint8_t *>(slotHead), 0x21, true);                     /* 0x4977A8..0x4977AA */
    ZeroFill(reinterpret_cast<uint8_t *>(words130), 0x15, true);                     /* 0x4977BD..0x4977BF */
    ZeroFill(reinterpret_cast<uint8_t *>(buildingEntryCounts), 0x15, false);                    /* 0x4977D2 */
    for (int i = 0; i < 5; ++i)                              /* 0x4977DC (dword), 0x4977EC (byte) */
        keyedSectorBytes[i] = 0;
    keyValueSectorBytes[0] = 0;                              /* 0x4977EF: word at +0x2A9 */
    keyValueSectorBytes[1] = 0;
    ZeroFill(reinterpret_cast<uint8_t *>(stock), 0x15, true);                     /* 0x4977F9..0x4977FB */
    ZeroFill(reinterpret_cast<uint8_t *>(words302), 0x15, true);                     /* 0x497809..0x497818 */

    /* the 48-byte local at [esp+0x30]: the kind byte, then zeros (0x49781A..0x49782A) */
    S4R_EcoCtorElem48 elem;
    for (uint32_t *d = &elem.d04, *e = &elem.d2C + 1; d != e; ++d)
        *d = zero;
    elem.kind = kindByte;                                    /* 0x49781A: mov byte [esp+0x30], cl */

    /* 0x49782E..0x4978B7: the vector at +0x188 is filled to 43 elements (0x476FA0 size, EcoVector::InsertQueues),
     * or truncated when it holds more (EcoVector::EraseQueues) */
    {
        const uint32_t begin = kindQueues.begin;
        const uint32_t end = kindQueues.end;
        uint32_t size = 0;
        if (begin != 0)
            size = (uint32_t)((int32_t)(end - begin) / 48);  /* 0x497843..0x49785C: the magic multiply, /48 */
        if (size < 43) {
            /* 0x49788F: EcoVector::InsertQueues (0x476FD0) */
            kindQueues.InsertQueues(end, 43 - size, reinterpret_cast<const msvc6::DequeRecord<uint16_t> *>(&elem));
        } else if (static_cast<int32_t>(size) > 43) {                /* 0x497898..0x4978A0: the signed count of 0x476FA0 (EcoVector::Count48), the vector unchanged */
            /* 0x4978B2: erase(begin+0x810, end); EcoVector::EraseQueues (0x4775A0) */
            kindQueues.EraseQueues(begin + 43 * 48, end);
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
    for (int i = 0; i < 10; ++i)                             /* 0x4978FF..0x497904: two dwords and a word */
        bytes358[i] = 0;

    /* row of the table at 0x691890 for the owner's kind: its entries go to the vectors at +0x398, +0x388, +0x3A8 */
    {
        uint8_t *row = TableRow((::game::buildings::BuildingInfoAddress() + 0x48E0u), KindOf(owner));
        const int32_t n = (int8_t)row[0x39];                 /* 0x497932: signed count */
        for (int32_t i = 0; i < n; ++i) {
            const uint8_t *entry = row + 0x3E + 16 * i;     /* 0x49793B: [esp+0x10] */
            if (entry[1] == 0) {                             /* 0x497942 */
                uint8_t value = entry[0];                    /* 0x49794D: the value byte */
                roundRobinKeysType16.InsertBytes(roundRobinKeysType16.end, 1, &value);      /* 0x497961 */
                uint8_t zeroByte = 0;
                roundRobinAmountsType16.InsertBytes(roundRobinAmountsType16.end, 1, &zeroByte);   /* 0x49797E */
                storedDwordBytes.InsertBytes(storedDwordBytes.end, 1, &zeroByte);   /* 0x49799B */
            }
        }
    }

    /* 0x4979BC..0x4979FA: the table bytes at 0x79483C and 0x794848 (and 0x794854, 0x794860 for a 4-byte vector) */
    {
        const uint32_t begin3 = storedDwordBytes.begin;
        if (begin3 != 0 && storedDwordBytes.end - begin3 == 4) {       /* 0x4979C4..0x4979D1 */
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
        const uint32_t begin3 = storedDwordBytes.begin;
        if (begin3 != 0) {
            const uint32_t n = storedDwordBytes.end - begin3;
            const uint8_t *src = GlobalByteTable();
            uint8_t *dst = (uint8_t *)(uintptr_t)begin3;
            for (uint32_t k = 0; k < n; ++k, src += 12)
                dst[k] = *src;
        }
    }

    /* 0x497A27..0x497D5B: the row of the table at 0x691540 for the owner's kind. An entry with flag 0 appends its
     * value to the vector at +0x374 and a zero byte to the vector at +0x364 (ebp) */
    {
        uint8_t *row = TableRow((::game::buildings::BuildingInfoAddress() + 0x4590u), KindOf(owner));
        const int32_t n = (int8_t)row[0x39];                 /* 0x497A5A: signed count */
        for (int32_t i = 0; i < n; ++i) {
            const uint8_t *entry = row + 0x3E + 16 * i;     /* 0x497A63: [esp+0x1C] */
            if (entry[1] == 0) {                             /* 0x497A6A */
                ByteAppend1(&roundRobinKeysType15, entry[0]);       /* 0x497A73..0x497BE5 */
                ByteAppend1(&roundRobinAmountsType15, 0);              /* 0x497BEB..0x497D3A (ebp = +0x364) */
            }
        }
    }

    /* 0x497D61..0x497D8F: the registry set (ecx = 0x779890), pushed in the order 1, this, the dword flag; the
     * callee's first argument is the last pushed (the flag dword, not truncated). Epilogue: eax = this. */
    S4R_CEcoSectorManager_SetSlot(&game::ecosector::CEcoSectorManager::Instance(), static_cast<int>(index), this, 1);
}

}  // namespace game::ecosector

/* 0x4975A0 hook entry; returns this (eax at 0x497D87) */
void *CC_THISCALL S4R_CEcoSector_Ctor(void *self, uint8_t kindByte, uint32_t flagWord)
{
    return ::new (self) game::ecosector::CEcoSector(kindByte, flagWord);
}
