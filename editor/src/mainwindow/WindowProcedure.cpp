/* WindowProcedure.cpp - 0x4086C0, the window procedure of the editor's main window (WindowProcedure.hpp).
 *
 * Ported here, each from its listing (build\editor\listing\004086c0.asm and the blocks behind it):
 *   WM_CREATE 0x40884F, WM_DESTROY 0x40881C, WM_SIZE 0x40871C, WM_PAINT 0x408D9F, WM_CLOSE 0x40BBFF, WM_NOTIFY 0x40BBB5,
 *   WM_COMMAND 0x408ED3 (the helpers first; its own case 0x6B at 0x408F6F; the rest goes to DefWindowProc).
 * WM_TIMER is in WindowTimer.cpp, the mouse messages are in WindowMouse.cpp.
 * The WM_COMMAND cases of 0x408FB0 to 0x40C788 are not here: the Handle...Command functions take them. The cursor position the original fetches before the command dispatch (GetCursorPos and
 * ScreenToClient, into a local that the own case does not read) is not fetched. */
#include <stdlib.h>
#include "mainwindow/StartupNotice.hpp"
#include "mainwindow/WindowProcedure.hpp"

#include <commctrl.h>
#include <shellapi.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>

#include "ControlMessage.hpp"
#include "Original.hpp"
#include "mainwindow/EditCommands.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeFunctions.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/RandomMapCommands.hpp"
#include "mainwindow/ToolCommands.hpp"
#include "mainwindow/ToolCommandsFirst.hpp"
#include "mainwindow/ToolCommandsSecond.hpp"
#include "mainwindow/ToolCommandsThird.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "mainwindow/ViewAndFileCommands.hpp"
#include "mainwindow/WindowMouse.hpp"
#include "mainwindow/WindowTimer.hpp"
#include "startup/EditorStartup.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "dialogs/EditorDialogMessages.hpp"
#include "dialogs/LargeDialogProcs.hpp"
#include "gfx/GfxRenderEnvironment.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "msvc6.h"
#include "objects/CursorCheck.hpp"
#include "objects/ObjectRecordList.hpp"
#include "settings/EditorSettings.hpp"
#include "tools/MapData.hpp"
#include "tools/MapViewRedraw.hpp"
#include "imports/GfxEngineImports.hpp"
#include "util/BoundedText.hpp"

