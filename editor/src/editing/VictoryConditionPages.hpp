/* VictoryConditionPages.hpp - the dialog procedures of four pages of the victory condition sheet and the two functions
 * that fill their combo boxes. Free functions. */
#ifndef S4E_EDITING_VICTORYCONDITIONPAGES_HPP
#define S4E_EDITING_VICTORYCONDITIONPAGES_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* dialog procedures (stdcall, four arguments; ret 0x10; all return 0) */
int32_t CC_STDCALL S4R_VictoryBuildingsPage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam); /* 0x42B7C0 */
int32_t CC_STDCALL S4R_VictoryAreasPage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);     /* 0x42BF30 */
int32_t CC_STDCALL S4R_VictoryTimePage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);      /* 0x42C370 */
int32_t CC_STDCALL S4R_VictoryGoodsPage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);     /* 0x42C600 */

/* 0x42CB40 (cdecl, two arguments: the dialog, the control id; ret): 54 building type names into the combo box */
void CC_CDECL S4R_FillBuildingTypeCombo(void *dialog, int32_t controlId);
/* 0x42D180, the same arguments: 42 goods names */
void CC_CDECL S4R_FillGoodsCombo(void *dialog, int32_t controlId);

} // namespace editing
} // namespace editor

#endif
