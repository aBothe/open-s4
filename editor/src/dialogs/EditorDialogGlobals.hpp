/* EditorDialogGlobals.hpp - globals and text buffers of S4Editor.exe used by the functions of 0x40F000 - 0x410FFF
 * (dialogs.txt). Names come from their use; a guess is marked. The text buffers are empty in the file: the editor fills
 * them at run time, so they are only addressed here. */
#pragma once

#include <stdint.h>
#include <windows.h>

#include "Original.hpp"

namespace editor {
namespace dialogs {

/* 0x46CE4C: nonzero when ConfirmWithYesNoCancel asks (guess: a question before a change is lost). */
inline int32_t &ConfirmationEnabled() { return OriginalGlobal<int32_t>(0x46CE4C); }

/* 0x46C8B8: nonzero when ShowMessageForCode may show its message box. */
inline int32_t &ErrorMessagesEnabled() { return OriginalGlobal<int32_t>(0x46C8B8); }

/* 0x46CEBC: set while status bar part 2 shows a text. */
inline int32_t &StatusPartTwoShown() { return OriginalGlobal<int32_t>(0x46CEBC); }

/* 0x46C908: state of check box 0x533 in CheckBoxDialogProc: 1 when the box is not checked (the original stores the negated
 * state). */
inline int32_t &CheckBox533Value() { return OriginalGlobal<int32_t>(0x46C908); }

/* 0x46CEB4: list box of ListChoiceDialogProc (set in WM_INITDIALOG). */
inline HWND &ChoiceListBox() { return OriginalGlobal<HWND>(0x46CEB4); }

/* the 13 values of the exe's bytes at 0x456F54, one per list entry of ListChoiceDialogProc; the chosen one is the dialog's
 * result. Read only in the exe. */
inline const int32_t (&ChoiceValues())[13]
{
    static constexpr int32_t values[13] = {256, 320, 384, 448, 512, 576, 640, 704, 768, 832, 896, 960, 1024};
    return values;
}

/* Settings of SettingsDialogProc (guess: the editor's map options). The Committed... globals are copied from the current
 * ones when the user confirms with OK, and the controls are set from them when the dialog opens. */
inline int32_t &RadioGroupAChoice() { return OriginalGlobal<int32_t>(0x46CD7C); }        /* 0, 1 or 2: buttons 0x4EE - 0x4F0 */
inline int32_t &RadioGroupBChoice() {
    static int32_t choice = 0;
    return choice;
}        /* 0, 1 or 2: buttons 0x4F1 - 0x4F3 */
inline int32_t &RadioGroupCChoice() { return OriginalGlobal<int32_t>(0x46AA48); }        /* 1, 2, 3, 5 or 8: buttons 0x4F8 - 0x4FC */
inline int32_t &FirstCheckBoxChecked() { return OriginalGlobal<int32_t>(0x46C840); }     /* button 0x4F6 */
inline int32_t &SecondCheckBoxChecked() { return OriginalGlobal<int32_t>(0x46CD40); }    /* button 0x4F7 */
inline int32_t &SecondModeFlag() { return OriginalGlobal<int32_t>(0x46B010); }           /* 1 when the dialog's LPARAM is 2 */
inline int32_t &CommittedRadioGroupA() { return OriginalGlobal<int32_t>(0x46C8E8); }
inline int32_t &CommittedRadioGroupB() { return OriginalGlobal<int32_t>(0x46C8EC); }
inline int32_t &CommittedModeFlag() { return OriginalGlobal<int32_t>(0x46C8F0); }
inline int32_t &CommittedFirstCheckBox() { return OriginalGlobal<int32_t>(0x46C8F8); }
inline int32_t &CommittedSecondCheckBox() { return OriginalGlobal<int32_t>(0x46C8FC); }
inline int32_t &CommittedRadioGroupC() { return OriginalGlobal<int32_t>(0x46C900); }

/* Text buffers. 0x46B014 is the text of the message boxes and the format of the status bar's part 0 text. */
inline char *SharedTextBuffer() { return &OriginalGlobal<char>(0x46B014); }
/* 0x46B840: caption of the message boxes. */
inline char *SharedCaptionBuffer() { return &OriginalGlobal<char>(0x46B840); }
constexpr int kStatusPartZeroBufferBytes = 0x34;
/* 0x46AA14: status bar part 0 text (the size). */
inline char *StatusPartZeroBuffer() { return &OriginalGlobal<char>(0x46AA14); }
constexpr int kStatusPartOneBufferBytes = 0x32;
/* 0x46CD44: status bar part 1 text (the cursor position). */
inline char *StatusPartOneBuffer() { return &OriginalGlobal<char>(0x46CD44); }
constexpr int kStatusPartTwoBufferBytes = 0x34;
/* 0x46C844: status bar part 2 text (the caller's text). */
inline char *StatusPartTwoBuffer() { return &OriginalGlobal<char>(0x46C844); }
/* text that clears status bar part 2 (the exe's byte at 0x46CE0C is 0, the text is empty). */
inline const char *EmptyStatusPartTwoText() { return ""; }

} // namespace dialogs
} // namespace editor
