/* EditingComboStrings.hpp - 0x42D030: fills a dialog's combo box with three groups of three strings (guess: the choices of a
 * settings dialog). The strings come from resource ids (0x173 to 0x187) loaded by the original 0x408660 into three fixed
 * buffers; each group is added with CB_ADDSTRING to the same control. No class of the rebuild owns this: free function. */
#ifndef S4E_EDITING_EDITINGCOMBOSTRINGS_HPP
#define S4E_EDITING_EDITINGCOMBOSTRINGS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x42D030 (cdecl, two arguments: the dialog window, then the control id; ret; returns eax = the result of the last
 * message, which the original leaves there). The control is looked up once (GetDlgItem) and used for all nine adds. */
int32_t CC_CDECL S4R_FillComboFromStringGroups(void *dialog, int32_t controlId);

} // namespace editing
} // namespace editor

#endif
