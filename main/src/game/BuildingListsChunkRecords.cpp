/* game/BuildingListsChunkRecords.cpp - 0x426AD0, CBuildingLists method (this = edi), thiscall, two stack arguments (map, chunk id), ret 8.
 *
 * Listing in short:
 *   chunkRecordsLoading = 1; count = 0; records = map->FindChunk(chunkId, 0, &count, 0) (0x4043E0, thiscall, ret 0x10);
 *   for i in 0 .. count-1 (signed), record = records + 0x14 * i:
 *     if record.type == 0 skip;
 *     b = PlaceBuilding(this, x, y, player, type, 0) (0x424750, ret 0x14); if b == 0 skip;
 *     building = table_738A4C[b];
 *     if 0x4262E0(building->word at +0xC) && record.markFlag: for k in 0..8: for j < counts[k]: 0x426C20(this, b, k);
 *     a = 0x426310(type); c = 0x426340(type) (both cdecl, bool);
 *     if (a || c): 0x42A690 on building->[+0x58] with building (thiscall, ret 4);
 *       if c: building's virtual slot 3 (+0xC) on building.
 *   map->ReleaseChunk(chunkId, 0) (0x404780, thiscall, ret 8); chunkRecordsLoading = 0.
 * The virtual call on the building is left virtual on purpose: its target is not known to be a direct call. */
#include "game/simulation/CObjectList.hpp"
#include "s4.h"
#include "game/BuildingListsChunkRecords.hpp"
#include "game/buildings/BuildingChunkRecord.hpp"
#include "io/CMapFile.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/PlaceSettlerNearBuilding.hpp"
#include "game/roles/TypedBuildingRole.hpp"

namespace {

constexpr uintptr_t kRecordStride = 0x14u;                   /* bytes per record of the chunk */
const auto kFindChunkCallee = &S4R_CMapFile_FindChunk; /* 0x4043E0: thiscall on the map (chunk id, 0, &count, 0); ret 0x10 */
const auto kPlaceBuildingCallee = &S4R_CBuildingLists_PlaceBuilding424750; /* 0x424750: thiscall (x, y, player, type, 0); ret 0x14 */
const auto kStateTestCallee = &S4R_CBuilding_StateTest; /* 0x4262E0: cdecl (word); returns bool */
const auto kMarkCallee = &S4R_PlaceSettlerNearBuilding; /* 0x426C20: stdcall (building id, k); ret 8; ecx is not read */
const auto kTypeTestACallee = &S4R_CBuilding_IsTypeGroupA; /* 0x426310: cdecl (type); returns bool */
const auto kTypeTestCCallee = &S4R_CBuilding_IsTypeGroupB; /* 0x426340: cdecl (type); returns bool */
const auto kRoleMarkCallee = &S4R_TypedBuildingRole_MarkMaskCells42A690; /* 0x42A690: thiscall on building->[+0x58] (building); ret 4 */
const auto kReleaseChunkCallee = &S4R_CMapFile_ReleaseChunk; /* 0x404780: thiscall on the map (chunk id, 0); ret 8 */

constexpr uintptr_t kBuildingStateWordOffset = 0x0Cu;        /* word read by 0x4262E0 */
constexpr uintptr_t kBuildingRoleOffset = 0x58u;             /* dword: the role object of the building */
constexpr uint32_t kVirtualSlotCallOffset = 3u * 4u;         /* the virtual slot +0xC of the building */

typedef void *(CC_THISCALL *FindChunkFn)(void *map, int32_t chunkId, int32_t zero1, uint32_t *count, int32_t zero2);
typedef int32_t (CC_THISCALL *PlaceBuildingFn)(void *self, int32_t x, int32_t y, int32_t player, int32_t type, int32_t zero);
typedef uint8_t (CC_CDECL *StateTestFn)(uint32_t word);
typedef void (CC_STDCALL *MarkFn)(uint32_t building, uint32_t k);
typedef uint8_t (CC_CDECL *TypeTestFn)(uint32_t type);
typedef void (CC_THISCALL *RoleMarkFn)(void *role, void *building);
typedef void (CC_THISCALL *ReleaseChunkFn)(void *map, int32_t chunkId, int32_t zero);

void *BuildingById(uint32_t id)
{
    return reinterpret_cast<void *const *>(game::simulation::CObjectList::Instance().entries)[id];
}

} /* namespace */

void CC_THISCALL S4R_CBuildingLists_LoadChunkRecords426AD0(game::buildings::CBuildingLists *self, io::CMapFile *map, int32_t chunkId)
{
    self->chunkRecordsLoading = 1;

    uint32_t count = 0;
    const uint8_t *records = static_cast<const uint8_t *>(
        reinterpret_cast<FindChunkFn>(reinterpret_cast<void *>(kFindChunkCallee))(map, chunkId, 0, &count, 0));

    const int32_t recordCount = static_cast<int32_t>(count);
    for (int32_t i = 0; i < recordCount; ++i) {
        const game::buildings::BuildingChunkRecord *record =
            reinterpret_cast<const game::buildings::BuildingChunkRecord *>(records + kRecordStride * static_cast<uintptr_t>(i));
        const uint32_t type = record->type;
        if (type == 0) {
            continue;
        }

        const int32_t placed = reinterpret_cast<PlaceBuildingFn>(kPlaceBuildingCallee)(
            self, static_cast<int32_t>(record->x), static_cast<int32_t>(record->y), static_cast<int32_t>(record->player),
            static_cast<int32_t>(type), 0);
        if (placed == 0) {
            continue;
        }

        void *building = BuildingById(static_cast<uint32_t>(placed));
        const uint32_t stateWord = *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(building)) + kBuildingStateWordOffset);
        if (reinterpret_cast<StateTestFn>(kStateTestCallee)(stateWord) != 0 && record->markFlag != 0) {
            for (uint32_t k = 0; k < 9u; ++k) {
                for (uint32_t j = 0; j < record->counts[k]; ++j) {
                    reinterpret_cast<MarkFn>(kMarkCallee)(static_cast<uint32_t>(placed), static_cast<uint32_t>(k));
                }
            }
        }

        const bool typeA = reinterpret_cast<TypeTestFn>(kTypeTestACallee)(type) != 0;
        const bool typeC = reinterpret_cast<TypeTestFn>(kTypeTestCCallee)(type) != 0;
        if (typeA || typeC) {
            void *role = *reinterpret_cast<void *const *>(reinterpret_cast<uintptr_t>(building) + kBuildingRoleOffset);
            reinterpret_cast<RoleMarkFn>(kRoleMarkCallee)(role, building);
            if (typeC) {
                void **vtable = *reinterpret_cast<void ***>(building);
                reinterpret_cast<void (CC_THISCALL *)(void *)>(vtable[kVirtualSlotCallOffset / 4u])(building);
            }
        }
    }

    reinterpret_cast<ReleaseChunkFn>(reinterpret_cast<void *>(kReleaseChunkCallee))(map, chunkId, 0);
    self->chunkRecordsLoading = 0;
}
