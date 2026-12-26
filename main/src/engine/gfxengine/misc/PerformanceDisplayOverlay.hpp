/*
 * PerformanceDisplayOverlay.hpp - PerformanceDisplayOverlay: a few lines of text on top of the frame (no original counterpart).
 * Behind the text is the shade of the wait dialog (the map timer): every other pixel black, the others left out of the blit by the colour key
 * of the GUI dialogs.
 *
 * The text is drawn with GDI into its own small offscreen surface only when it changes, and that surface is blitted onto
 * the final render surface at the end of RenderFrame, after the GUI surfaces. GDI on the final render surface itself
 * (as GfxTemporaryText does) would read the whole frame back from the graphics card in hardware mode.
 */
#ifndef S4R_ENGINE_GFXENGINE_MISC_PERFORMANCEDISPLAYOVERLAY_HPP
#define S4R_ENGINE_GFXENGINE_MISC_PERFORMANCEDISPLAYOVERLAY_HPP

#include "msvc6.h"
#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine::misc {

class PerformanceDisplayOverlay {
public:
    static constexpr int32_t kWidth = 220;
    static constexpr int32_t kLineHeight = 16;
    static constexpr int32_t kLineCount = 3;
    static constexpr int32_t kHeight = kLineCount * kLineHeight + 4;
    static constexpr int32_t kLineBytes = 64;

    /* in a line's text: what stands between these two is drawn in the line's colour, the rest in white */
    static constexpr char kColourBegin = '\1';
    static constexpr char kColourEnd = '\2';

    struct Line {
        char text[kLineBytes];
        uint32_t colour; /* a COLORREF */
    };

    /* shows the lines with the box's right edge at 'right' and its top at 'top' (screen pixels) */
    static void Show(const Line (&lines)[kLineCount], int32_t right, int32_t top);
    static void Hide() { s_visible = false; }

    /* RenderFrame: blits the box onto the final render surface while it is shown */
    static void Draw();
    /* before the device goes away: destroys the surface */
    static void Release();

private:
    static bool CreateSurface();
    static void Paint();
    static void PaintLine(HDC dc, const Line &line, int32_t y);

    static inline Line s_lines[kLineCount] = {};
    static inline GfxSurface *s_surface = nullptr;
    static inline int32_t s_left = 0;
    static inline int32_t s_top = 0;
    static inline bool s_visible = false;
    static inline bool s_changed = false;
    static inline bool s_failed = false; /* the surface could not be made: no retry on this device */
};

} /* namespace engine::gfxengine::misc */

#endif
