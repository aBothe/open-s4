/* EditorApplicationView.cpp - CenterViewOnMapIndices (0x405870) */
#include "application/EditorApplicationFunctions.hpp"

#include "application/EditorApplicationGfxEngine.hpp"
#include "application/EditorApplicationGlobals.hpp"

namespace editor::application {

/* 0x405870 (cdecl, two arguments; ret)
 * Guess: scrolls the map view so that the two map indices are in its centre. The GfxEngine export writes the screen
 * offsets of the indices into the two argument slots (its third and fourth parameters point at them), and these
 * offsets are then centred on the output size. Nothing happens without a GfxEngine interface. */
void CenterViewOnMapIndices(int32_t firstArgument, int32_t secondArgument)
{
    void *const engine = GfxEngineInterface();
    if (engine == nullptr)
        return;

    GfxEngineImport<GfxEngineGetScreenOffsetsByMapIndices>(kGfxEngineGetScreenOffsetsByMapIndicesSlot)(
        firstArgument, secondArgument, &secondArgument, &firstArgument);

    const int32_t outputWidth = GfxEngineImport<GfxEngineGetOutputSize>(kGfxEngineGetOutputWidthSlot)(engine);
    const int32_t outputHeight = GfxEngineImport<GfxEngineGetOutputSize>(kGfxEngineGetOutputHeightSlot)(engine);

    const int32_t scrollX = ScrollOffsetX() + (secondArgument - outputWidth / 2);
    const int32_t scrollY = ScrollOffsetY() + (firstArgument - outputHeight / 2);
    ScrollOffsetX() = scrollX;
    ScrollOffsetY() = scrollY;
    GfxEngineImport<GfxEngineSetScrollOffsets>(kGfxEngineSetScrollOffsetsSlot)(engine, scrollX, scrollY);
}

} // namespace editor::application
