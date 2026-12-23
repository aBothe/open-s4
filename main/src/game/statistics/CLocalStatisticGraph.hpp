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
    int32_t   pad0C;
    float     largest;     /* +0x10: the largest value of the last drawing, at least 10 */
    uint8_t   pad14[2];
    uint8_t   rescale;     /* +0x16: set: take the new largest value and redraw through 0x569260 */
    uint8_t   pad17;
    float     xScale;      /* +0x18 */
    float     yScale;      /* +0x1C */
    uint32_t  pitch;       /* +0x20: of the locked image, in pixels */
    uint16_t *pixels;      /* +0x24 */

    static CLocalStatisticGraph &Instance() { return GAME_VAR(CLocalStatisticGraph, 0x00A30CC0); }

    /* 0x5687D0 (cdecl, no arguments: static object; ret 0; no caller reads eax): draws the graph into the owner image 0x5BF */
    void Draw();
};

static_assert(offsetof(CLocalStatisticGraph, mode) == 0x08, "CLocalStatisticGraph::mode");
static_assert(offsetof(CLocalStatisticGraph, largest) == 0x10, "CLocalStatisticGraph::largest");
static_assert(offsetof(CLocalStatisticGraph, rescale) == 0x16, "CLocalStatisticGraph::rescale");
static_assert(offsetof(CLocalStatisticGraph, pixels) == 0x24, "CLocalStatisticGraph::pixels");

} /* namespace game::statistics */

void CC_CDECL S4R_CLocalStatisticGraph_Draw(); /* 0x5687D0 */

#endif
