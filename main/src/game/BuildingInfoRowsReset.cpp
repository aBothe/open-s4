/* game/BuildingInfoRowsReset.cpp - 0x420970, thiscall, no stack arguments, ret 0.
 *
 * Listing in short (0x420970 .. 0x420B05): clear the once-flag 0x6E4F74; for each of the 415 records of the table at 0x68CFB0
 * (BuildingFootprint, 0x350 bytes; the original's cursor starts 0x2C8 into record 0 and advances 0x350 per record): zero the first
 * 0x2C0 bytes, then clear the eight vector headers at 0x2C0, 0x2D0 .. 0x340 (ClearMaskList); finally zero 0x843 dwords at
 * 0x6E2E68 (which ends at the flag) and write 0 to [this].
 *
 * ClearMaskList is the vector clear: the copy 0x423D30 (bytes) or 0x417E80 (dwords) of [end, end) to begin returns begin, the
 * stub setter (0x423B50 or 0x417E00, thiscall, ret 8, no effect) is called with the header, then end = begin. The copies copy
 * nothing (begin == end). The callees are called anyway, as the original does. */
#include "game/buildings/BuildingInfoMemory.hpp"
#include "msvc6.h"
#include "game/BuildingInfoRowsReset.hpp"
#include "game/BuildingInfoOnce.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/ecosector/EcoVector.hpp"
#include "util/DwordVector.hpp"

namespace {

using game::buildings::BuildingFootprint;
using game::buildings::BuildingMaskList;

constexpr uint32_t kFootprintCount = 415u;                /* 5 passes of 0x53 records; the cursor ends at 0x6E3128 */
constexpr uint32_t kHeaderClearDwords = 0xB0u;            /* the record bytes before byteList2C0 (0x2C0) */
constexpr uint32_t kTailClearDwords = 0x843u;

typedef uintptr_t (CC_CDECL *MaskCopyRangeFn)(uintptr_t begin, uintptr_t end, uintptr_t dest);

/* 0x423D30 and 0x417E80: cdecl (begin, end, dest), returns dest + length */
const MaskCopyRangeFn kCopyBytesCallee = reinterpret_cast<MaskCopyRangeFn>(reinterpret_cast<void *>(&S4R_EcoVector_CopyBytes));
const MaskCopyRangeFn kCopyDwordsCallee = reinterpret_cast<MaskCopyRangeFn>(reinterpret_cast<void *>(&S4R_CopyDwords));

void ZeroDwords(void *first, uint32_t count)
{
    uint32_t *dwords = static_cast<uint32_t *>(first);
    for (uint32_t i = 0; i < count; ++i) {
        dwords[i] = 0;
    }
}

/* the clear of one vector header: copy [end, end) to begin, end = the copy's result (the original also calls a setter
   without effect on the header, 0x423B50 or 0x417E00) */
void ClearMaskList(BuildingMaskList &list, MaskCopyRangeFn copyCallee)
{
    const uintptr_t endBefore = list.end;
    const uintptr_t result = copyCallee(endBefore, endBefore, list.begin);
    list.end = static_cast<uint32_t>(result);
}

void ResetRecord(BuildingFootprint &record)
{
    ZeroDwords(&record, kHeaderClearDwords);

    ClearMaskList(record.byteList2C0, kCopyBytesCallee);
    ClearMaskList(record.siteMask, kCopyDwordsCallee);
    ClearMaskList(record.heightMask, kCopyDwordsCallee);
    ClearMaskList(record.mask2F0, kCopyDwordsCallee);
    ClearMaskList(record.mask300, kCopyDwordsCallee);
    ClearMaskList(record.mask310, kCopyDwordsCallee);
    ClearMaskList(record.mask320, kCopyDwordsCallee);
    ClearMaskList(record.mask330, kCopyDwordsCallee);
    ClearMaskList(record.mask340, kCopyDwordsCallee);
}

} /* namespace */

void CC_THISCALL S4R_ResetBuildingInfoRows_420970(void *self)
{
    BuildingInfoLoadedFlag() = 0;

    BuildingFootprint *records = reinterpret_cast<BuildingFootprint *>(::game::buildings::BuildingInfoAddress());
    for (uint32_t i = 0; i < kFootprintCount; ++i) {
        ResetRecord(records[i]);
    }

    ZeroDwords(reinterpret_cast<void *>((::game::buildings::BuildingInfoAddress() + 0x55EB8u)), kTailClearDwords);
    *reinterpret_cast<uint32_t *>(self) = 0;
}
