/* EditingEditPairDialog.cpp - 0x42C880 and 0x42C9E0 (stdcall, ret 0x10, eax = 0). Both are the same code with other
 * control ids and text buffers, so they share HandleEditPairMessage. The imports (USER32) are called by name. */
#include "editing/EditingEditPairDialog.hpp"

#include <windows.h>

#include "Original.hpp"
#include "editing/EditingRecordCopy.hpp"
#include "ControlMessage.hpp"
#include "NotificationCode.hpp"
#include "WindowMessage.hpp"
#include "controls/DescriptionControl.hpp"
#include "controls/SecondDescriptionControl.hpp"

namespace editor {
namespace editing {

namespace {

constexpr WPARAM kEditLimitCharacters = 0x1FFF;
constexpr int kTextBufferBytes = 0x2000;

constexpr uintptr_t kStoredRecordAddress = 0x4906F8;  /* the destination of the copy (0x53 bytes) */
constexpr uintptr_t kSettingsRecordAddress = 0x4A4750; /* the source of the copy */
constexpr uintptr_t kChangedFlagAddress = 0x4A87A4;    /* set to 1 after the copy */

int32_t HandleEditPairMessage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam, int32_t firstId,
                              int32_t secondId, char *firstText, char *secondText) {
    HWND window = static_cast<HWND>(dialog);
    switch (message) {
    case WindowMessage::Notify: {
        NMHDR *header = reinterpret_cast<NMHDR *>(static_cast<uintptr_t>(lParam));
        if (header->code == NotificationCode::PropertySheetApply) {
            S4R_CopyRecordMapEightToFf(OriginalGlobal<uint8_t[0x53]>(kSettingsRecordAddress),
                                       OriginalGlobal<uint8_t[0x53]>(kStoredRecordAddress));
            OriginalGlobal<uint32_t>(kChangedFlagAddress) = 1;
        }
        return 0;
    }
    case WindowMessage::InitDialog:
        SendMessageA(GetDlgItem(window, firstId), ControlMessage::EditLimitText, kEditLimitCharacters, 0);
        SendMessageA(GetDlgItem(window, secondId), ControlMessage::EditLimitText, kEditLimitCharacters, 0);
        SetDlgItemTextA(window, firstId, firstText);
        SetDlgItemTextA(window, secondId, secondText);
        return 0;
    case WindowMessage::Command: {
        if ((wParam >> 16) == NotificationCode::EditSetFocus) {
            SendMessageA(GetDlgItem(window, firstId), ControlMessage::EditSetSelection, static_cast<WPARAM>(-1), 0);
            SendMessageA(GetDlgItem(window, secondId), ControlMessage::EditSetSelection, static_cast<WPARAM>(-1), 0);
        }
        int32_t controlId = static_cast<int32_t>(wParam & 0xFFFF);
        if (controlId == firstId)
            GetDlgItemTextA(window, firstId, firstText, kTextBufferBytes);
        else if (controlId == secondId)
            GetDlgItemTextA(window, secondId, secondText, kTextBufferBytes);
        return 0;
    }
    default:
        return 0;
    }
}

} // namespace

int32_t CC_STDCALL S4R_EditPairDialog_NameAndNote(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam) {
    return HandleEditPairMessage(dialog, message, wParam, lParam, DescriptionControl::VictoryConditions, DescriptionControl::Hints,
                                 OriginalGlobal<char[0x2000]>(0x49274C), OriginalGlobal<char[0x2000]>(0x4A47A4));
}

int32_t CC_STDCALL S4R_EditPairDialog_SecondPair(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam) {
    return HandleEditPairMessage(dialog, message, wParam, lParam, SecondDescriptionControl::SecondVictoryConditions, SecondDescriptionControl::SecondHints,
                                 OriginalGlobal<char[0x2000]>(0x4A67A4), OriginalGlobal<char[0x2000]>(0x49074C));
}

} // namespace editing
} // namespace editor
