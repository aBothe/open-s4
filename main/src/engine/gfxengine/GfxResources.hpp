/*
 * GfxResources.hpp - GfxResources: the cursors and bitmaps of the graphics engine, read at run time from the
 * GfxEngine.dll beside S4Rebuild.exe. The file is read as data (PeResourceFile): it is not loaded.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXRESOURCES_HPP
#define S4R_ENGINE_GFXENGINE_GFXRESOURCES_HPP

#include "msvc6.h"

namespace engine::gfxengine {

class PeResourceFile;

class GfxResources {
public:
    static constexpr int kCursorCount = 36;

    /* the cursor groups, in the order of GfxCursorState::Cursors() */
    static const uint16_t kCursorIds[kCursorCount];

    /* the bitmaps the software mouse pointers of the two scroll modes are drawn from */
    static constexpr uint16_t kMoveCursorBitmap = 115;
    static constexpr uint16_t kZoomCursorBitmap = 116;

    static HCURSOR Cursor(uint16_t id);
    static HBITMAP Bitmap(uint16_t id);

private:
    /* read on the first use and kept; NULL (and a log line) when the file cannot be read */
    static const PeResourceFile *File();
    static HCURSOR CreateCursorFromFile(uint16_t id);
};

} // namespace engine::gfxengine

#endif
