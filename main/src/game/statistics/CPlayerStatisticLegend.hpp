/* game/statistics/CPlayerStatisticLegend.hpp - the player legend of the statistic graph panels: 0x56A990 (dialog 0x4B) and
   0x56C170 (dialog 0x1C). Both are cdecl, no arguments, ret 0; the graph objects are CPlayerStatisticGraph::Panel4B() and Panel1C(). */
#ifndef S4R_CPLAYERSTATISTICLEGEND_HPP
#define S4R_CPLAYERSTATISTICLEGEND_HPP

#include "msvc6.h"

void CC_CDECL S4R_CPlayerStatisticGraph_RefreshLegend4B(); /* 0x56A990 */
void CC_CDECL S4R_CPlayerStatisticGraph_RefreshLegend1C(); /* 0x56C170 */

#endif
