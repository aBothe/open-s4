/* game/GuiRefreshGoodsStatistic.hpp - GUI refresh of the goods statistic texts on dialog 1, run by the panel dispatcher
   (CGuiEventHandler_Panels.cpp) when dialog 30 is open. A free function: no owner class is known. */
#ifndef S4R_GUIREFRESHGOODSSTATISTIC_HPP
#define S4R_GUIREFRESHGOODSSTATISTIC_HPP

#include "msvc6.h"

/* 0x55EF80 (cdecl, no arguments; ret 0): no check of the GUI engine (0xA32A0C), as the original. Eleven texts of dialog 1 get the
   values of the goods statistic dwords 0x794618..0x794640: controls 0x26E, 0x26F, 0x270, 0x271, 0x276, 0x277, 0x278, 0x279 and 0x27F
   as "%u"; controls 0x27D and 0x27E as "%u%%". */
void CC_CDECL S4R_RefreshGoodsStatisticTexts(void);

#endif
