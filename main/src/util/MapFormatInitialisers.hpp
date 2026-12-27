/* util/MapFormatInitialisers.hpp - the initialisers of the global map file name formats (the "Map\\...%01i.map" strings): the
 * Mission CD 2 campaigns (0x7B8770, 0x7B8780, 0x7B8790, 0x7B87A0; the four formats that CStateMD2Briefing::MapFormat() reads),
 * the Mission CD 3 campaigns (0x7B8968, 0x7B8978, 0x7B8988, 0x7B8998) and the tutorial format (0x7B8930).
 *
 * The originals take no stack arguments and return with a plain ret. They read only the top byte of ecx (see
 * StringInitialiserSteps.hpp), so the thunks take no arguments.
 */
#ifndef S4R_UTIL_MAPFORMATINITIALISERS_HPP
#define S4R_UTIL_MAPFORMATINITIALISERS_HPP

#include "msvc6.h"

/* 0x4D6280 (thiscall, no stack arguments; ret 0): the four Mission CD 2 map formats at 0x7B8770 to 0x7B87A0 */
void CC_THISCALL S4R_StaticStringInit_4D6280(void);
/* 0x4DE410 (thiscall, no stack arguments; ret 0): the four Mission CD 3 map formats at 0x7B8968 to 0x7B8998 */
void CC_THISCALL S4R_StaticStringInit_4DE410(void);
/* 0x4DCF20 (thiscall, no stack arguments; ret 0): the tutorial map format at 0x7B8930 */
void CC_THISCALL S4R_StaticStringInit_4DCF20(void);

#endif