namespace editor::mainwindow {

namespace {

/* ---- globals of the procedure without a name elsewhere (names from their use; guesses are marked) ---- */

/* 0x4455A8: the scale of each zoom level (copied from the exe by editor\tools\copy_exe_data.py) */
constexpr uint32_t kZoomScales[8] = {
#include "mainwindow/ZoomScalesInitial.inc"
};

/* 0x456D60: the 20 buttons of the toolbar (TBBUTTON, copied from the exe); the idCommand of each is the notification id
 * that Notify searches (0x456D64) */
constexpr TBBUTTON kToolbarButtons[20] = {
#include "data/ToolbarButtonsInitial.inc"
};

/* 0x46C8B4: the zoom level, 0 to 7; its scale is the dword at 0x4455A8 + 4 * level (passed to GfxEngine and the pen) */
int32_t &ZoomLevel() { return OriginalGlobal<int32_t>(0x46C8B4); }
uint32_t ZoomScale() { return kZoomScales[static_cast<uintptr_t>(ZoomLevel())]; }

/* a dword global by its address (guesses; the address says which): see the comments at the use */
int32_t &Flag(uintptr_t address) { return OriginalGlobal<int32_t>(address); }

/* a byte global by its address */
uint8_t &ByteFlag(uintptr_t address) { return OriginalGlobal<uint8_t>(address); }

/* 0x48DB0C: an object of the list that 0x4170C0, 0x4170D0 and 0x4170E0 work on (guess: ObjectRecordList; thiscall) */
void *RecordList() { return OriginalGlobal<void *>(0x48DB0C); }

/* 0x4170D0 (thiscall, no arguments; ret; returns the count at +4 of the record list) */
uint32_t RecordListCount() { return static_cast<uint32_t>(reinterpret_cast<objects::ObjectRecordList *>(RecordList())->count); }

/* 0x4170E0 (thiscall, no arguments; ret; returns the capacity at +8 of the record list) */
uint32_t RecordListCapacity() { return static_cast<uint32_t>(reinterpret_cast<objects::ObjectRecordList *>(RecordList())->capacity); }

/* 0x463790: 31-byte items (see Notify) */
constexpr uintptr_t kNotifyItems = 0x463790;

/* 0x456EF0: the three part edges of the status bar (copied from the exe); 0x46CE0C: the text of the status bar parts (see
 * UpdateStatusBarParts) */
constexpr int32_t kStatusBarPartEdges[3] = {120, 240, -1};
constexpr uintptr_t kStatusBarText = 0x46CE0C;

/* 0x485580: the random map settings object whose slots 0x424B30 and 0x424B50 are read (thiscall) */
constexpr uintptr_t kRandomMapSetup = 0x485580;

/* the WM_COMMAND id of the case at 0x408F6F: it copies the path in lParam to PendingMapPath() and sends WM_COMMAND 0x69
 * (OpenPendingMap) with that path (guess: a dropped file; the id is not in ViewAndFileCommand) */
constexpr uint32_t kCopyPathCommand = 0x6B;

/* a menu item of the main window's menu, found as the original does for each change (GetMenu(GetParent(window))) */
HMENU MenuOf(HWND window) { return GetMenu(GetParent(window)); }

/* CheckMenuItem with MF_CHECKED (8) or MF_UNCHECKED (0): the listing's neg, sbb, and 8 */
void CheckItem(HWND window, UINT id, bool checked) { CheckMenuItem(MenuOf(window), id, checked ? MF_CHECKED : MF_UNCHECKED); }

/* EnableMenuItem with MF_ENABLED (0) or MF_GRAYED (1) */
void EnableItem(HWND window, UINT id, bool enabled) { EnableMenuItem(MenuOf(window), id, enabled ? MF_ENABLED : MF_GRAYED); }

/* The standalone exe's toolbar (it has no toolbar bitmap of its own, see editor\resources\LngSat00.rc). The same buttons, ids,
 * styles and order as kToolbarButtons. New, Open, Save, Undo and Redo show the comctl32 standard images (STD_FILENEW, ...,
 * STD_REDOW); the brush sizes and the categories are text buttons. The original toolbar bitmap (ReplacedBitmap::ToolbarCells,
 * id 105 of LngSat00.dll) is not used here. */
int32_t StandardImageOf(int32_t command)
{
    switch (command) {
    case 40020:
        return STD_FILENEW;
    case 40021:
        return STD_FILEOPEN;
    case 40022:
        return STD_FILESAVE;
    case 4:
        return STD_UNDO;
    case 5:
        return STD_REDOW;
    default:
        return I_IMAGENONE;
    }
}

/* the text of a text button: the brush sizes (6 to 13, in the order of the toolbar: 1, 1.5, 2, 3, 4, 5, 6, 8; the bullet is 0x95 of
 * the ANSI code page) and the categories (14 Objects, 15 Settlers (the buildings), 16 Soldiers, 17 Landscape (the piles)). The
 * list style leaves more room right of a text than left of it: the space in front centres the category names */
const char *TextOf(int32_t command)
{
    switch (command) {
    case 6:
        return "\x95" "1";
    case 7:
        return "\x95" "1.5";
    case 8:
        return "\x95" "2";
    case 9:
        return "\x95" "3";
    case 10:
        return "\x95" "4";
    case 11:
        return "\x95" "5";
    case 12:
        return "\x95" "6";
    case 13:
        return "\x95" "8";
    case 14:
        return " Objects";
    case 15:
        return " Settlers";
    case 16:
        return " Soldiers";
    case 17:
        return " Landscape";
    default:
        return nullptr;
    }
}

HWND CreateStandaloneToolbar(HWND parent)
{
    HWND toolbar = CreateWindowExA(0, TOOLBARCLASSNAMEA, nullptr, 0x54000900 | TBSTYLE_LIST /* text beside, not under */,
                                   0, 0, 0, 0, parent,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(1)), GetModuleHandleA(nullptr), nullptr);
    /* the font of the standalone's dialogs, "MS Shell Dlg" (Wine compatible), at 10 points: two points above the dialogs', to suit the
     * height that the icons give the buttons */
    static HFONT toolbarFont = nullptr;
    if (toolbarFont == nullptr) {
        HDC screen = GetDC(nullptr);
        const int32_t height = -MulDiv(10, GetDeviceCaps(screen, LOGPIXELSY), 72);
        ReleaseDC(nullptr, screen);
        toolbarFont = CreateFontA(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                  CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "MS Shell Dlg");
    }
    SendMessageA(toolbar, WM_SETFONT, reinterpret_cast<WPARAM>(toolbarFont), FALSE);
    SendMessageA(toolbar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    TBADDBITMAP standardImages = {HINST_COMMCTRL, IDB_STD_SMALL_COLOR};
    SendMessageA(toolbar, TB_ADDBITMAP, 0, reinterpret_cast<LPARAM>(&standardImages));

    TBBUTTON buttons[20];
    for (int index = 0; index < 20; ++index) {
        buttons[index] = kToolbarButtons[index];
        const char *text = TextOf(static_cast<int32_t>(buttons[index].idCommand));
        if (text != nullptr) {
            buttons[index].iBitmap = I_IMAGENONE;
            buttons[index].fsStyle |= BTNS_AUTOSIZE; /* as wide as its text */
            buttons[index].iString = SendMessageA(toolbar, TB_ADDSTRINGA, 0, reinterpret_cast<LPARAM>(text));
        } else {
            buttons[index].iBitmap = StandardImageOf(static_cast<int32_t>(buttons[index].idCommand));
            buttons[index].iString = -1;
            if (!(buttons[index].fsStyle & BTNS_SEP))
                buttons[index].fsStyle |= BTNS_AUTOSIZE;
        }
    }
    SendMessageA(toolbar, TB_ADDBUTTONSA, 20, reinterpret_cast<LPARAM>(buttons));
    return toolbar;
}

/* ---- WM_CREATE (1), 0x40884F ---- */
LRESULT Create(HWND window)
{
    DragAcceptFiles(window, TRUE);
    ZoomPen() = CreatePen(PS_SOLID, static_cast<int32_t>(ZoomScale()), 0xFFFFFF);

    /* the original passes its stack slot as the lParam of the message below and then fills it with GetClientRect; the
     * message takes no rectangle, so the slot is the same local here too */
    RECT client;
    if (startup::OwnResourceModule()) {
        ToolBarWindow() = CreateStandaloneToolbar(GetParent(window));
    } else {
        ToolBarWindow() = CreateToolbarEx(
            GetParent(window), 0x54000900, 1, 1, LanguageModule(), 0x69, kToolbarButtons, 0x14, 0, 0,
            0, 0, sizeof(TBBUTTON)); /* COMCTL32 CreateToolbarEx; uStructSize is 0x14 */
    }
    SendMessageA(ToolBarWindow(), WM_USER + 0x27 /* a toolbar message of the original (guess: TB_SETPARENT) */, 0x10001,
                 reinterpret_cast<LPARAM>(&client));
    ShowWindow(ToolBarWindow(), SW_SHOW);
    GetClientRect(window, &client);

    /* GfxEngine.dll IGfxEngine::SetTriangleSize (stdcall; the scale in the high word) */
    SetTriangleSize(GfxEngineObject(), static_cast<int32_t>(ZoomScale() << 16));

    /* dialog 117 (tool selection) when the flag at 0x46C8A4 is set, else the check of 0x9C53 is cleared */
    if (Flag(0x46C8A4) != 0) {
        const HWND dialog = CreateDialogParamA(LanguageModule(), MAKEINTRESOURCEA(0x75), GetParent(window),
                                               dialogs::ToolSelectionDialogProc, 0);
        ToolSelectionWindow() = dialog;
        SetWindowPos(dialog, nullptr, Flag(0x46C894), Flag(0x46C898), Flag(0x46C89C), Flag(0x46C8A0), SWP_SHOWWINDOW);
    } else {
        CheckItem(window, 0x9C53 /* ShowToolSelection */, false);
    }

    /* dialog 271 (minimap) when the flag at 0x46C8B0 is set */
    if (Flag(0x46C8B0) != 0) {
        const HWND dialog = CreateDialogParamA(LanguageModule(), MAKEINTRESOURCEA(0x10F), GetParent(window),
                                               dialogs::MiniMapDialogProc, 0);
        MiniMapWindow() = dialog;
        SetWindowPos(dialog, nullptr, Flag(0x46C8A8), Flag(0x46C8AC), 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW);
    } else {
        CheckItem(window, 0x9CA1, false);
    }

    /* dialog 128 (tool settings) when the flag at 0x46C8D0 is set */
    if (Flag(0x46C8D0) != 0) {
        const HWND dialog = CreateDialogParamA(LanguageModule(), MAKEINTRESOURCEA(0x80), GetParent(window),
                                               dialogs::ToolSettingsDialogProc, 0);
        ToolSettingsWindow() = dialog;
        SetWindowPos(dialog, nullptr, Flag(0x46C8C8), Flag(0x46C8CC), 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW);
    } else {
        CheckItem(window, 0x9C6A, false);
    }

    /* the tool bar: buttons 6 to 13 are the zoom levels, one checked; then the menu checks that follow each button */
    const HWND toolBar = ToolBarWindow();
    for (int32_t level = 0; level < 8; ++level) {
        SendMessageA(toolBar, ControlMessage::ToolBarCheckButton, static_cast<WPARAM>(6 + level), ZoomLevel() == level);
    }
    SendMessageA(toolBar, ControlMessage::ToolBarCheckButton, 0xE, Flag(0x46C8BC));
    CheckItem(window, 0x9C60 /* ShowObjects */, Flag(0x46C8BC) != 0);

    SendMessageA(toolBar, ControlMessage::ToolBarCheckButton, 0xF, Flag(0x46C8C4));
    CheckItem(window, 0x9C66, Flag(0x46C8C4) != 0);

    SendMessageA(toolBar, ControlMessage::ToolBarCheckButton, 0x10, Flag(0x46C8E4));
    CheckItem(window, 0x9C74, Flag(0x46C8E4) != 0);

    SendMessageA(toolBar, ControlMessage::ToolBarCheckButton, 0x11, Flag(0x46C8F4));
    CheckItem(window, 0x9C77, Flag(0x46C8F4) != 0);

    CheckItem(window, 0x9C73, Flag(0x46C8DC) != 0);
    CheckItem(window, 0x9C61 /* ShowAnimations */, Flag(0x46C8C0) != 0);
    CheckItem(window, 0x9C70, Flag(0x46C8D8) != 0);

    /* three items of one group (0x9C9C to 0x9C9E) that count from the value at 0x46C910 (guess: a view mode) */
    const int32_t mode = Flag(0x46C910);
    CheckItem(window, 0x9C9C, mode >= 1);
    CheckItem(window, 0x9C9D, mode >= 2);
    EnableItem(window, 0x9C9D, !(mode < 1));
    CheckItem(window, 0x9C9E, mode >= 3);
    EnableItem(window, 0x9C9E, !(mode < 2));

    /* the status bar: three parts, placed by UpdateStatusBarParts (cdecl) */
    StatusBarWindow() = CreateWindowExA(0, "msctls_statusbar32", nullptr, 0x40000100 /* WS_CHILD | SBARS_SIZEGRIP */, 0,
                                        0, 0, 0, GetParent(window), nullptr, LanguageModule(), nullptr);
    SendMessageA(StatusBarWindow(), SB_SETPARTS, 3, reinterpret_cast<LPARAM>(kStatusBarPartEdges));
    dialogs::UpdateStatusBarParts(StatusBarWindow(), 0x100, -1, -1, reinterpret_cast<const char *>(OriginalAddress(kStatusBarText)));
    ShowWindow(StatusBarWindow(), SW_SHOW);

    /* enabled unless the flag bits 0 and 1 of the confirmed map settings are clear */
    const uint8_t settingsFlags = static_cast<uint8_t>(ConfirmedMapSettings().modeFlags);
    EnableItem(window, 0x9C7E /* VictoryConditions */, (settingsFlags & 3) != 0);

    SetTimer(window, 1, 0x28, nullptr);
    return 0;
}

/* ---- WM_DESTROY (2), 0x40881C ---- */
LRESULT Destroy(HWND window)
{
    KillTimer(window, 1);
    tools::MapData::Release();
    DeleteObject(ZoomPen());
    ZoomPen() = nullptr;
    return 0;
}

/* ---- WM_SIZE (5), 0x40871C: only does something while the window is minimised ---- */
LRESULT Size(HWND window, LPARAM lParam)
{
    ByteFlag(0x48DB14) = 0; /* SizeChangeByte */
    const int32_t lowWord = static_cast<int32_t>(static_cast<uint32_t>(lParam) & 0xFFFF);
    const int32_t highWord = static_cast<int32_t>(static_cast<uint32_t>(lParam) >> 16);
    /* GfxEngine render environment (cdecl, four arguments as pushed; 0x417AE0). Its header gives three arguments: the
     * listing pushes the window first, then the two words of lParam and the scale. */
    const bool environmentStored = gfx::S4R_UpdateRenderEnvironment(
        static_cast<int32_t>(reinterpret_cast<intptr_t>(window)), lowWord, highWord);
    RedrawRequested() = 1;

    if (!IsIconic(window)) {
        return 0;
    }
    if (!environmentStored && ByteFlag(0x46CE5C) == 0) {
        ByteFlag(0x46CE5C) = 1;
        LoadTextBuffers(0x189, 0x201, 0);
        /* the listing passes the caption buffer (0x46B840) as lpText and the buffer 0x46B014 as lpCaption */
        MessageBoxA(window, MessageCaptionBuffer(), MessageTextBuffer(), 0x10);
    }

    /* the random map settings give the two values that centre the view (0x424B30 and 0x424B50, thiscall, slot 1) */
    const uint32_t thirdValue = mapsupport::S4R_RandomMapSetup_SlotThirdValue(
        reinterpret_cast<mapsupport::RandomMapSetup *>(OriginalAddress(kRandomMapSetup)), 1);
    const uint32_t secondValue = mapsupport::S4R_RandomMapSetup_SlotSecondValue(
        reinterpret_cast<mapsupport::RandomMapSetup *>(OriginalAddress(kRandomMapSetup)), 1);
    application::CenterViewOnMapIndices(static_cast<int32_t>(secondValue), static_cast<int32_t>(thirdValue));
    tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow());

