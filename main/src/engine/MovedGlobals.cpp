#include "MovedGlobals.hpp"

#include <stddef.h>
#include <stdint.h>

#include "../s4.h"

namespace engine {

static const struct {
    const void *place;
    size_t      size;
    const char *name;
} kMoved[] = {
    {reinterpret_cast<const void *>(0x00805E28u), 4, "CAIResourceMap::StepCount"},
    {reinterpret_cast<const void *>(0x00805E2Cu), 4, "CAIResourceMap::CachedThreshold"},
    {reinterpret_cast<const void *>(0x00869D40u), 4, "SpareWordPoolDword"},
    {reinterpret_cast<const void *>(0x009F8CACu), 4, "WalkTables::CellResetPending"},
};

/* whole structures: too large for a watchpoint, so their old places are filled and compared. A stray read gets the fill
   byte, which shows as a crash or another seed trace, though not for certain. */
/* volatile: the places stay data words, which tools/independence.py leaves out; folded into code they would count */
static const struct {
    volatile uintptr_t place;
    size_t      size;
    const char *name;
} kMovedRanges[] = {
    {0x00738A4Cu, 0x40000u, "CObjectList"},
    {0x00795938u, 0x9A70u, "CStatistic"},
    {0x006E4F80u, 0x472F4u, "CBuildingLists"},
    {0x0072C450u, 0x1C44u, "CSettlers"},
    {0x00779890u, 0x100CCu, "CEcoSectorManager"},
    {0x00789C40u, 0x9B8Cu, "CEndStatistic"},
    {0x0068CDB8u, 0x188u, "CAnimalManager"},
    {0x007B8ED0u, 0x4C4u, "CGameSettings"},
    {0x00A18278u, 0x18A10u, "CMenuItemList"},
    {0x00A09D30u, 0x7F0u, "CTextScroller of the add-on screens"},
    {0x00A0A548u, 0x7F0u, "CTextScroller"},
    {0x0079F3C8u, 0x14BC8u, "CStatisticArchive"},
    {0x00794B98u, 0x6Cu, "CInputProcessor"},
    {0x00794C08u, 0x10u, "CInputProcessor selected ids"},
    {0x00793F20u, 0x18u, "CResourceCollectorInfo"},
    {0x00793F38u, 0x34u, "CPortGoodsOutBarInfo"},
    {0x00793F70u, 0x38u, "CFreeCarrierInfo"},
    {0x00793FA8u, 0xACu, "SBuildingMenu"},
    {0x00794058u, 0x20u, "CVehicleInfo"},
    {0x00794078u, 0x60u, "CStorageSideBarInfo"},
    {0x007940D8u, 0x8u, "CInfoExchangeEx"},
    {0x007940E0u, 0xCu, "CInfoExchangeInt"},
    {0x007940F0u, 0x18u, "CAddSoldierSideBarInfo"},
    {0x00794108u, 0xA0u, "CSettlerProductionInfo"},
    {0x007941A8u, 0x88u, "CMagicSpellSideBarInfo"},
    {0x00794230u, 0x20u, "CBarracksInfo"},
    {0x00794250u, 0x3Cu, "CMilitaryBuildingInfo"},
    {0x00794290u, 0x104u, "CVehicleLoadInfo"},
    {0x00794398u, 0x44u, "CGoodDistributionInfo"},
    {0x007943E0u, 0xC8u, "CEyeCatcherBarInfo"},
    {0x007944A8u, 0x1Cu, "CSmallTempleInfo"},
    {0x007944C8u, 0x88u, "CTransportpriorityInfo"},
    {0x00794550u, 0x44u, "CSpecialistsInfo"},
    {0x00794598u, 0x28u, "CStorageInfo"},
    {0x007945C0u, 0x14u, "CAddVehicleBarInfo"},
    {0x007945D8u, 0x38u, "CFerryLoadInfo"},
    {0x00794610u, 0x34u, "CExtendedMenuInfo"},
    {0x00794648u, 0x14u, "CBuildingInfoEx"},
    {0x00794660u, 0x34u, "CPortInfo"},
    {0x00794698u, 0x28u, "CVehicleProductionInfo"},
    {0x007946C0u, 0x164u, "CGoodsStatisticInfo"},
    {0x00794828u, 0x3Cu, "CWeaponSideBarInfo"},
    {0x00794868u, 0x148u, "CSettlerStatisticInfo"},
    {0x007949B0u, 0x5Cu, "CEconomyGameInfo"},
    {0x00794A10u, 0x10u, "CAddToolSideBarInfo"},
    {0x00794A20u, 0x98u, "CSoldierInfo"},
    {0x00794AB8u, 0x34u, "CResourceUpgradeInfo"},
    {0x00794AF0u, 0x24u, "CBuildingSiteInfo"},
    {0x00794B18u, 0x3Cu, "CPortGoodsTradeBarInfo"},
    {0x00794B58u, 0x2Cu, "CGroupSideBarInfo"},
};
static constexpr unsigned kRangeCount = sizeof(kMovedRanges) / sizeof(kMovedRanges[0]);
static constexpr uint8_t  kFill       = 0xCD;
static bool g_filled;
static bool g_rangeWritten[kRangeCount];

static const unsigned kCount = sizeof(kMoved) / sizeof(kMoved[0]);
static_assert(kCount <= 4, "the processor has four watchpoints");
static bool g_written[kCount];

static LONG CALLBACK OnWatchpoint(EXCEPTION_POINTERS *info)
{
    const DWORD hit = info->ContextRecord->Dr6 & 0xF;
    if (info->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP || hit == 0)
        return EXCEPTION_CONTINUE_SEARCH;
    for (unsigned n = 0; n < kCount; n++) {
        if ((hit & (1u << n)) != 0 && !g_written[n]) {
            g_written[n] = true;
            S4R_Log("moved global accessed at its old place: %s, by the instruction before %08X", kMoved[n].name,
                    static_cast<unsigned>(info->ContextRecord->Eip));
        }
    }
    info->ContextRecord->Dr6 = 0;
    return EXCEPTION_CONTINUE_EXECUTION;
}

void MovedGlobals::Watch()
{
    char value[4];
    if (GetEnvironmentVariableA("S4REBUILD_WATCHMOVED", value, sizeof value) == 0)
        return;

    for (const auto &range : kMovedRanges)
        __builtin_memset(reinterpret_cast<void *>(static_cast<uintptr_t>(range.place)), kFill, range.size);
    g_filled = true;
    S4R_Log("moved globals: filled %u old structures", kRangeCount);

    AddVectoredExceptionHandler(1, OnWatchpoint);
    CONTEXT context = {};
    context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    DWORD *const address[4] = {&context.Dr0, &context.Dr1, &context.Dr2, &context.Dr3};
    for (unsigned n = 0; n < kCount; n++) {
        *address[n] = static_cast<DWORD>(reinterpret_cast<uintptr_t>(kMoved[n].place));
        context.Dr7 |= 1u << (2 * n);                       /* enabled for this thread */
        context.Dr7 |= 3u << (16 + 4 * n);                  /* on reads and writes */
        context.Dr7 |= (kMoved[n].size == 4 ? 3u : 0u) << (18 + 4 * n); /* four bytes, else one */
    }
    const BOOL set = SetThreadContext(GetCurrentThread(), &context);
    S4R_Log("moved globals: %s %u old places", set ? "watching" : "could not watch", kCount);
}

void MovedGlobals::Check()
{
    if (!g_filled)
        return;
    for (unsigned n = 0; n < kRangeCount; n++) {
        const uint8_t *const place = reinterpret_cast<const uint8_t *>(kMovedRanges[n].place);
        for (size_t offset = 0; offset < kMovedRanges[n].size && !g_rangeWritten[n]; offset++) {
            if (place[offset] != kFill) {
                g_rangeWritten[n] = true;
                S4R_Log("moved structure written at its old place: %s, offset 0x%X", kMovedRanges[n].name,
                        static_cast<unsigned>(offset));
            }
        }
    }
}

} // namespace engine
