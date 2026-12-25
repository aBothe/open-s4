/* game/info/SideBarRecordFill436FF0.cpp - the original 0x436FF0 (thiscall, self in ecx; the record and the flag on the stack; ret 8).
   The sibling of SideBarRecordFill436E20 (0x436E20). The self is a role whose building index is the word at +6 (the object table at
   0x738A4C) and whose byte list is the vector at +0x1A4 (begin) and +0x1A8 (end); the role is not named in the repo, so the fields are
   overlaid here. The cell of the building (CBuilding::CellOfPoint4C) gives the tile id (Landscape::TileIds), the tile record gives the eco
   sector (TileRecord::EcoSector), and the sector gives its byte list at +0x38C (a pointer, not named in CEcoSector) and its byte at +0x384.
   The record gets kind 0x0B at +4 and the flag byte +8 = (sector byte at +0x384 == 0x64). For each index i below the role's list size, a
   12-byte entry at record+0xC+12*i gets: kind = list[i] (+0), the byte of the sector's list at +0x38C at index i, zero-extended as a dword
   (+4), and CEcoSector::ByteV3A8(i) (+8). The event is 0x25E (kInfoSubPanelRefresh) when the flag is nonzero, else 0x25F
   (kInfoSubPanelOpen), with the record as its lParam (wParam 0), sent when the event engine exists.
   As in the original, a sector that does not exist is not checked (the original crashes there too). */
#include "s4.h"
#include "msvc6.h"
#include "game/info/SideBarRecordFill436FF0.hpp"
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
struct SideBarRoleView36FF0 {
    uint8_t  pad00[0x06];
    uint16_t buildingIndex;  /* +0x06: the index of the building in the object table */
    uint8_t  pad08[0x1A4 - 0x08];
    uint8_t *listBegin;      /* +0x1A4: the byte list (begin) */
    uint8_t *listEnd;        /* +0x1A8: the byte list (end) */
};

static_assert(offsetof(SideBarRoleView36FF0, buildingIndex) == 0x06, "buildingIndex");
static_assert(offsetof(SideBarRoleView36FF0, listBegin) == 0x1A4, "listBegin");
static_assert(offsetof(SideBarRoleView36FF0, listEnd) == 0x1A8, "listEnd");

/* the record's head (the class is not known: a side bar record of kind 0x0B); the 12-byte entries follow from +0xC */
struct SideBarRecord36FF0 {
    uint32_t head;     /* +0x00: not written by the original */
    uint32_t kind;     /* +0x04: 0x0B */
    uint8_t  flag08;   /* +0x08: sector byte 384 == 0x64 */
    uint8_t  pad09[3]; /* +0x09..+0x0B */
};

static_assert(sizeof(SideBarRecord36FF0) == 0x0C, "SideBarRecord36FF0 size");
static_assert(offsetof(SideBarRecord36FF0, kind) == 0x04, "kind");
static_assert(offsetof(SideBarRecord36FF0, flag08) == 0x08, "flag08");

/* one entry of the record's list */
struct SideBarEntry36FF0 {
    uint8_t  kind;     /* +0: the role's list byte */
    uint8_t  pad01[3];
    uint32_t value;    /* +4: the sector's byte at +0x38C, zero-extended */
    uint8_t  result;   /* +8: ByteV3A8 of the sector at the index */
    uint8_t  pad09[3];
};

static_assert(sizeof(SideBarEntry36FF0) == 12, "SideBarEntry36FF0 size");
static_assert(offsetof(SideBarEntry36FF0, value) == 4, "value");
static_assert(offsetof(SideBarEntry36FF0, result) == 8, "result");

} /* namespace */

/* 0x436FF0 (thiscall: self in ecx; two stack arguments; ret 8; void): see the file header */
void CC_THISCALL S4R_SideBarRecordFill_436FF0(void *self, void *recordPtr, uint8_t flag)
{
    SideBarRoleView36FF0 *const role = static_cast<SideBarRoleView36FF0 *>(self);
    SideBarRecord36FF0 *const record = static_cast<SideBarRecord36FF0 *>(recordPtr);
    uint8_t *const recordBytes = static_cast<uint8_t *>(recordPtr);

    game::simulation::CBuilding *const building =
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[role->buildingIndex]);
    const int32_t cell = building->CellOfPoint4C();
    const uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
    const uint16_t sectorId = game::map::TileRecord::At(tile).EcoSector();
    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorId);
    const uint8_t *const sectorList = *reinterpret_cast<const uint8_t *const *>(reinterpret_cast<const uint8_t *>(sector) + 0x38C);

    for (uint32_t i = 0;; ++i) {
        uint8_t *const begin = role->listBegin;
        if (begin == nullptr)
            break;
        if (i >= static_cast<uint32_t>(role->listEnd - begin))
            break;
        SideBarEntry36FF0 *const entry =
            reinterpret_cast<SideBarEntry36FF0 *>(recordBytes + 0x0C + 12 * i);
        entry->kind = begin[i];
        entry->value = sectorList[i];
        entry->result = sector->ByteV3A8(i);
    }

    record->kind = 0x0B;
    record->flag08 = (sector->byte384 == 0x64) ? 1 : 0;

    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(recordPtr)));
    if (engine::IEventEngine::Current() != nullptr)
        engine::IEventEngine::Current()->SendAMessage(event);
}
