/* RandomMapGeneration.cpp - 0x424490; see RandomMapGeneration.hpp. */
#include "views/RandomMapGeneration.hpp"

#include <stdlib.h>
#include <windows.h>

#include "Original.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "views/MapMarks.hpp"
#include "views/MapViewGlobals.hpp"

namespace editor {
namespace views {

namespace {

constexpr int32_t kGeneratorVersion = 5;
/* the vtable of the editor's IMapGeneratorHost, which is its only member */
constexpr uintptr_t kHostVtable = 0x445C0C;

using VersionFunction = int32_t(CC_STDCALL *)();
using InitFunction = void(CC_STDCALL *)(void *host, RandomMapParameters *parameters);
using GenerateFunction = bool(CC_STDCALL *)(void *host);
using SetLayerAccessFunction = void(CC_STDCALL *)(void *engine, int32_t size, void *cells);

} // namespace

uint32_t CC_CDECL S4R_GenerateRandomMap(RandomMapParameters parameters) {
    if (OriginalGlobal<VersionFunction>(0x4452D8)() != kGeneratorVersion) {
        mainwindow::LoadTextBuffers(0x211, 0x189, 0);
        return MessageBoxA(GetActiveWindow(), mainwindow::MessageTextBuffer(),
                           mainwindow::MessageCaptionBuffer(), MB_ICONEXCLAMATION);
    }
    Original<void(CC_CDECL *)()>(0x41BAA0)();
    if (Original<int32_t(CC_CDECL *)(int32_t)>(0x41B790)(ViewMapSize()) == 0)
        /* rethrow with no exception in flight, as the original */
        Original<void(CC_STDCALL *)(void *, void *)>(0x444624)(nullptr, nullptr);

    uintptr_t *host = static_cast<uintptr_t *>(malloc(sizeof(uintptr_t)));
    if (host == nullptr)
        return 0;
    *host = kHostVtable;

    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    parameters.playerCount = setup.SlotCount();
    for (int32_t slot = 1; slot - 1 < parameters.playerCount; ++slot) {
        RandomMapParameters::Player &player = parameters.players[slot - 1];
        player.size = 0x10;
        player.firstValue = setup.SlotFirstValue(slot);
        player.isComputer = setup.CellSecondByte(slot, 0) == 2 ? 1 : 0;
    }

    OriginalGlobal<InitFunction>(0x4452DC)(host, &parameters);
    OriginalGlobal<GenerateFunction>(0x4452E0)(host);
    void *engine = ViewGfxEngine();
    if (engine != nullptr)
        OriginalGlobal<SetLayerAccessFunction>(0x4450A4)(engine, ViewMapSize(), ViewGroundCells());
    S4R_RefreshMapMarks(ViewMapSize(), 1);
    return Original<uint32_t(CC_CDECL *)(void *)>(0x44452E)(host);
}

} // namespace views
} // namespace editor
