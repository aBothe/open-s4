/* EditingComboStrings.cpp - 0x42D030 (cdecl, two stack arguments, ret). The imports (USER32: GetDlgItem, SendMessageA)
 * are called by name; the string loader 0x408660 is mainwindow::LoadTextBuffers. */
#include "editing/EditingComboStrings.hpp"

#include "Original.hpp"

#include <windows.h>

#include "ControlMessage.hpp"
#include "mainwindow/MainWindowFunctions.hpp"

namespace editor {
namespace editing {

namespace {

/* the three string buffers of 0x408660 (the editor's data, 0x800 bytes each) */
constexpr uintptr_t kBufferAddresses[3] = {0x46B014, 0x46B840, 0x46C040};

/* the resource ids of each group, in the order of the three calls of the original */
constexpr UINT kStringGroups[3][3] = {
    {0x173, 0x174, 0x175},
    {0x176, 0x177, 0x178},
    {0x179, 0x17A, 0x187},
};

} // namespace

int32_t CC_CDECL S4R_FillComboFromStringGroups(void *dialog, int32_t controlId) {
    HWND combo = GetDlgItem(static_cast<HWND>(dialog), controlId);
    LRESULT result = 0;
    for (const UINT(&group)[3] : kStringGroups) {
        mainwindow::LoadTextBuffers(group[0], group[1], group[2]);
        for (uintptr_t buffer : kBufferAddresses)
            result = SendMessageA(combo, ControlMessage::ComboBoxAddString, 0, static_cast<LPARAM>(OriginalAddress(buffer)));
    }
    return static_cast<int32_t>(result);
}

} // namespace editing
} // namespace editor
