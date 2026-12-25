/* game/info/SideBarRecordFill436E20.cpp - the original 0x436E20 (thiscall, self in ecx; the record and the flag on the stack; ret 8).
   The self is a role whose building index is the word at +6 (the object table at 0x738A4C) and whose byte list is the vector at
   +0x1A4 (begin) and +0x1A8 (end); the role is not named in the repo, so the fields are overlaid here.
   The record gets kind 0x0C at +4. The cell of the building (CBuilding::CellOfPoint4C) gives the tile id (Landscape::TileIds), the tile
   record gives the eco sector (TileRecord::EcoSector), and the sector's byte list (a pointer at +0x368 of the sector, not named in
   CEcoSector) is read in step with the role's byte list: for each byte v of the role's list at index i, v-4 selects the record field:
   4 -> +8, 18 -> +9, 25 -> +0xA, 27 -> +0xB, 29 -> +0xC, 31 -> +0xD, 28 -> +0xE (each takes the sector byte at index i); the index
   goes up by one for every byte, mapped or not. The event is 0x25E (kInfoSubPanelRefresh) when the flag is nonzero, else 0x25F
   (kInfoSubPanelOpen), with the record as its lParam; it is sent when the event engine exists. The original does not zero the record.
   As in the original, a building id with no object or a sector with no byte list is not checked (the original crashes there too). */
#include "s4.h"
#include "msvc6.h"
#include "game/info/SideBarRecordFill436E20.hpp"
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
    uint8_t  pad08[0x1A4 - 0x08];
    uint8_t *listBegin;      /* +0x1A4: the byte list (begin) */
    uint8_t *listEnd;        /* +0x1A8: the byte list (end) */
};

static_assert(offsetof(SideBarRoleView, buildingIndex) == 0x06, "buildingIndex");
static_assert(offsetof(SideBarRoleView, listBegin) == 0x1A4, "listBegin");
static_assert(offsetof(SideBarRoleView, listEnd) == 0x1A8, "listEnd");

/* the record the command fills (the class is not known: a side bar record of kind 0x0C) */
struct SideBarRecord {
    uint32_t head;  /* +0x00: not written by the original */
    uint32_t kind;  /* +0x04: 0x0C */
    uint8_t  b08;   /* +0x08 */
    uint8_t  b09;   /* +0x09 */
    uint8_t  b0A;   /* +0x0A */
    uint8_t  b0B;   /* +0x0B */
    uint8_t  b0C;   /* +0x0C */
    uint8_t  b0D;   /* +0x0D */
    uint8_t  b0E;   /* +0x0E */
};

static_assert(offsetof(SideBarRecord, kind) == 0x04, "kind");
static_assert(offsetof(SideBarRecord, b08) == 0x08, "b08");
static_assert(offsetof(SideBarRecord, b0E) == 0x0E, "b0E");

/* the sector's byte list: the pointer at +0x368 of the eco sector */
uint8_t *SectorByteList(game::ecosector::CEcoSector *sector)
{
    return *reinterpret_cast<uint8_t **>(reinterpret_cast<uint8_t *>(sector) + 0x368);
}

} /* namespace */

/* 0x436E20 (thiscall: self in ecx; two stack arguments; ret 8; void): see the file header */
void CC_THISCALL S4R_SideBarRecordFill_436E20(void *self, void *recordPtr, uint8_t flag)
{
    SideBarRoleView *const role = static_cast<SideBarRoleView *>(self);
    SideBarRecord *const record = static_cast<SideBarRecord *>(recordPtr);

    game::simulation::CBuilding *const building =
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[role->buildingIndex]);
    const int32_t cell = building->CellOfPoint4C();
    const uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
    const uint16_t sectorId = game::map::TileRecord::At(tile).EcoSector();
    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorId);
    const uint8_t *const sectorBytes = SectorByteList(sector);

    record->kind = 0x0C;
    uint32_t index = 0;
    while (role->listBegin != nullptr) {
        const uint32_t size = static_cast<uint32_t>(role->listEnd - role->listBegin);
        if (index >= size)
            break;
        const uint8_t value = role->listBegin[index];
        const uint32_t selector = static_cast<uint32_t>(value) - 4u;
        if (selector == 0x00) {
            record->b08 = sectorBytes[index];
        } else if (selector == 0x0E) {
            record->b09 = sectorBytes[index];
        } else if (selector == 0x15) {
            record->b0A = sectorBytes[index];
        } else if (selector == 0x17) {
            record->b0B = sectorBytes[index];
        } else if (selector == 0x19) {
            record->b0C = sectorBytes[index];
        } else if (selector == 0x1B) {
            record->b0D = sectorBytes[index];
        } else if (selector == 0x18) {
            record->b0E = sectorBytes[index];
        }
        ++index;
    }

    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
    if (engine::IEventEngine::Current() != nullptr)
        engine::IEventEngine::Current()->SendAMessage(event);
}
