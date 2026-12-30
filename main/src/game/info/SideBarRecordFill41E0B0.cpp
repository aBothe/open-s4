/* game/info/SideBarRecordFill41E0B0.cpp - the original 0x41E0B0 (thiscall: self in ecx; the record and the flag on the stack; ret 8;
   returns eax). The sibling of SideBarRecordFill436E20 (0x436E20): the self is a role whose building index is the word at +6 (the
   object table at 0x738A4C), and the record is 0x18 bytes of kind 0x10. The role is not named in the repo, so the fields are overlaid.
   The cell of the building (CBuilding::CellOfPoint4C) gives the tile id (Landscape::TileIds), the tile record gives the eco sector
   (TileRecord::EcoSector), and the sector gives the ten bytes bytes358 (+0x358) and the word word20 (+0x20).
   The record: +4 = 0x10; +8..+0x11 = the ten bytes of the sector (a straight copy: the original's three loops of 3, 3, 3 and 1 bytes
   read the same run); +0x14 = Word24(1) - word20 (signed), 0 when that is not positive. +0, +0x12 and +0x13 are not written.
   Then the event 0x25E (kInfoSubPanelRefresh, flag nonzero) or 0x25F (kInfoSubPanelOpen) with the record as its lParam goes to the
   event engine when it exists. The result is eax of SendAMessage (the original returns it: the forwarder 0x4268D0 passes it on); with
   no engine the original's eax is 0.
   SEH frame (handler 0x5B2199) not reproduced: the listing shows no C++ cleanup in the function, only the temporary event. The
   original does not zero the record. As in the original, a building id with no object, or a sector that is not set, is not checked. */
#include "s4.h"
#include "msvc6.h"
#include "game/info/SideBarRecordFill41E0B0.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/EvnEventType.hpp"

namespace {

/* the role fields the original reads (the rest of the role is not named) */
struct SideBarRoleView {
    uint8_t  pad00[0x06];
    uint16_t buildingIndex;  /* +0x06: the index of the building in the object table */
};

static_assert(offsetof(SideBarRoleView, buildingIndex) == 0x06, "buildingIndex");

/* the record the command fills (kind 0x10; the class is not known) */
struct SideBarRecord10 {
    uint32_t head;       /* +0x00: not written by the original */
    uint32_t kind;       /* +0x04: 0x10 */
    int8_t   bytes[10];  /* +0x08 to +0x11: the sector's bytes358 */
    uint8_t  pad12[2];   /* +0x12 and +0x13: not written by the original */
    int32_t  count;      /* +0x14: Word24(1) - word20, not below 0 */
};

static_assert(sizeof(SideBarRecord10) == 0x18, "record size");
static_assert(offsetof(SideBarRecord10, kind) == 0x04, "kind");
static_assert(offsetof(SideBarRecord10, bytes) == 0x08, "bytes");
static_assert(offsetof(SideBarRecord10, count) == 0x14, "count");

} /* namespace */

namespace game::info {

/* 0x4268D0 (cdecl, a, b, id): the forwarder's self is the sub-object at +0x58 of CObjectList[id]; a is the record, b the flag */
uint32_t SideBarRecordFill41E0B0ForId(uint32_t a, uint32_t b, uint32_t id)
{
    const uint32_t object = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::simulation::CObjectList::Instance()[id]));
    const uint32_t sub = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(object) + 0x58u);
    return S4R_SideBarRecordFill_41E0B0(reinterpret_cast<void *>(static_cast<uintptr_t>(sub)),
                                        reinterpret_cast<void *>(static_cast<uintptr_t>(a)),
                                        static_cast<uint8_t>(b));
}

} /* namespace game::info */

/* 0x41E0B0 (thiscall: self in ecx; two stack arguments; ret 8; returns eax): see the file header */
uint32_t CC_THISCALL S4R_SideBarRecordFill_41E0B0(void *self, void *recordPtr, uint8_t flag)
{
    SideBarRoleView *const role = static_cast<SideBarRoleView *>(self);
    SideBarRecord10 *const record = static_cast<SideBarRecord10 *>(recordPtr);

    game::simulation::CBuilding *const building =
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[role->buildingIndex]);
    const int32_t cell = building->CellOfPoint4C();
    const uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
    const uint16_t sectorId = game::map::TileRecord::At(tile).EcoSector();
    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorId);

    record->kind = 0x10;
    __builtin_memcpy(record->bytes, sector->bytes358, sizeof(record->bytes));
    const int32_t left = static_cast<int32_t>(sector->Word24(1)) - static_cast<int32_t>(sector->word20);
    record->count = left > 0 ? left : 0;

    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    /* the original returns SendAMessage's whole eax; without an engine its eax is the null engine pointer */
    return events != nullptr ? (events->SendAMessage(event) ? 1u : 0u) : 0u;
}
