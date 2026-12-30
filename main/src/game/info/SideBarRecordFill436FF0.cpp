/* game/info/SideBarRecordFill436FF0.cpp - the original 0x436FF0 (thiscall, self in ecx; the record and the flag on the stack; ret 8).
   The sibling of SideBarRecordFill436E20 (0x436E20). The self is a production building role (CProductionBuildingRole: ownerId
   names the building, listC is the byte list); the record is CWeaponSideBarInfo. The cell of the building (CBuilding::CellOfPoint4C) gives the tile id (Landscape::TileIds), the tile record gives the eco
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
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/info/CWeaponSideBarInfo.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/EvnEventType.hpp"

/* 0x436FF0 (thiscall: self in ecx; two stack arguments; ret 8; void): see the file header */
void CC_THISCALL S4R_SideBarRecordFill_436FF0(void *self, void *recordPtr, uint8_t flag)
{
    game::roles::buildings::CProductionBuildingRole *const role = static_cast<game::roles::buildings::CProductionBuildingRole *>(self);
    game::info::CWeaponSideBarInfo *const record = static_cast<game::info::CWeaponSideBarInfo *>(recordPtr);

    game::simulation::CBuilding *const building =
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[role->ownerId]);
    const int32_t cell = building->CellOfPoint4C();
    const uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
    const uint16_t sectorId = game::map::TileRecord::At(tile).EcoSector();
    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorId);
    const uint8_t *const sectorList =
        reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(sector->roundRobinAmountsType16.begin));

    for (uint32_t i = 0;; ++i) {
        uint8_t *const begin = role->listC;
        if (begin == nullptr)
            break;
        if (i >= static_cast<uint32_t>(role->listCEnd - begin))
            break;
        /* not range checked against the record's four entries, as in the original */
        game::info::CWeaponSideBarInfo::Record &entry = (record->records + 0)[i];
        entry.code = begin[i];
        entry.value = static_cast<int32_t>(sectorList[i]);
        entry.percent = sector->ByteV3A8(i);
    }

    record->firstDword = 0x0B;
    record->flag08 = (sector->byte384 == 0x64) ? 1 : 0;

    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoSubPanelRefresh : engine::EvnEventType::kInfoSubPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(recordPtr)));
    if (engine::IEventEngine::Current() != nullptr)
        engine::IEventEngine::Current()->SendAMessage(event);
}
