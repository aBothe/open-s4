/* GuiDialog.hpp - the number of a dialog of a GUI set, as IGuiEngine takes it, or None. The values are named after the
 * numbers: each GUI set (the game, the start screens of each campaign) uses the same numbers for other dialogs, so the
 * meaning of one is named where the set is known (BuildMenuDialog, DLG_ERROR). A number known only at run time goes
 * through ToGuiDialog. The engine's own code (engine/guiengine) keeps plain numbers. */
#pragma once

#include <stdint.h>

namespace engine {

enum class GuiDialog : int32_t {
    None = -1,
    Dialog00 = 0x00, Dialog01 = 0x01, Dialog02 = 0x02, Dialog03 = 0x03, Dialog04 = 0x04, Dialog05 = 0x05, Dialog06 = 0x06, Dialog07 = 0x07,
    Dialog08 = 0x08, Dialog09 = 0x09, Dialog0A = 0x0A, Dialog0B = 0x0B, Dialog0C = 0x0C, Dialog0D = 0x0D, Dialog0E = 0x0E, Dialog0F = 0x0F,
    Dialog10 = 0x10, Dialog11 = 0x11, Dialog12 = 0x12, Dialog13 = 0x13, Dialog14 = 0x14, Dialog15 = 0x15, Dialog16 = 0x16, Dialog17 = 0x17,
    Dialog18 = 0x18, Dialog19 = 0x19, Dialog1A = 0x1A, Dialog1B = 0x1B, Dialog1C = 0x1C, Dialog1D = 0x1D, Dialog1E = 0x1E, Dialog1F = 0x1F,
    Dialog20 = 0x20, Dialog21 = 0x21, Dialog22 = 0x22, Dialog23 = 0x23, Dialog24 = 0x24, Dialog25 = 0x25, Dialog26 = 0x26, Dialog27 = 0x27,
    Dialog28 = 0x28, Dialog29 = 0x29, Dialog2A = 0x2A, Dialog2B = 0x2B, Dialog2C = 0x2C, Dialog2D = 0x2D, Dialog2E = 0x2E, Dialog2F = 0x2F,
    Dialog30 = 0x30, Dialog31 = 0x31, Dialog32 = 0x32, Dialog33 = 0x33, Dialog34 = 0x34, Dialog35 = 0x35, Dialog36 = 0x36, Dialog37 = 0x37,
    Dialog38 = 0x38, Dialog39 = 0x39, Dialog3A = 0x3A, Dialog3B = 0x3B, Dialog3C = 0x3C, Dialog3D = 0x3D, Dialog3E = 0x3E, Dialog3F = 0x3F,
    Dialog40 = 0x40, Dialog41 = 0x41, Dialog42 = 0x42, Dialog43 = 0x43, Dialog44 = 0x44, Dialog45 = 0x45, Dialog46 = 0x46, Dialog47 = 0x47,
    Dialog48 = 0x48, Dialog49 = 0x49, Dialog4A = 0x4A, Dialog4B = 0x4B, Dialog4C = 0x4C, Dialog4D = 0x4D,
};

constexpr int32_t DialogNumber(GuiDialog dialog)
{
    return static_cast<int32_t>(dialog);
}

/* None for a number no GUI set can hold, which the engine rejects as it rejected the number */
constexpr GuiDialog ToGuiDialog(int32_t number)
{
    return number >= 0 && number <= DialogNumber(GuiDialog::Dialog4D) ? static_cast<GuiDialog>(number) : GuiDialog::None;
}

} /* namespace engine */
