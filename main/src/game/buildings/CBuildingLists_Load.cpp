/*
 * CBuildingLists_Load.cpp - CBuildingLists::Load (0x424360, thiscall, ret 4): the building chunks of a save.
 */
#include "s4.h"
#include "game/buildings/CBuildingLists.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/CIStringStream.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"

namespace {

/* virtual slot 3 of a loaded building object (CBuilding::Refresh, 0x41F270, or the override of the class) */
constexpr int kRefreshSlot = 3;
using BuildingRefreshFn = void (CC_THISCALL *)(void *);

}

namespace game::buildings {

void CBuildingLists::Load(io::CMapFile &file)
{
    S4R_Trace("BuildingMgr load");
    uint32_t extra = 0;
    const uint8_t *data = file.FindChunk(0xA2, 0, &extra, nullptr);
    if (data == nullptr)
        return;

    msvc6::MsvcString text;
    text.Init(reinterpret_cast<const char *>(data));
    msvc6::UnwindGuard freeText([&] { text.Free(); });
    io::stream::CIStringStream in;
    const uint32_t oldMask = in.Construct(text);
    msvc6::UnwindGuard destroyStream([&] { in.Destroy(); });

    unsigned version; /* the stream writes it */
    in.Stream() >> &version;
    if (version != 1 && version != 2)
        game::persistence::ThrowInvalidEntityVersion();

    if (version == 2) {
        for (int player = 0; player < kPlayers; ++player) {
            in.Stream() >> &manakopterHallTime[player];
            in.Stream() >> &manakopterHallCount[player];
            for (int hall = 0; hall < kHallsPerPlayer; ++hall)
                in.Stream() >> reinterpret_cast<int *>(&manakopterHalls[player][hall]);
        }
    }

    in.Stream() >> &buildingCount;
    for (int player = 0; player < kPlayers; ++player)
        for (int kind = 0; kind < kBuildingTypes; ++kind)
            in.Stream() >> reinterpret_cast<unsigned *>(&first[player][kind]);
    for (int player = 0; player < kPlayers; ++player)
        for (int kind = 0; kind < kBuildingTypes; ++kind) {
            in.Stream() >> reinterpret_cast<unsigned *>(&counts[player][kind].underConstruction);
            in.Stream() >> reinterpret_cast<unsigned *>(&counts[player][kind].finished);
        }
    for (int player = 0; player < kPlayers; ++player)
        for (int kind = 0; kind < kBuildingTypes; ++kind)
            in.Stream() >> reinterpret_cast<int *>(&cursor[player][kind]);

    unsigned count = 0;
    in.Stream() >> &count;
    for (unsigned i = 0; i < count; ++i) {
        void *const building = S4R_PersistenceRegistry_ReadObject(&in.Stream());
        if (building != nullptr) {
            void *const *const vtable = *static_cast<void *const *const *>(building);
            reinterpret_cast<BuildingRefreshFn>(vtable[kRefreshSlot])(building);
        }
    }
    in.RestoreMask(oldMask);

    /* chunk 0xB6: two header bytes, then the scratch grids and the site grids. The original does not check for a missing
       chunk. */
    uint32_t gridSize = 0;
    const uint8_t *const grids = file.FindChunk(0xB6, 0, &extra, &gridSize);
    const uint8_t *source = grids + 2;
    __builtin_memcpy(scratchHeights, source, sizeof(scratchHeights));
    source += sizeof(scratchHeights);
    __builtin_memcpy(scratchMarks, source, sizeof(scratchMarks));
    source += sizeof(scratchMarks);
    __builtin_memcpy(siteGrids, source, sizeof(siteGrids));
    file.ReleaseChunk(0xB6, 0);
}

static_assert(sizeof(CBuildingLists::scratchHeights) == 0x400, "0x100 dwords");
static_assert(sizeof(CBuildingLists::scratchMarks) == 0x400, "0x100 dwords");
static_assert(sizeof(CBuildingLists::siteGrids) == 0x10E43 * 4 + 2, "0x10E43 dwords and a word");

}

/* 0x424360 (ret 4) */
void CC_THISCALL S4R_CBuildingLists_Load(game::buildings::CBuildingLists *self, io::CMapFile *file)
{
    self->Load(*file);
    S4R_NO_TAIL_JUMP();
}
