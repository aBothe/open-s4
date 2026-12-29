/**
 * @file ProblemReportDialog.cpp
 * @brief The problem report dialog (dialog 0x79, opened by DialogBoxParamA at 0x4EA0E9): its window procedure 0x4C7440.
 *
 * Free function: no class owns the dialog (the opener is original code). Behaviour of the original, kept:
 *  - WM_INITDIALOG (0x110): Language = GetInt("MISCDATA1", "Language", 0) through g_pConfig; a nonzero value sets the German
 *    hint text (0x6521D0), zero the English one (0x652208), into the description box (item 0x3F1); returns TRUE.
 *  - WM_COMMAND (0x111) with IDOK: copies the description box into the buffer at 0x7B45A4 (0x2000 bytes, owner not known);
 *    EndDialog(hwnd, 2) when the check box (item 0x40D) is checked, EndDialog(hwnd, 1) when not; returns TRUE.
 *  - WM_COMMAND with IDCANCEL: EndDialog(hwnd, 0); returns TRUE. Any other command returns TRUE.
 *  - Any other message returns FALSE.
 * The original is stdcall with ret 0x10; the first five bytes 8B 44 24 08 2D are the hook's expected bytes.
 */
#include "msvc6.h"
#include "Win32Imports.h"
#include "config/CConfigManager.hpp"
#include "game/states/ProblemReportDialog.hpp"

/* the description text, filled on OK (0x7B45A4 in the original) */
char S4R_ProblemDescription[0x2000];

namespace {

/* dialog items: their ids are in the dialog resource, the names are guesses from their use */
constexpr int kItemDescription = 0x3F1; /* the text box that gets the problem description */
constexpr int kItemSendCheck   = 0x40D; /* the check box read on OK; its meaning is not known, only that it selects the result */

/* EndDialog results: 1 = check box not checked, 2 = checked, 0 = cancelled */
constexpr intptr_t kResultUnchecked = 1;
constexpr intptr_t kResultChecked   = 2;
constexpr intptr_t kResultCancelled = 0;

/* the description buffer (0x2000 bytes) at 0x007B45A4, filled on OK; its owner is not known */
constexpr uint32_t kDescriptionSize = 0x2000;


/* hint texts of the game (0x6521D0 German, 0x652208 English) */
const char *GermanHint()  { return "Tragen Sie bitte hier Ihre Fehlerbeschreibung ein..."; }
const char *EnglishHint() { return "Please fill in your problem description here..."; }

} // namespace

INT_PTR CC_STDCALL S4R_ProblemReportDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;

    if (msg == WM_INITDIALOG) {
        /* 0x4C74C2: the language is read as an int from MISCDATA1 (the original's vtable slot 3, GetInt) */
        const int language = config::CConfigManager::Current()->GetInt("MISCDATA1", "Language", 0);
        winapi::user32::SetDlgItemTextA(hwnd, kItemDescription, language != 0 ? GermanHint() : EnglishHint());
        return TRUE;
    }

    if (msg != WM_COMMAND) {
        return FALSE;
    }

    /* the full wParam is compared, as the original does (no LOWORD) */
    if (wParam == IDOK) {
        /* 0x4C7474 */
        winapi::user32::GetDlgItemTextA(hwnd, kItemDescription, S4R_ProblemDescription, kDescriptionSize);
        const intptr_t result = winapi::user32::IsDlgButtonChecked(hwnd, kItemSendCheck) != 0 ? kResultChecked : kResultUnchecked;
        winapi::user32::EndDialog(hwnd, result);
        return TRUE;
    }

    if (wParam == IDCANCEL) {
        /* 0x4C745E */
        winapi::user32::EndDialog(hwnd, kResultCancelled);
    }
    return TRUE;
}
