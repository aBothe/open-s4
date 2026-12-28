/* game/statistics/CPlayerStatisticGraph.hpp - the state of the statistic graphs that compare players (panel dialogs 0x4B and 0x1C;
   globals at 0xA30CE8 and 0xA30D40, 0x58 bytes each, no vtable). The class and field names are guesses from the drawing bodies 0x569E20 and
   0x56B600, which are the same code with other constants. */
#ifndef S4R_CPLAYERSTATISTICGRAPH_HPP
#define S4R_CPLAYERSTATISTICGRAPH_HPP

#include "msvc6.h"

namespace game::statistics {

class CPlayerStatisticGraph {
public:
    int32_t   labelColumn;  /* +0x00 */
    int32_t   series;       /* +0x04 */
    int32_t   mode;         /* +0x08: 0, 1, 2 = archive table A (scaled to the largest value), B, C */
    uint8_t   suppressRedraw; /* +0x0C: 1 while the init message (msg 0) runs; the clicks it sends back then change the state without a redraw (guess from the tails of the click bodies) */
    uint8_t   pad0D[3];
    float     largest;      /* +0x10: the largest value of the last drawing, at least 10 */
    int32_t   players[9];   /* +0x14: the player of each curve */
    int32_t   playerCount;  /* +0x38 */
    uint8_t   rescale;      /* +0x3C: set: take the new largest value and redraw */
    uint8_t   pad3D[3];
    uint8_t   visible[8];   /* +0x40: by curve */
    float     xScale;       /* +0x48 */
    float     yScale;       /* +0x4C */
    uint32_t  pitch;        /* +0x50: of the locked image, in pixels */
    uint16_t *pixels;       /* +0x54 */

    /* what differs between the two bodies: the dialog, its image and label controls, the float addresses, and the thunk of the
       LineDDA callback (PlotPoint of this panel) */
    struct Panel {
        int        dialog;
        int        image;       /* the owner image control */
        uintptr_t  labels;      /* label controls, three ints per curve, the first is used */
        uintptr_t  height;      /* the image height, a float (179.0) */
        uintptr_t  width;       /* the image width, a float (299.0) */
        int        valueCtrl;   /* the control that shows the rescaled largest value (the label before the first one) */
        const void *plot;       /* the LineDDA callback of the panel */
    };

    static CPlayerStatisticGraph &Panel4B() { return GAME_VAR(CPlayerStatisticGraph, EXE_ADDRESS(0x00A30CE8)); }
    static CPlayerStatisticGraph &Panel1C() { return GAME_VAR(CPlayerStatisticGraph, EXE_ADDRESS(0x00A30D40)); }

    /* 0x569E20 and 0x56B600 (cdecl, no arguments: static objects; ret 0; no caller reads eax) */
    void Draw(const Panel &panel);
    void Draw4B();
    void Draw1C();

    /* 0x56A960 and 0x56C140 (stdcall, three arguments, ret 0xC; the LineDDA callback of the panel): the pixel (x, y) of the locked
       image gets the colour word when y is above 0 (signed compare). The image has pitch words per row, at pixels. */
    void PlotPoint(int32_t x, int32_t y, uint16_t colour);

    /* 0x569D50 and 0x56B530 (cdecl, no arguments; ret 0): the axis marks of the panel (CStatisticCurve::DrawAxisMarks with the
       panel's floats and its callback). */
    static void DrawAxisMarks(const Panel &panel);

    /* 0x56AE30 and 0x56C4F0 (cdecl, no arguments; ret 0): the rescale redraw. yScale = (height - 1) / largest (x87, the quotient
       stored as a float); the text (int)largest with the format 0x65D96C goes to the panel's value control; then Draw(panel). */
    void RedrawRescaled(const Panel &panel);

    /* the mode texts of a panel (0x56AE90 for dialog 0x4B and 0x56C550 for dialog 0x1C; cdecl, no arguments; ret 0). dialog and firstLabel
     * are the dialog and its first of three text controls; scaleAddr is the address of the float that is multiplied by the float at
     * 0x602A08 for xScale. The three texts are the format (0x661570), the literal at 0x62CC10 and the text of the mode (see the .cpp). */
    void SetModeTexts(int dialog, int firstLabel, uintptr_t scaleAddr);

    /* 0x56C680 (cdecl; msg, wParam, lParam; returns al, true unless the event engine is missing): the message procedure of the
       statistic panel dialog 0x1C, on Panel1C(). See CPlayerStatisticGraph_MessageProc1C.cpp. */
    static bool MessageProc1C(int32_t msg, int32_t wParam, int32_t lParam);
    /* 0x56AFC0 (cdecl; msg, wParam, lParam; returns al): the message procedure of the statistic panel dialog 0x4B, on Panel4B(). See
       CPlayerStatisticGraph_MessageProc4B.cpp. */
    static bool MessageProc4B(int32_t msg, int32_t wParam, int32_t lParam);
    /* 0x56C680's wheel and control steps of largest, shared with 0x56AFC0 (see CPlayerStatisticGraph_Largest.cpp): largest - largest * 0.1,
       at least 10, then redrawRescaled; largest + largest * 0.1, above 9999 it becomes 9999, then redrawRescaled. */
    void ShrinkLargest(void (*redrawRescaled)());
    void GrowLargest(void (*redrawRescaled)());
};

static_assert(offsetof(CPlayerStatisticGraph, players) == 0x14, "CPlayerStatisticGraph::players");
static_assert(offsetof(CPlayerStatisticGraph, rescale) == 0x3C, "CPlayerStatisticGraph::rescale");
static_assert(offsetof(CPlayerStatisticGraph, visible) == 0x40, "CPlayerStatisticGraph::visible");
static_assert(sizeof(CPlayerStatisticGraph) == 0x58, "CPlayerStatisticGraph size");

} /* namespace game::statistics */

void CC_CDECL S4R_CPlayerStatisticGraph_Draw4B(); /* 0x569E20 */
void CC_CDECL S4R_CPlayerStatisticGraph_Draw1C(); /* 0x56B600 */
void CC_CDECL S4R_CPlayerStatisticGraph_SetModeTexts4B(); /* 0x56AE90 */
void CC_CDECL S4R_CPlayerStatisticGraph_SetModeTexts1C(); /* 0x56C550 */
void CC_STDCALL S4R_CPlayerStatisticGraph_PlotPoint4B(int32_t x, int32_t y, uint16_t colour); /* 0x56A960 (stdcall, ret 0xC) */
void CC_STDCALL S4R_CPlayerStatisticGraph_PlotPoint1C(int32_t x, int32_t y, uint16_t colour); /* 0x56C140 (stdcall, ret 0xC) */
void CC_CDECL S4R_CPlayerStatisticGraph_DrawAxisMarks4B(); /* 0x569D50 */
void CC_CDECL S4R_CPlayerStatisticGraph_DrawAxisMarks1C(); /* 0x56B530 */
void CC_CDECL S4R_CPlayerStatisticGraph_RedrawRescaled4B(); /* 0x56AE30 */
void CC_CDECL S4R_CPlayerStatisticGraph_RedrawRescaled1C(); /* 0x56C4F0 */
bool CC_CDECL S4R_CPlayerStatisticGraph_MessageProc1C(int32_t msg, int32_t wParam, int32_t lParam); /* 0x56C680 */
bool CC_CDECL S4R_CPlayerStatisticGraph_MessageProc4B(int32_t msg, int32_t wParam, int32_t lParam); /* 0x56AFC0 */

#endif
