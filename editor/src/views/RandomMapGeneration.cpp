/* RandomMapGeneration.cpp - 0x424490; see RandomMapGeneration.hpp. */
#include "world/MapGrids.hpp"
#include "views/RandomMapGeneration.hpp"

#include <stdlib.h>
#include <windows.h>

#include "Original.hpp"
#include "engine/mapgenerator/RebuiltMapGenerator.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "views/MapGeneratorHost.hpp"
#include "views/MapMarks.hpp"
#include "views/MapViewGlobals.hpp"
#include "imports/GfxEngineImports.hpp"

namespace editor {
namespace views {

namespace {

using SetLayerAccessFunction = void(CC_STDCALL *)(void *engine, int32_t size, void *cells);

} // namespace

uint32_t CC_CDECL S4R_GenerateRandomMap(RandomMapParameters parameters) {
    world::MapGrids::Release();
    if (world::MapGrids::Allocate(ViewMapSize()) == 0)
        /* rethrow with no exception in flight, as the original */
        msvc6::CxxThrowException(nullptr, nullptr);

    /* the host the generator calls back (the original checks the version of MapGenerator.dll first) */
    void *hostStorage = malloc(sizeof(MapGeneratorHost));
    if (hostStorage == nullptr)
        return 0;
    MapGeneratorHost *host = new (hostStorage) MapGeneratorHost();

    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    parameters.playerCount = setup.SlotCount();
    for (int32_t slot = 1; slot - 1 < parameters.playerCount; ++slot) {
        RandomMapParameters::Player &player = parameters.players[slot - 1];
        player.size = 0x10;
        player.firstValue = setup.SlotFirstValue(slot);
        player.isComputer = setup.CellSecondByte(slot, 0) == 2 ? 1 : 0;
    }

    static_assert(sizeof(engine::mapgenerator::RandomMapParams) == sizeof(RandomMapParameters), "one parameter block");
    engine::mapgenerator::RebuiltMapGenerator::InitRandomMap(
        host, reinterpret_cast<engine::mapgenerator::RandomMapParams *>(&parameters));
    engine::mapgenerator::RebuiltMapGenerator::GenerateRandomMap(host);
    void *engine = ViewGfxEngine();
    if (engine != nullptr)
        ::editor::imports::gfxengine::SetGfxLayerAccess()(engine, ViewMapSize(), ViewGroundCells());
    S4R_RefreshMapMarks(ViewMapSize(), 1);
    free(hostStorage);
    return 0;
}

} // namespace views
} // namespace editor
