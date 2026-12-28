/*
 * RebuiltMapGenerator.hpp - the three random-map exports of MapGenerator.dll (image base 0x1A800000):
 *   InitRandomMap (0x1A8031A0, stdcall, ret 8): sets up the field, the points and the scale for one map.
 *   CreatePreview (0x1A8035C0, stdcall, ret 0xC): draws the preview words of the map into an output buffer.
 *   GenerateRandomMap (0x1A8042B0, stdcall, ret 4): builds the map from the state InitRandomMap set up.
 * The first two leave the _controlfp result of the restore call in eax (the stdcall return value).
 * The DLL globals they use are accessors below; the ones owned by other classes are read through those classes.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_REBUILTMAPGENERATOR_HPP
#define S4R_ENGINE_MAPGENERATOR_REBUILTMAPGENERATOR_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/IMapGeneratorHost.hpp"
#include "engine/mapgenerator/RandomMapParams.hpp"
#include "engine/mapgenerator/CellField.hpp"
#include "engine/mapgenerator/MapGenPointTriple.hpp"
#include "engine/mapgenerator/GenerateState.hpp"
#include "engine/mapgenerator/MapGenRandomSource.hpp"
#include "engine/mapgenerator/WordGrid.hpp"

namespace engine {
namespace mapgenerator {

class RebuiltMapGenerator {
public:
    /* 0x1A8042B0 GenerateRandomMap (stdcall, ret 4): the whole generation, in RebuiltMapGenerator_Generate.cpp.
     * Returns 0 when the primary grid is null, else al = 1 over the eax of the final _controlfp call. */
    static int32_t GenerateRandomMap(IMapGeneratorHost *host);

    /* the work grid at 0x1A809064 (a WordGrid, built by GenerateRandomMap) */
    static WordGrid *&WorkGrid() { return *reinterpret_cast<WordGrid **>(0x1A809064u); }

    /* 0x1A8031A0 (stdcall, ret 8): host is the CMapGeneratorHost object (slot calls), params the 0x2E-dword block.
     * Returns eax of the final _controlfp(saved, 0x30F031F) call. */
    static int32_t InitRandomMap(IMapGeneratorHost *host, RandomMapParams *params);

    /* 0x1A8035C0 (stdcall, ret 0xC): unused is the first argument (never read); out receives Width*Width words; width is
     * the preview width. Returns eax of the final _controlfp call. */
    static int32_t CreatePreview(void *unused, uint16_t *out, int32_t width);

    /* 0x1A803180 (stdcall, three arguments: hinstDLL, reason, reserved; ret 0xC; returns 1 in eax): the DllMain body that the
     * CRT entry (0x1A807E07) calls. Stores the module handle in the global 0x1A809040 and returns TRUE for every reason. */
    static int32_t StoreModuleHandle(void *module, uint32_t reason, void *reserved);

    /* globals owned by this export pair (0x1A809xxx), read and written in place as the DLL does */
    static CellField *&FieldObject() { return *reinterpret_cast<CellField **>(0x1A80906Cu); }           /* 0x1A80906C */
    static MapGenPointTriple **&PointList() { return *reinterpret_cast<MapGenPointTriple ***>(0x1A809068u); } /* 0x1A809068 */
    static uint8_t &PointCount() { return *reinterpret_cast<uint8_t *>(0x1A809038u); }                /* 0x1A809038 */
    static int32_t &FieldExtent() { return *reinterpret_cast<int32_t *>(0x1A80903Cu); }               /* 0x1A80903C: Extent + 9 */
    static int32_t &PickMode() { return *reinterpret_cast<int32_t *>(0x1A809054u); }                  /* 0x1A809054: Mode */
    static int32_t &Budget() { return *reinterpret_cast<int32_t *>(0x1A80904Cu); }                    /* 0x1A80904C */
    static uint32_t &Seed() { return *reinterpret_cast<uint32_t *>(0x1A809048u); }                    /* 0x1A809048 */
    static uint8_t &Flags44() { return *reinterpret_cast<uint8_t *>(0x1A809044u); }                   /* 0x1A809044 */
    static uint16_t *&PreviewWords() { return *reinterpret_cast<uint16_t **>(0x1A809074u); }          /* 0x1A809074 */
    static int32_t &PreviewWidth() { return *reinterpret_cast<int32_t *>(0x1A809078u); }              /* 0x1A809078 */
    /* the module handle that StoreModuleHandle writes; no code of the DLL reads it back (a guess from the listing) */
    static void *&ModuleHandle() { return *reinterpret_cast<void **>(0x1A809040u); }                  /* 0x1A809040 */

private:
    /* the parts of GenerateRandomMap, in the order they run (the listing addresses are in the .cpp) */
    static void GenerateSetup(IMapGeneratorHost *host, GenerateState &state);
    static void DrawLandShapes(const GenerateState &state);
    static void DrawMountainShapes(const GenerateState &state);
    static void DrawDesertAndMeadowShapes(const GenerateState &state);
    static void ConvertBorderKinds();
    static void CarveRivers(const GenerateState &state);
    static void PlaceMineralSpots();
    static void ScatterMinerals(MapGenRandomSource &source);
    static void FinishTerrain();
    static void ClearStartAreas();
    static void PlaceObjects(const GenerateState &state);
    static void ReleaseGenerator();
};

} // namespace mapgenerator
} // namespace engine

/* the hook thunk of StoreModuleHandle (stdcall, ret 0xC), defined at the end of RebuiltMapGenerator.cpp */
int32_t CC_STDCALL MapGenHook_RebuiltMapGenerator_StoreModuleHandle(void *module, uint32_t reason, void *reserved);

/* hook thunks (the replacements installed at 0x1A8031A0 and 0x1A8035C0; stdcall, the same ret N as the originals) */
int32_t CC_STDCALL MapGenHook_RebuiltMapGenerator_InitRandomMap(engine::mapgenerator::IMapGeneratorHost *host,
                                                                engine::mapgenerator::RandomMapParams *params);
int32_t CC_STDCALL MapGenHook_RebuiltMapGenerator_CreatePreview(void *unused, uint16_t *out, int32_t width);
/* hook thunk (0x1A8042B0; stdcall, ret 4) */
int32_t CC_STDCALL MapGenHook_RebuiltMapGenerator_GenerateRandomMap(engine::mapgenerator::IMapGeneratorHost *host);

#endif
