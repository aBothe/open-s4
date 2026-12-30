/*
 * RebuiltMapGenerator.hpp - the three random-map exports of MapGenerator.dll (image base 0x1A800000):
 *   InitRandomMap (0x1A8031A0, stdcall, ret 8): sets up the field, the points and the scale for one map.
 *   CreatePreview (0x1A8035C0, stdcall, ret 0xC): draws the preview words of the map into an output buffer.
 *   GenerateRandomMap (0x1A8042B0, stdcall, ret 4): builds the map from the state InitRandomMap set up.
 * The first two leave the _controlfp result of the restore call in eax (the stdcall return value).
 * These replace the DLL, which the launcher takes out of the game's imports; CRandomMaps calls them.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_REBUILTMAPGENERATOR_HPP
#define S4R_ENGINE_MAPGENERATOR_REBUILTMAPGENERATOR_HPP

#include "msvc6.h"
#include "engine/mapgenerator/CellField.hpp"
#include "engine/mapgenerator/MapGenDiamondD.hpp"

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
    static WordGrid *&WorkGrid() { static WordGrid *grid; return grid; }

    /* 0x1A8031A0 (stdcall, ret 8): host is the CMapGeneratorHost object (slot calls), params the 0x2E-dword block.
     * Returns eax of the final _controlfp(saved, 0x30F031F) call. */
    static int32_t InitRandomMap(IMapGeneratorHost *host, RandomMapParams *params);

    /* 0x1A8035C0 (stdcall, ret 0xC): unused is the first argument (never read); out receives Width*Width words; width is
     * the preview width. Returns eax of the final _controlfp call. */
    static int32_t CreatePreview(void *unused, uint16_t *out, int32_t width);

    /* the generator's globals (the addresses are those of the original DLL); the ones that other classes read are stored
     * there */
    static CellField *&FieldObject() { static CellField *field; return field; }          /* 0x1A80906C */
    static MapGenPointTriple **&PointList() { return CellField::PointList(); }           /* 0x1A809068 */
    static uint8_t &PointCount() { return CellField::PointCount(); }                     /* 0x1A809038 */
    static int32_t &FieldExtent() { static int32_t extent; return extent; }             /* 0x1A80903C: Extent + 9 */
    static int32_t &PickMode() { return CellField::PickModeWord(); }                     /* 0x1A809054: Mode */
    static int32_t &Budget() { static int32_t budget; return budget; }                  /* 0x1A80904C */
    static uint32_t &Seed() { static uint32_t seed; return seed; }                      /* 0x1A809048 */
    static uint8_t &Flags44() { static uint8_t flags; return flags; }                   /* 0x1A809044 */
    static uint16_t *&PreviewWords() { return MapGenDiamondD::Words(); }                /* 0x1A809074 */
    static int32_t &PreviewWidth() { static int32_t width; return width; }              /* 0x1A809078 */

    /* MSVCRT's _controlfp, which sets the x87 and the SSE control words */
    static unsigned ControlFp(unsigned newValue, unsigned mask)
    {
        return reinterpret_cast<unsigned(CC_CDECL *)(unsigned, unsigned)>(s4r_slot_crt_controlfp)(newValue, mask);
    }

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

#endif
