/* MainWindowComboBoxes.cpp - SetComboBoxSelections (0x4076B0), see MainWindowFunctions.hpp. */
#include "mainwindow/MainWindowFunctions.hpp"

namespace editor::mainwindow {

namespace {

constexpr UINT kSetComboBoxCursorSelection = 0x14E; /* CB_SETCURSEL */

/* the control of each dword of a record, in the original's order (dword 0 first) */
constexpr int kComboBoxIds[16] = {
    0x55D, 0x55F, 0x561, 0x563, 0x565, 0x567, 0x569, 0x56B,
    0x55E, 0x560, 0x562, 0x564, 0x566, 0x568, 0x56A, 0x56C,
};

} // namespace

/* 0x4076B0 (cdecl, three arguments; ret; no result). records[recordIndex] is at base + index * 0x40, as the original's
 * shl 6 computes it. Each step is GetDlgItem then SendMessageA(item, CB_SETCURSEL, dword, 0). */
void SetComboBoxSelections(HWND dialog, int32_t recordIndex, const int32_t (*records)[16])
{
    const int32_t *record = records[recordIndex];
    for (int index = 0; index < 16; ++index) {
        const HWND comboBox = GetDlgItem(dialog, kComboBoxIds[index]);
        SendMessageA(comboBox, kSetComboBoxCursorSelection, static_cast<WPARAM>(record[index]), 0);
    }
}

} // namespace editor::mainwindow
