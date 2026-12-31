/* ToolCommands.cpp - the WM_COMMAND cases of 0x4086C0 from 0x40A2B0 that are ported so far (see ToolCommands.hpp). */
#include "mainwindow/ToolCommands.hpp"

#include "ControlMessage.hpp"
#include "Original.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "dialogs/LargeDialogProcs.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "tools/MapViewRedraw.hpp"

namespace editor::mainwindow {

namespace {

/* menu item of the check mark; MF_CHECKED is 8 and MF_UNCHECKED 0 (0x40A2E0, 0x40A5D1) */
void CheckMenuCommand(HWND window, uint32_t menuItem, bool checked)
{
    CheckMenuItem(GetMenu(GetParent(window)), menuItem, checked ? MF_CHECKED : MF_UNCHECKED);
}

/* the end that the cases share (0x40A5EF in the listing): redraw the map, invalidate the client area, return. Its own
 * copy here, as ViewAndFileCommands.cpp has one. */
void RedrawAndInvalidate(HWND window)
{
    tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow());
    application::InvalidateClientArea(window);
}

/* 0x40A2B0, entered by tool bar button 0x0F and by menu item 0x9C66. value0x044 (0x46C8C4) is 1 while the option is
 * on (guess: a view option); the button id 0x0F is sent with the new state (ToolBarCheckButton). */
void ToggleValue044(HWND window)
{
    const int32_t shown = UserSettings().value0x044 == 0;
    UserSettings().value0x044 = shown;
    SendMessageA(ToolBarWindow(), ControlMessage::ToolBarCheckButton, 0x0F, shown);
    CheckMenuCommand(window, 0x9C66, shown != 0);
    RedrawAndInvalidate(window);
}

/* 0x40A5BB, command 0x9C73. value0x05C (0x46C8DC) is 1 while the option is on (guess: a view option). */
void ToggleValue05C(HWND window)
{
    const int32_t shown = UserSettings().value0x05C == 0;
    UserSettings().value0x05C = shown;
    CheckMenuCommand(window, 0x9C73, shown != 0);
    RedrawAndInvalidate(window);
}

/* 0x40A8BC, command 0x9C6E: map settings, dialog 129 (0x40FAC0). When the dialog is confirmed the map is marked as
 * changed, and the victory conditions menu item 0x9C7E is grayed while the low two bits of the first byte of the
 * confirmed map settings (0x457188) are zero. */
void ShowMapSettingsDialog(HWND window)
{
    CommandDialogOpen() = 1;
    const INT_PTR confirmed = DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(0x81), window,
                                              dialogs::MapSettingsDialogProc, 0);
    if (confirmed != 0) {
        dialogs::ConfirmationEnabled() = 1;
        const uint32_t grayed = (::editor::mainwindow::ConfirmedMapSettings().modeFlags & 3) == 0;
        EnableMenuItem(GetMenu(GetParent(window)), 0x9C7E, grayed ? MF_GRAYED : MF_ENABLED);
    }
    CommandDialogOpen() = 0;
}

/* 0x40A888, command 0x9CA0: landscape object brushes, dialog 269 (0x407840). */
void ShowLandscapeBrushDialog(HWND window)
{
    CommandDialogOpen() = 1;
    DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(0x10D), window, dialogs::LandscapeBrushDialogProc, 0);
    CommandDialogOpen() = 0;
}

} // namespace

bool HandleToolCommand(HWND window, uint32_t command, LPARAM lParam)
{
    (void)lParam; /* none of the ported cases reads it */
    switch (command) {
    case 0x0F:   /* tool bar button, 0x40A2B0 */
    case 0x9C66: /* menu item, 0x40A2B0 */
        ToggleValue044(window);
        return true;
    case 0x9C6E: /* 0x40A8BC */
        ShowMapSettingsDialog(window);
        return true;
    case 0x9C73: /* 0x40A5BB */
        ToggleValue05C(window);
        return true;
    case 0x9CA0: /* 0x40A888 */
        ShowLandscapeBrushDialog(window);
        return true;
    default:
        return false;
    }
}

} // namespace editor::mainwindow
