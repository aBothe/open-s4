/* MainWindowComboBoxes.cpp - SetComboBoxSelections (0x4076B0), see MainWindowFunctions.hpp. */
#include "mainwindow/MainWindowFunctions.hpp"
#include "ControlMessage.hpp"
#include "controls/BrushControl.hpp"

namespace editor::mainwindow {

namespace {

/* the control of each dword of a record, in the original's order (dword 0 first) */
constexpr int kComboBoxIds[16] = {
    BrushControl::Object1,
    BrushControl::Object2,
    BrushControl::Object3,
    BrushControl::Object4,
    BrushControl::Object5,
    BrushControl::Object6,
    BrushControl::Object7,
    BrushControl::Object8,
    BrushControl::Frequency1,
    BrushControl::Frequency2,
    BrushControl::Frequency3,
    BrushControl::Frequency4,
    BrushControl::Frequency5,
    BrushControl::Frequency6,
    BrushControl::Frequency7,
    BrushControl::Frequency8,
};

} // namespace

/* 0x4076B0 (cdecl, three arguments; ret; no result). records[recordIndex] is at base + index * 0x40, as the original's
 * shl 6 computes it. Each step is GetDlgItem then SendMessageA(item, CB_SETCURSEL, dword, 0). */
void SetComboBoxSelections(HWND dialog, int32_t recordIndex, const int32_t (*records)[16])
{
    const int32_t *record = records[recordIndex];
    for (int index = 0; index < 16; ++index) {
        const HWND comboBox = GetDlgItem(dialog, kComboBoxIds[index]);
        SendMessageA(comboBox, ControlMessage::ComboBoxSetCurrentSelection, static_cast<WPARAM>(record[index]), 0);
    }
}

} // namespace editor::mainwindow
