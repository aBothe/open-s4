/* ToolCommandsThird.cpp - the WM_COMMAND cases 0x10, 0x9C74, 0x9C7D, 0x9C7E and 0x9C8E of 0x4086C0 (see
 * ToolCommandsThird.hpp). Each case keeps the order of its listing; the stack arguments are those of the listing. */
#include "mainwindow/ToolCommandsThird.hpp"

#include <shellapi.h>
#include <stdio.h>

#include "ControlMessage.hpp"
#include "Original.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "editing/EditingRegistryRecord.hpp"
#include "editing/VictoryConditionRecord.hpp"
#include "editing/VictoryConditionSheet.hpp"
#include "gfx/GfxRenderEnvironment.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/MapSettings.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "settings/EditorSettings.hpp"
#include "tools/MapViewRedraw.hpp"
#include "util/BoundedText.hpp"

namespace editor::mainwindow {

namespace {

/* the victory conditions that 0x42AFF0 edits and that the map file loads (MapFile_Load copies 0x53 bytes to 0x485258) */
editing::VictoryConditionRecord &MapVictoryConditions() { return OriginalGlobal<editing::VictoryConditionRecord>(0x485258); }

/* 0x46C90C: set to 0 at the start of 0x40A30C (guess: a state of the error case, not read by the ported cases) */
uint32_t &ErrorRefreshState() { return OriginalGlobal<uint32_t>(0x46C90C); }

/* 0x46CEC0: 1 while 0x40A30C shows its message box, and 0 before its window is searched (guess) */
uint8_t &ErrorMessageShown() { return OriginalGlobal<uint8_t>(0x46CEC0); }

/* 0x46CEC8: a GDI object that 0x40A30C deletes (guess: a bitmap of the map view) */
HGDIOBJ &CachedMapViewBitmap() { return OriginalGlobal<HGDIOBJ>(0x46CEC8); }

/* 0x46CEC4: set to 0 together with CachedMapViewBitmap() (guess) */
uint32_t &CachedMapViewBitmapCompanion() { return OriginalGlobal<uint32_t>(0x46CEC4); }

/* menu item of the check mark; MF_CHECKED is 8 and MF_UNCHECKED 0 (0x40A2E0, 0x40A5D1, 0x40B0A0) */
void CheckMenuCommand(HWND window, uint32_t menuItem, bool checked)
{
    CheckMenuItem(GetMenu(GetParent(window)), menuItem, checked ? MF_CHECKED : MF_UNCHECKED);
}

/* the end that the cases share (0x4098AA in the listing 00408fb0.asm): redraw the map, invalidate the client area, return.
 * Its own copy here, as ToolCommands.cpp and ViewAndFileCommands.cpp have one. */
void RedrawAndInvalidate(HWND window)
{
    tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow());
    application::InvalidateClientArea(window);
}

/* 0x40B06C, entered by tool bar button 0x10 and by menu item 0x9C74. value0x064 (0x46C8E4) is 1 while the option is on
 * (guess: a view option); the button id 0x10 is sent with the new state (ToolBarCheckButton). */
void ToggleValue064(HWND window)
{
    const int32_t shown = UserSettings().value0x064 == 0;
    UserSettings().value0x064 = shown;
    SendMessageA(ToolBarWindow(), ControlMessage::ToolBarCheckButton, 0x10, shown);
    CheckMenuCommand(window, 0x9C74, shown != 0);
    RedrawAndInvalidate(window);
}

/* 0x40A411, command 0x9C7D: opens the help file. The file name is the string of the registry value 0x71C, read through
 * CopyDefaultRegistryNames. When ShellExecuteExA fails, the warning of the text buffers is shown (guess: the help file). */
void OpenHelpFile(HWND window)
{
    editing::RegistryRecord record;
    settings::S4R_EditorSettings_CopyDefaultRegistryNames(reinterpret_cast<settings::EditorSettings *>(&record));

    /* the original passes the returned record pointer to "%s": its first field is the text, and 0 prints "(null)" */
    const editing::RegistryRecord *value = editing::S4R_RegistryRecord_ReadTextValue71C(&record);
    char fileName[0x208];
    util::FormatText(fileName, "%s", value != nullptr ? value->text : nullptr);

    SHELLEXECUTEINFOA information = {};
    information.cbSize = sizeof(information);
    information.fMask = 0x400; /* SEE_MASK_FLAG_NO_UI */
    information.hwnd = window;
    information.lpVerb = "Open";
    information.lpFile = fileName;
    if (ShellExecuteExA(&information) == 0) {
        CommandDialogOpen() = 1;
        LoadTextBuffers(0x1C6, 0x189, 0);
        MessageBoxA(window, MessageTextBuffer(), MessageCaptionBuffer(), MB_ICONWARNING);
        CommandDialogOpen() = 0;
    }
}

/* 0x40A4C8, command 0x9C7E: victory conditions, dialog of 0x42AFF0 with the module of the strings and the texts of the map.
 * When a page is applied, ConfirmationEnabled() is set, and the alliance option of the confirmed map settings is cleared
 * while the first byte of the victory conditions (0x485258) is set. */
void EditVictoryConditions(HWND window)
{
    CommandDialogOpen() = 1;
    const int32_t applied = editing::S4R_ShowVictoryConditionSheet(
        window, LanguageModule(), &MapVictoryConditions(), &OriginalGlobal<char>(0x4879E8),
        &OriginalGlobal<char>(0x4899F4), &OriginalGlobal<char>(0x4859E4), &OriginalGlobal<char>(0x48B9F4),
        &OriginalGlobal<char>(0x47512C));
    if (applied != 0) {
        dialogs::ConfirmationEnabled() = 1;
        if (MapVictoryConditions().destroyPartiesEnabled != 0) {
            ConfirmedMapSettings().options &= ~MapSettings::OptionChangeAlliancesAtStart;
        }
    }
    CommandDialogOpen() = 0;
}

/* 0x40A30C, command 0x9C8E: a message box about a second copy of the editor (guess: the name of the window class is
 * searched and brought to the front), then the render environment is updated with the client size of the map view and
 * the map is redrawn. The message box gets the buffers in the same order as the listing passes them. */
void ErrorAndRefreshMapView(HWND window)
{
    RECT clientRectangle = {};
    GetClientRect(MapViewWindow(), &clientRectangle);
    ErrorRefreshState() = 0;
    CommandDialogOpen() = 1;
    ErrorMessageShown() = 1;
    LoadTextBuffers(0x189, 0x200, 0);
    MessageBoxA(nullptr, MessageCaptionBuffer(), MessageTextBuffer(), MB_ICONERROR);
    ErrorMessageShown() = 0;
    const HWND otherWindow = FindWindowA(application::FirstWindowClassName(), nullptr);
    if (otherWindow != nullptr) {
        SetForegroundWindow(otherWindow);
    }
    /* the listing pushes a fourth value (the zoom triangle size) that the three-argument function does not read */
    const int32_t width = clientRectangle.right - clientRectangle.left;
    const int32_t height = clientRectangle.bottom - clientRectangle.top;
    gfx::S4R_UpdateRenderEnvironment(static_cast<int32_t>(reinterpret_cast<intptr_t>(window)), width, height);
    CommandDialogOpen() = 0;
    tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow());
    if (CachedMapViewBitmap() != nullptr) {
        DeleteObject(CachedMapViewBitmap());
        CachedMapViewBitmap() = nullptr;
        CachedMapViewBitmapCompanion() = 0;
    }
    application::InvalidateClientArea(window);
}

} // namespace

bool HandleToolCommandThird(HWND window, uint32_t command, LPARAM lParam)
{
    (void)lParam; /* none of these cases reads it */
    switch (command) {
    case 0x10:   /* tool bar button, 0x40B06C */
    case 0x9C74: /* menu item, 0x40B06C */
        ToggleValue064(window);
        return true;
    case 0x9C7D: /* 0x40A411 */
        OpenHelpFile(window);
        return true;
    case 0x9C7E: /* 0x40A4C8 */
        EditVictoryConditions(window);
        return true;
    case 0x9C8E: /* 0x40A30C */
        ErrorAndRefreshMapView(window);
        return true;
    default:
        return false;
    }
}

} // namespace editor::mainwindow
