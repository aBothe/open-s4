/* game/info/SideBarRecordFill436E20.cpp - the original 0x436E20 (thiscall, self in ecx; the record and the flag on the stack; ret 8).
   The self is a production building role (CProductionBuildingRole: ownerId names the building, listC is the byte list); the record
   is CAddToolSideBarInfo. The record gets kind 0x0C. The cell of the building (CBuilding::CellOfPoint4C) gives the tile id (Landscape::TileIds), the tile
   record gives the eco sector (TileRecord::EcoSector), and the sector's byte list (CEcoSector::roundRobinAmountsType15) is read in step with the role's byte list: for each byte v of the role's list at index i, v-4 selects the record field:
   4 -> counts[0], 18 -> [1], 25 -> [2], 27 -> [3], 29 -> [4], 31 -> [5], 28 -> [6] (each takes the sector byte at index i); the index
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
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/info/CAddToolSideBarInfo.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/EvnEventType.hpp"

/* 0x436E20 (thiscall: self in ecx; two stack arguments; ret 8; void): see the file header */
void CC_THISCALL S4R_SideBarRecordFill_436E20(void *self, void *recordPtr, uint8_t flag)
{
    game::roles::buildings::CProductionBuildingRole *const role = static_cast<game::roles::buildings::CProductionBuildingRole *>(self);
    game::info::CAddToolSideBarInfo *const record = static_cast<game::info::CAddToolSideBarInfo *>(recordPtr);

    game::simulation::CBuilding *const building =
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[role->ownerId]);
    const int32_t cell = building->CellOfPoint4C();
    const uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
    const uint16_t sectorId = game::map::TileRecord::At(tile).EcoSector();
    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorId);
    const uint8_t *const sectorBytes =
        reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(sector->roundRobinAmountsType15.begin));

    record->kind = 0x0C;
    uint32_t index = 0;
    while (role->listC != nullptr) {
        const uint32_t size = static_cast<uint32_t>(role->listCEnd - role->listC);
        if (index >= size)
            break;
        const uint8_t value = role->listC[index];
        const uint32_t selector = static_cast<uint32_t>(value) - 4u;
        if (selector == 0x00) {
            record->counts[0] = static_cast<int8_t>(sectorBytes[index]);
        } else if (selector == 0x0E) {
            record->counts[1] = static_cast<int8_t>(sectorBytes[index]);
        } else if (selector == 0x15) {
            record->counts[2] = static_cast<int8_t>(sectorBytes[index]);
        } else if (selector == 0x17) {
            record->counts[3] = static_cast<int8_t>(sectorBytes[index]);
        } else if (selector == 0x19) {
            record->counts[4] = static_cast<int8_t>(sectorBytes[index]);
        } else if (selector == 0x1B) {
            record->counts[5] = static_cast<int8_t>(sectorBytes[index]);
        } else if (selector == 0x18) {
            record->counts[6] = static_cast<int8_t>(sectorBytes[index]);
        }
        ++index;
    }

    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
    if (engine::IEventEngine::Current() != nullptr)
        engine::IEventEngine::Current()->SendAMessage(event);
}
