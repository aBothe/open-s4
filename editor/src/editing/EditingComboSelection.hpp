/* EditingComboSelection.hpp - eight dialog handlers (0x42BA00 to 0x42BB26, stdcall, four arguments as a dialog procedure:
 * the dialog, the message, wParam, lParam; ret 0x10). Each one asks a combo box of the dialog for its selection
 * (CB_GETCURSEL, 0x147) and stores the low byte of the answer in one byte of the editor's settings block (0x4A4750 range).
 * The eight entries lie inside the 336 bytes of 0x42BA00 in the listing; each one is a separate function that ends in ret
 * 0x10. No class of the rebuild owns them: they are free functions. */
#ifndef S4E_EDITING_EDITINGCOMBOSELECTION_HPP
#define S4E_EDITING_EDITINGCOMBOSELECTION_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x42BA00: control 0x51D -> byte 0x4A475C (eax = 0) */
int32_t CC_STDCALL S4R_ComboSelectionToByte_51D(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);
/* 0x42BA2A: control 0x51F -> byte 0x4A475E */
int32_t CC_STDCALL S4R_ComboSelectionToByte_51F(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);
/* 0x42BA54: control 0x521 -> byte 0x4A4760 */
int32_t CC_STDCALL S4R_ComboSelectionToByte_521(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);
/* 0x42BA7E: control 0x523 -> byte 0x4A4762 */
int32_t CC_STDCALL S4R_ComboSelectionToByte_523(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);
/* 0x42BAA8: control 0x525 -> byte 0x4A4764 */
int32_t CC_STDCALL S4R_ComboSelectionToByte_525(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);
/* 0x42BAD2: control 0x527 -> byte 0x4A4766 */
int32_t CC_STDCALL S4R_ComboSelectionToByte_527(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);
/* 0x42BAFC: control 0x529 -> byte 0x4A4768 */
int32_t CC_STDCALL S4R_ComboSelectionToByte_529(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);
/* 0x42BB26: control 0x52B -> byte 0x4A476A */
int32_t CC_STDCALL S4R_ComboSelectionToByte_52B(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);

} // namespace editing
} // namespace editor

#endif