    if (ByteFlag(0x46CE5E) != 0) {
        return 0;
    }
    objects::CursorCheck::RecreatePicture(window);
    void *picture = CursorPicture();
    if (picture == nullptr) {
        return 0;
    }
    settings::S4R_EditorSettings_HideGuiSurface(reinterpret_cast<settings::EditorSettings *>(picture));
    return 0;
}

/* ---- WM_PAINT (0xF), 0x408D9F ---- */
LRESULT Paint(HWND window)
{
    void *records = RecordList();
    if (records != nullptr && objects::S4R_ObjectRecordList_TakeRecords(reinterpret_cast<objects::ObjectRecordList *>(records)) != nullptr) {
        const uint32_t firstState = RecordListCount();
        SendMessageA(ToolBarWindow(), WM_USER + 1 /* TB_ENABLEBUTTON */, 4, static_cast<LPARAM>(firstState));
        const uint32_t secondState = RecordListCount();
        /* the listing sets EnableMenuItem's flag to 1 (grayed) when the value is 0 */
        EnableItem(window, 0x9C64 /* Undo */, secondState != 0);

        const uint32_t thirdState = RecordListCapacity();
        SendMessageA(ToolBarWindow(), WM_USER + 1 /* TB_ENABLEBUTTON */, 5, static_cast<LPARAM>(thirdState));
        const uint32_t fourthState = RecordListCapacity();
        EnableItem(window, 0x9C65 /* Redo */, fourthState != 0);
    }

    RECT client;
    GetClientRect(window, &client);
    PAINTSTRUCT paint;
    BeginPaint(window, &paint);
    if (client.bottom - client.top > 0) {
        void *engine = GfxEngineObject();
        /* IGfxEngine::IsInitialized and IGfxEngine::ShowFrame (stdcall, the engine first) */
        if (::editor::imports::gfxengine::IsInitialized()(engine) && ByteFlag(0x48DB14) != 0) {
            ::editor::imports::gfxengine::ShowFrame()(engine);
        }
    }
    EndPaint(window, &paint);
    return 0;
}

/* ---- WM_CLOSE (0x10), 0x40BBFF ---- */
LRESULT Close(HWND window)
{
    CommandDialogOpen() = 1;
    if (dialogs::ConfirmWithYesNoCancel(window) != 0) {
        mainwindow::WriteUserSettingsFile(&UserSettings());
        void *picture = CursorPicture();
        if (picture != nullptr) {
            settings::S4R_EditorSettings_HideGuiSurface(reinterpret_cast<settings::EditorSettings *>(picture));
            application::InvalidateClientArea(window);
            void *owned = CursorPicture();
            if (owned != nullptr) {
                settings::S4R_EditorSettings_ReleaseOwnedObject(reinterpret_cast<settings::EditorSettings *>(owned));
                free(owned);
            }
            OriginalGlobal<void *>(0x46CE54) = nullptr; /* CursorPicture */
        }

        DestroyWindow(StatusBarWindow());
        DestroyWindow(ToolBarWindow());
        if (ToolSelectionWindow() != nullptr) {
            DestroyWindow(ToolSelectionWindow());
        }
        if (ToolSettingsWindow() != nullptr) {
            DestroyWindow(ToolSettingsWindow());
        }
        DestroyWindow(GetParent(window));
    }
    CommandDialogOpen() = 0;
    return 0;
}

/* ---- WM_NOTIFY (0x4E), 0x40BBB5: the code -520 (0xFFFFFDF8) gives the item of the notification's id ---- */
struct NotificationWithItem {
    NMHDR header;
    uint8_t *item; /* at offset 0xC, written here */
};

LRESULT Notify(LPARAM lParam)
{
    auto *notification = reinterpret_cast<NotificationWithItem *>(lParam);
    if (notification->header.code != static_cast<UINT>(-520)) {
        return 0;
    }
    /* the first record whose id is the notification's idFrom; index 0 when none is */
    int32_t index = 0;
    for (int32_t candidate = 0; candidate < 20; ++candidate) {
        if (static_cast<uint32_t>(kToolbarButtons[candidate].idCommand) ==
            static_cast<uint32_t>(notification->header.idFrom)) {
            index = candidate;
            break;
        }
    }
    notification->item = OriginalPointer<uint8_t>(kNotifyItems + 31u * static_cast<uintptr_t>(index));
    return 0;
}

/* ---- WM_COMMAND (0x111), 0x408ED3: the case blocks of 0x408FB0 and up are the helpers' ---- */
LRESULT Command(HWND window, WPARAM wParam, LPARAM lParam)
{
    const uint32_t command = LOWORD(wParam);
    if (HandleViewAndFileCommand(window, command, lParam)) {
        return 0;
    }
    if (HandleToolCommand(window, command, lParam)) {
        return 0;
    }
    if (HandleToolCommandFirst(window, command, lParam)) {
        return 0;
    }
    if (HandleToolCommandSecond(window, command, lParam)) {
        return 0;
    }
    if (HandleToolCommandThird(window, command, lParam)) {
        return 0;
    }
    if (HandleRandomMapCommand(window, command, lParam)) {
        return 0;
    }
    if (HandleEditCommand(window, command, lParam)) {
        return 0;
    }
    if (command == kCopyPathCommand) {
        /* 0x408F6F: the path in lParam goes to 0x463A00 (PendingMapPath()), then WM_COMMAND 0x69 (OpenPendingMap) is sent
         * with that path in lParam; the original copies the bytes up to and including the terminating zero */
        util::CopyText(PendingMapPath(), reinterpret_cast<const char *>(lParam), ::editor::startup::kOpenMapPathBufferBytes);
        SendMessageA(window, WM_COMMAND, 0x69, reinterpret_cast<LPARAM>(PendingMapPath()));
        return 0;
    }
    return DefWindowProcA(window, WM_COMMAND, wParam, lParam);
}

} // namespace

LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CREATE:
        return Create(window);
    case WM_DESTROY:
        return Destroy(window);
    case WM_SIZE:
        return Size(window, lParam);
    case WM_PAINT:
        return Paint(window);
    case WM_ERASEBKGND:
        if (!StartupNotice::Pending())
            return DefWindowProcA(window, message, wParam, lParam);
        StartupNotice::Draw(window, reinterpret_cast<HDC>(wParam));
        return 1;
    case WM_CLOSE:
        return Close(window);
    case WM_NOTIFY:
        return Notify(lParam);
    case WM_COMMAND:
        return Command(window, wParam, lParam);
    case WM_MOUSEWHEEL: /* not in the original */
        ZoomByWheel(window, GET_WHEEL_DELTA_WPARAM(wParam));
        return 0;
    case WM_TIMER:
        StartupNotice::Pending() = false;
        HandleTimerMessage(window, wParam, lParam);
        return 0;
    default: {
        LRESULT result = 0;
        if (HandleMouseMessage(window, message, wParam, lParam, result))
            return result;
        return DefWindowProcA(window, message, wParam, lParam);
    }
    }
}

} // namespace editor::mainwindow
