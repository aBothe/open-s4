/* EditingEditPairDialog.cpp - 0x42C880 and 0x42C9E0 (stdcall, ret 0x10, eax = 0). Both are the same code with other
 * control ids and text buffers, so they share HandleEditPairMessage. The imports (USER32) are called by name. */
#include "editing/EditingEditPairDialog.hpp"

#include <windows.h>

#include "Original.hpp"
#include "editing/EditingRecordCopy.hpp"

namespace editor {
namespace editing {

namespace {

constexpr UINT kMessageNotify = 0x4E;        /* WM_NOTIFY */
constexpr UINT kMessageInitDialog = 0x110;   /* WM_INITDIALOG */
constexpr UINT kMessageCommand = 0x111;      /* WM_COMMAND */
constexpr UINT kNotifyCodeCopyRecord = 0xFFFFFF36; /* NMHDR code -202: the one notification that copies the record */
constexpr uint32_t kNotificationSelectText = 0x100; /* the high word of wParam that selects the text of both boxes */
constexpr UINT kEditSetSelMessage = 0xB1;    /* EM_SETSEL */
constexpr UINT kEditLimitTextMessage = 0xC5; /* EM_LIMITTEXT */
constexpr WPARAM kEditLimitCharacters = 0x1FFF;
constexpr int kTextBufferBytes = 0x2000;

constexpr uintptr_t kStoredRecordAddress = 0x4906F8;  /* the destination of the copy (0x53 bytes) */
constexpr uintptr_t kSettingsRecordAddress = 0x4A4750; /* the source of the copy */
constexpr uintptr_t kChangedFlagAddress = 0x4A87A4;    /* set to 1 after the copy */

int32_t HandleEditPairMessage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam, int32_t firstId,
                              int32_t secondId, char *firstText, char *secondText) {
    HWND window = static_cast<HWND>(dialog);
    switch (message) {
    case kMessageNotify: {
        NMHDR *header = reinterpret_cast<NMHDR *>(static_cast<uintptr_t>(lParam));
        if (header->code == kNotifyCodeCopyRecord) {
            S4R_CopyRecordMapEightToFf(OriginalGlobal<uint8_t[0x53]>(kSettingsRecordAddress),
                                       OriginalGlobal<uint8_t[0x53]>(kStoredRecordAddress));
            OriginalGlobal<uint32_t>(kChangedFlagAddress) = 1;
        }
        return 0;
    }
    case kMessageInitDialog:
        SendMessageA(GetDlgItem(window, firstId), kEditLimitTextMessage, kEditLimitCharacters, 0);
        SendMessageA(GetDlgItem(window, secondId), kEditLimitTextMessage, kEditLimitCharacters, 0);
        SetDlgItemTextA(window, firstId, firstText);
        SetDlgItemTextA(window, secondId, secondText);
        return 0;
    case kMessageCommand: {
        if ((wParam >> 16) == kNotificationSelectText) {
            SendMessageA(GetDlgItem(window, firstId), kEditSetSelMessage, static_cast<WPARAM>(-1), 0);
            SendMessageA(GetDlgItem(window, secondId), kEditSetSelMessage, static_cast<WPARAM>(-1), 0);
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
    return HandleEditPairMessage(dialog, message, wParam, lParam, 0x3F4, 0x3F5,
                                 OriginalGlobal<char[0x2000]>(0x49274C), OriginalGlobal<char[0x2000]>(0x4A47A4));
}

int32_t CC_STDCALL S4R_EditPairDialog_SecondPair(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam) {
    return HandleEditPairMessage(dialog, message, wParam, lParam, 0x542, 0x543,
                                 OriginalGlobal<char[0x2000]>(0x4A67A4), OriginalGlobal<char[0x2000]>(0x49074C));
}

} // namespace editing
} // namespace editor
