/* ToolSettingsDialog.cpp - 0x40CE20, see LargeDialogProcs.hpp. */
#include "dialogs/LargeDialogProcs.hpp"

#include <stdlib.h>

#include <commctrl.h>

#include "Original.hpp"
#include "WindowMessage.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "controls/ToolSettingsControl.hpp"
#include "dialogs/EditorDialogMessages.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ObjectRecordTableEntry.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "world/WorldGlobals.hpp"

namespace editor::dialogs {

namespace {

/* menu commands sent to the main window */
constexpr WPARAM kPartySettingsCommand = 0x9C68;    /* guess: opens the party settings */
constexpr WPARAM kCloseToolSettingsCommand = 0x9C6A; /* guess: shows or hides this window */

constexpr int32_t kMaximumToolWidth = 25; /* what 0x41DCF0 returns */
constexpr int32_t kMaximumSprayDensity = 25;

/* the widths behind the radio buttons; "free" takes the edit box */
struct FixedWidth {
    int32_t controlId;
    uint8_t width;
    const char *text;
};
constexpr FixedWidth kFixedWidths[4] = {
    {ToolSettingsControl::WidthPoint, 1, "1"},
    {ToolSettingsControl::WidthThin, 3, "3"},
    {ToolSettingsControl::WidthMedium, 6, "6"},
    {ToolSettingsControl::WidthBroad, 12, "12"},
};

void EnableControl(HWND dialog, int32_t controlId, bool enabled)
{
    EnableWindow(GetDlgItem(dialog, controlId), enabled);
}

void RequestRedraw()
{
    mainwindow::RedrawRequested() = 1;
}

/* fills the colour field with the active party's colour */
void Paint(HWND dialog)
{
    PAINTSTRUCT paint;
    BeginPaint(dialog, &paint);
    RECT field;
    GetClientRect(GetDlgItem(dialog, ToolSettingsControl::PartyColor), &field);
    int32_t color[4] = {0xFF, 0, 0, 0}; /* SGfxColor: red, green, blue, and room for a fourth value */
    void *engine = mainwindow::GfxEngineObject();
    if (engine != nullptr) {
        /* GfxEngine.dll IGfxEngine::GetPlayerColor */
        OriginalGlobal<bool(__stdcall *)(void *, int32_t, int32_t *)>(0x4450B8)(
            engine, mainwindow::UserSettings().activeParty - 1, color);
    }
    const HBRUSH brush = CreateSolidBrush(static_cast<COLORREF>(((color[2] << 8) + color[1]) * 0x100 + color[0]));
    const HDC deviceContext = GetDC(GetDlgItem(dialog, ToolSettingsControl::PartyColor));
    SelectObject(deviceContext, brush);
    FillRect(deviceContext, &field, brush);
    ReleaseDC(GetDlgItem(dialog, ToolSettingsControl::PartyColor), deviceContext);
    DeleteObject(brush);
    EndPaint(dialog, &paint);
}

void InvalidateColorField(HWND dialog)
{
    RECT field;
    GetClientRect(GetDlgItem(dialog, ToolSettingsControl::PartyColor), &field);
    InvalidateRect(dialog, &field, TRUE);
}

void Initialize(HWND dialog)
{
    mainwindow::UserSettingsBlock &settings = mainwindow::UserSettings();
    const mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();

    int32_t checkedWidth = ToolSettingsControl::WidthFree;
    for (int index = 0; index < 4; ++index)
        if (settings.toolWidth == kFixedWidths[index].width)
            checkedWidth = kFixedWidths[index].controlId;
    EnableControl(dialog, ToolSettingsControl::WidthEdit, checkedWidth == ToolSettingsControl::WidthFree);
    EnableControl(dialog, ToolSettingsControl::WidthSpin, checkedWidth == ToolSettingsControl::WidthFree);

    SendMessageA(GetDlgItem(dialog, ToolSettingsControl::WidthSpin), UDM_SETRANGE, 0, MAKELPARAM(kMaximumToolWidth, 1));
    SendMessageA(GetDlgItem(dialog, ToolSettingsControl::WidthSpin), UDM_SETPOS, 0, settings.toolWidth);
    SendMessageA(GetDlgItem(dialog, ToolSettingsControl::SprayDensitySpin), UDM_SETRANGE, 0,
                 MAKELPARAM(kMaximumSprayDensity, 1));
    SendMessageA(GetDlgItem(dialog, ToolSettingsControl::SprayDensitySpin), UDM_SETPOS, 0, settings.sprayDensity);
    CheckDlgButton(dialog, ToolSettingsControl::ActivateSpray, static_cast<UINT>(abs(settings.sprayActive)));
    CheckDlgButton(dialog, ToolSettingsControl::Speckle, static_cast<UINT>(abs(settings.speckle)));
    EnableControl(dialog, ToolSettingsControl::SprayDensity, settings.sprayActive != 0);
    EnableControl(dialog, ToolSettingsControl::SprayDensitySpin, settings.sprayActive != 0);
    CheckRadioButton(dialog, ToolSettingsControl::WidthPoint, ToolSettingsControl::WidthBroad, checkedWidth);

    EnableControl(dialog, ToolSettingsControl::ActivePartySpin, setup.SlotCount() > 1);
    EnableControl(dialog, ToolSettingsControl::ActiveParty, setup.SlotCount() > 1);
    if (setup.SlotCount() > 1)
        SendMessageA(GetDlgItem(dialog, ToolSettingsControl::ActivePartySpin), UDM_SETRANGE, 0,
                     MAKELPARAM(setup.SlotCount(), 1));
    if (settings.activeParty > setup.SlotCount())
        settings.activeParty = setup.SlotCount();
    SetDlgItemInt(dialog, ToolSettingsControl::ActiveParty, static_cast<UINT>(settings.activeParty), FALSE);
}

/* a click on one of the three spin controls */
void SpinClicked(HWND dialog, const NMUPDOWN &notification)
{
    if (notification.hdr.code != static_cast<UINT>(UDN_DELTAPOS))
        return;
    mainwindow::UserSettingsBlock &settings = mainwindow::UserSettings();
    if (notification.hdr.idFrom == ToolSettingsControl::WidthSpin) {
        uint8_t width = static_cast<uint8_t>(notification.iDelta + notification.iPos);
        if (width > kMaximumToolWidth)
            width = kMaximumToolWidth;
        if (width < 1)
            width = 1;
        settings.toolWidth = width;
        RequestRedraw();
    }
    if (notification.hdr.idFrom == ToolSettingsControl::SprayDensitySpin) {
        /* the edit box's value, which does not have the click applied yet, as the original takes it */
        uint8_t density =
            static_cast<uint8_t>(GetDlgItemInt(dialog, ToolSettingsControl::SprayDensity, nullptr, FALSE));
        if (density > kMaximumSprayDensity)
            density = kMaximumSprayDensity;
        else if (density < 1)
            density = 1;
        settings.sprayDensity = density;
    }
    if (notification.hdr.idFrom == ToolSettingsControl::ActivePartySpin) {
        const mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
        int32_t party = notification.iPos + notification.iDelta;
        if (party < 1)
            party = 1;
        if (party > setup.SlotCount())
            party = setup.SlotCount();
        settings.activeParty = party;
        SetDlgItemInt(dialog, ToolSettingsControl::ActiveParty, static_cast<UINT>(party), FALSE);
        InvalidateColorField(dialog);
        RequestRedraw();
    }
}

/* a click on the colour field: shows the active party's start position */
void ColorFieldClicked(HWND dialog, LPARAM position)
{
    const HWND field = GetDlgItem(dialog, ToolSettingsControl::PartyColor);
    const POINT point = {LOWORD(position), HIWORD(position)};
    if (ChildWindowFromPoint(dialog, point) != field)
        return;
    const mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    const mainwindow::UserSettingsBlock &settings = mainwindow::UserSettings();
    application::CenterViewOnMapIndices(static_cast<int32_t>(setup.SlotSecondValue(settings.activeParty)),
                                        static_cast<int32_t>(setup.SlotThirdValue(settings.activeParty)));
    /* the 8 values of the table at 0x4455A8 (guess: tool sizes) */
    static constexpr int32_t kToolSizes[8] = {6, 10, 14, 18, 24, 30, 38, 48};
    Original<void (*)(int32_t, int32_t, int32_t, int32_t)>(0x417BA0)(
        mainwindow::CursorColumn(), mainwindow::CursorRow(), kToolSizes[settings.toolSizeIndex], 0);
    application::InvalidateClientArea(GetParent(dialog));
}

/* the message of the selected tool (the category of its record) */
void ShowSelectedToolMessage()
{
    const mainwindow::ObjectRecordTableEntry *records =
        &OriginalGlobal<mainwindow::ObjectRecordTableEntry>(0x44F0C0);
    ShowMessageForCode(static_cast<uint16_t>(records[world::CurrentRecordIndexWord()].category));
}

void SprayClicked(HWND dialog)
{
    mainwindow::UserSettingsBlock &settings = mainwindow::UserSettings();
    settings.sprayActive = IsDlgButtonChecked(dialog, ToolSettingsControl::ActivateSpray) == BST_CHECKED;
    EnableControl(dialog, ToolSettingsControl::SprayDensity, settings.sprayActive != 0);
    EnableControl(dialog, ToolSettingsControl::SprayDensitySpin, settings.sprayActive != 0);
    ShowSelectedToolMessage();
}

/* a number typed into one of the edit boxes, clamped to 1 to highest; false when the box was not changed by the user */
bool ReadEditedNumber(HWND dialog, int32_t controlId, int32_t highest, int32_t &value)
{
    if (!SendMessageA(GetDlgItem(dialog, controlId), EM_GETMODIFY, 0, 0))
        return false;
    const int32_t typed = static_cast<int32_t>(GetDlgItemInt(dialog, controlId, nullptr, FALSE));
    value = typed;
    if (value < 1)
        value = 1;
    else if (value > highest)
        value = highest;
    if (value != typed)
        SetDlgItemInt(dialog, controlId, static_cast<UINT>(value), FALSE);
    return true;
}

void Command(HWND dialog, WPARAM wParam)
{
    mainwindow::UserSettingsBlock &settings = mainwindow::UserSettings();
    const int32_t controlId = LOWORD(wParam);
    int32_t value = 0;
    switch (controlId) {
    case 0x10: /* the number of WM_CLOSE as a command id */
        DestroyWindow(dialog);
        break;
    case ToolSettingsControl::WidthPoint:
    case ToolSettingsControl::WidthThin:
    case ToolSettingsControl::WidthMedium:
    case ToolSettingsControl::WidthBroad:
        if (IsDlgButtonChecked(dialog, controlId) != BST_CHECKED)
            break;
        for (int index = 0; index < 4; ++index) {
            if (kFixedWidths[index].controlId != controlId)
                continue;
            settings.toolWidth = kFixedWidths[index].width;
            SendMessageA(GetDlgItem(dialog, ToolSettingsControl::WidthEdit), WM_SETTEXT, 0,
                         reinterpret_cast<LPARAM>(kFixedWidths[index].text));
        }
        EnableControl(dialog, ToolSettingsControl::WidthEdit, false);
        EnableControl(dialog, ToolSettingsControl::WidthSpin, false);
        RequestRedraw();
        break;
    case ToolSettingsControl::WidthFree:
        if (IsDlgButtonChecked(dialog, ToolSettingsControl::WidthFree) == BST_CHECKED) {
            EnableControl(dialog, ToolSettingsControl::WidthEdit, true);
            EnableControl(dialog, ToolSettingsControl::WidthSpin, true);
        }
        break;
    case ToolSettingsControl::WidthEdit:
        if (ReadEditedNumber(dialog, ToolSettingsControl::WidthEdit, kMaximumToolWidth, value)) {
            settings.toolWidth = static_cast<uint8_t>(value);
            RequestRedraw();
        }
        break;
    case ToolSettingsControl::ActivateSpray:
        SprayClicked(dialog);
        break;
    case ToolSettingsControl::SprayDensity:
        if (ReadEditedNumber(dialog, ToolSettingsControl::SprayDensity, kMaximumSprayDensity, value))
            settings.sprayDensity = static_cast<uint8_t>(value);
        break;
    case ToolSettingsControl::ActiveParty:
        if (ReadEditedNumber(dialog, ToolSettingsControl::ActiveParty,
                             mapsupport::RandomMapSetup::Instance().SlotCount(), value)) {
            settings.activeParty = value;
            InvalidateColorField(dialog);
            RequestRedraw();
        }
        break;
    case ToolSettingsControl::PartyButton:
        SendMessageA(GetParent(dialog), WindowMessage::Command, kPartySettingsCommand, 0);
        break;
    case ToolSettingsControl::Speckle:
        settings.speckle = IsDlgButtonChecked(dialog, ToolSettingsControl::Speckle) == BST_CHECKED;
        break;
    default:
        break;
    }
}

} // namespace

INT_PTR WINAPI ToolSettingsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_MOVE: {
        RECT window;
        GetWindowRect(dialog, &window);
        mainwindow::UserSettings().toolSettingsLeft = window.left;
        mainwindow::UserSettings().toolSettingsTop = window.top;
        return 1;
    }
    case WM_PAINT:
        Paint(dialog);
        return 1;
    case WM_CLOSE:
        SendMessageA(GetParent(dialog), WindowMessage::Command, kCloseToolSettingsCommand, 0);
        return 1;
    case WindowMessage::Notify:
        SpinClicked(dialog, *reinterpret_cast<const NMUPDOWN *>(lParam));
        return 1;
    case WindowMessage::InitDialog:
        Initialize(dialog);
        return 1;
    case WindowMessage::Command:
        Command(dialog, wParam);
        return 1;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        ColorFieldClicked(dialog, lParam);
        return 1;
    default:
        return 0;
    }
}

} // namespace editor::dialogs
