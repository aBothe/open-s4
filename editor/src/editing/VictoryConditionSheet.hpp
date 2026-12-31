/* VictoryConditionSheet.hpp - 0x42AFF0: the property sheet "IDD_DIALOG_VICTORY_SHEET1" with its seven pages. A free
 * function. */
#ifndef S4E_EDITING_VICTORYCONDITIONSHEET_HPP
#define S4E_EDITING_VICTORYCONDITIONSHEET_HPP

#include <windows.h>

#include <stdint.h>

#include "msvc6.h"
#include "editing/VictoryConditionRecord.hpp"

namespace editor {
namespace editing {

/* 0x42AFF0 (cdecl, eight arguments; ret; returns 1 when a page was applied, else 0). The first four texts are 0x2000
 * bytes each, the script 0xFFFE bytes; all are copied into the globals the pages edit and back only after "apply". */
int32_t CC_CDECL S4R_ShowVictoryConditionSheet(HWND owner, HINSTANCE resources, VictoryConditionRecord *record,
                                               char *firstText, char *secondText, char *thirdText, char *fourthText,
                                               char *script);

} // namespace editing
} // namespace editor

#endif
