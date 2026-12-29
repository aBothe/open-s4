/* game/statistics/CLocalStatisticGraph.hpp - the state of the statistic graph of the panel dialog 0x4C (globals at 0xA30CC0; no vtable):
   one curve, of the local player. The class and field names are guesses from the drawing body 0x5687D0. */
#ifndef S4R_CLOCALSTATISTICGRAPH_HPP
#define S4R_CLOCALSTATISTICGRAPH_HPP

#include "msvc6.h"

namespace game::statistics {

class CLocalStatisticGraph {
public:
    int32_t   labelColumn; /* +0x00 */
    int32_t   series;      /* +0x04 */
    int32_t   mode;        /* +0x08: 0, 1, 2 = archive table A (scaled to the largest value), B, C */
    uint8_t   openInProgress; /* +0x0C: 1 while the open event runs (the mode clicks and 0x5CC do not draw then); a guessed name, from the
                                 writes of the open event 0x56941A and the checks of the clicks */
    uint8_t   pad0D[3];
    float     largest;     /* +0x10: the largest value of the last drawing, at least 10 */
    uint8_t   pad14[2];
    uint8_t   rescale;     /* +0x16: set: take the new largest value and redraw through 0x569260 */
    uint8_t   pad17;
    float     xScale;      /* +0x18 */
    float     yScale;      /* +0x1C */
    uint32_t  pitch;       /* +0x20: of the locked image, in pixels */
    uint16_t *pixels;      /* +0x24 */

    static CLocalStatisticGraph &Instance() { static CLocalStatisticGraph graph{}; return graph; }

    /* 0x6029F8: the constant 299, the width of the plot area and of the panel graphs (exe value, generated) */
    static constexpr float kPlotWidth = 0x1.2bp+8f;
    /* 0x6029FC: the constant 179, the height of the plot area in pixels (the axis marks and the curves use it) */
    static constexpr float kHeight = 0x1.66p+7f;
    static const float &Height() { return kHeight; }

    /* 0x5687D0 (cdecl, no arguments: static object; ret 0; no caller reads eax): draws the graph into the owner image 0x5BF */
    void Draw();

    /* 0x5692C0 (cdecl, no arguments: static object; ret 0; no caller reads eax): the three texts of the mode on dialog 0x4C (controls
     * 0x5C6..0x5C8: the format at 0x661570, then the text of the mode), then labelColumn = 15 and xScale = 299 / 15 (the float at
     * 0x6029F8 times the float at 0x602A08). Nothing else happens when the mode is not 0, 1 or 2. */
    void SetModeTexts();

    /* 0x569220 (cdecl, no arguments; ret 0; no caller reads eax): when the text manager exists (0xA32A3C), dialog 0x4C gets the format
     * 0x661570 on control 0x5C5 and the literal at 0x62CC10 on control 0x5C9. Does not use an object. */
    static void SetHeaderTexts();

    /* 0x568700 (cdecl, no arguments; static; ret 0; no caller reads eax): the axis marks. Lines of colour ConvertRgbToHicol(50, 100, 50)
     * through LineDDA (GDI32, IAT 0x5C10F4) with the callback 0x5691F0: vertical lines at x = 20, 40, ... while x < 299 + 1, from y = 0 to
     * (int)179; then horizontal lines at y = 20, 40, ... while y < 179, from x = 0 to (int)299. The entry tests are 20 > 300 and 20 < 179. */
    static void DrawAxisMarks();

    /* 0x569260 (cdecl, no arguments; static; ret 0; no caller reads eax): the rescale redraw. yScale = (179 - 1) / largest, the x87 quotient
     * stored as a float; the text "format" 0x65D96C with (int)largest goes to control 0x5C4 of dialog 0x4C; then Draw (0x5687D0). */
    static void RedrawRescaled();

    /* 0x5691F0 (stdcall, three arguments, ret 0xC; the LineDDA callback of the axis marks and the curves): the pixel (x, y) of the
     * locked image gets the colour word when y is above 0 (signed compare). The image has pitch words per row, at pixels. */
    static void PlotPoint(int32_t x, int32_t y, uint16_t colour);

    /* 0x5693F0 (cdecl; event, control, parameter; ret 0; returns al): the message procedure of the panel dialog 0x4C, passed to the panel
     * swap. false only without the event engine. See CLocalStatisticGraph_DialogProc.cpp. */
    static bool DialogProc(int32_t event, int32_t control, int32_t parameter);
};

static_assert(offsetof(CLocalStatisticGraph, openInProgress) == 0x0C, "CLocalStatisticGraph::openInProgress");
static_assert(offsetof(CLocalStatisticGraph, mode) == 0x08, "CLocalStatisticGraph::mode");
static_assert(offsetof(CLocalStatisticGraph, largest) == 0x10, "CLocalStatisticGraph::largest");
static_assert(offsetof(CLocalStatisticGraph, rescale) == 0x16, "CLocalStatisticGraph::rescale");
static_assert(offsetof(CLocalStatisticGraph, pixels) == 0x24, "CLocalStatisticGraph::pixels");

} /* namespace game::statistics */

void CC_CDECL S4R_CLocalStatisticGraph_Draw(); /* 0x5687D0 */
void CC_CDECL S4R_CLocalStatisticGraph_SetModeTexts(); /* 0x5692C0 */
void CC_CDECL S4R_CLocalStatisticGraph_SetHeaderTexts(); /* 0x569220 */
void CC_CDECL S4R_CLocalStatisticGraph_DrawAxisMarks(); /* 0x568700 */
void CC_CDECL S4R_CLocalStatisticGraph_RedrawRescaled(); /* 0x569260 */
void CC_STDCALL S4R_CLocalStatisticGraph_PlotPoint(int32_t x, int32_t y, uint16_t colour); /* 0x5691F0 (stdcall, ret 0xC) */
bool CC_CDECL S4R_CLocalStatisticGraph_DialogProc(int32_t event, int32_t control, int32_t parameter); /* 0x5693F0 */

#endif
