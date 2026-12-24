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
    int32_t   pad0C;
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

    /* what differs between the two bodies */
    struct Panel {
        int       dialog;
        int       image;        /* the owner image control */
        uintptr_t labels;       /* label controls, three ints per curve, the first is used */
        uintptr_t height;       /* the image height, a float */
        uintptr_t axisMarks;    /* original code: draws the axis marks */
        uintptr_t plotProc;     /* original code: the LineDDA callback */
        uintptr_t redraw;       /* original code: rescales and redraws */
    };

    static CPlayerStatisticGraph &Panel4B() { return GAME_VAR(CPlayerStatisticGraph, 0x00A30CE8); }
    static CPlayerStatisticGraph &Panel1C() { return GAME_VAR(CPlayerStatisticGraph, 0x00A30D40); }

    /* 0x569E20 and 0x56B600 (cdecl, no arguments: static objects; ret 0; no caller reads eax) */
    void Draw(const Panel &panel);
    void Draw4B();
    void Draw1C();

    /* the mode texts of a panel (0x56AE90 for dialog 0x4B and 0x56C550 for dialog 0x1C; cdecl, no arguments; ret 0). dialog and firstLabel
     * are the dialog and its first of three text controls; scaleAddr is the address of the float that is multiplied by the float at
     * 0x602A08 for xScale. The three texts are the format (0x661570), the literal at 0x62CC10 and the text of the mode (see the .cpp). */
    void SetModeTexts(int dialog, int firstLabel, uintptr_t scaleAddr);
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

#endif
