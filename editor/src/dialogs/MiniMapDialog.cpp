/* MiniMapDialog.cpp - 0x406980, see LargeDialogProcs.hpp. */
#include "dialogs/LargeDialogProcs.hpp"

#include "Original.hpp"
#include "WindowMessage.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "controls/MiniMapControl.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mapsupport/MapSupportGlobals.hpp"

namespace editor::dialogs {

namespace {

/* the menu command that closes the minimap */
constexpr WPARAM kToggleMiniMapCommand = 0x9CA1;

/* the float at 0x445690; times a width of at most 24 bits it is exact in double, so no x87 code is needed */
constexpr float kMiniMapScale = 0.00625f;

void DrawAtCursor()
{
    /* the 8 values of the table at 0x4455A8 (guess: tool sizes) */
    static constexpr int32_t kToolSizes[8] = {6, 10, 14, 18, 24, 30, 38, 48};
    Original<void (*)(int32_t, int32_t, int32_t, int32_t)>(0x417BA0)(
        mainwindow::CursorColumn(), mainwindow::CursorRow(), kToolSizes[mainwindow::UserSettings().toolSizeIndex], 0);
}

void EnableEngineMiniMap(int32_t x, int32_t y)
{
    /* GfxEngine.dll IGfxEngine::EnableMiniMap */
    OriginalGlobal<bool(__stdcall *)(void *, bool, int32_t, int32_t, HWND)>(0x4450C4)(
        mainwindow::GfxEngineObject(), true, x, y, mainwindow::MiniMapWindow());
}

void Initialize(HWND dialog)
{
    const mainwindow::UserSettingsBlock &settings = mainwindow::UserSettings();
    CheckDlgButton(dialog, MiniMapControl::ShowBuildings, settings.miniMapBuildings != 0);
    CheckDlgButton(dialog, MiniMapControl::ShowSettlers, settings.miniMapSettlers != 0);
    CheckDlgButton(dialog, MiniMapControl::ShowObjects, settings.miniMapObjects != 0);
    CheckDlgButton(dialog, MiniMapControl::ShowPiles, settings.miniMapPiles != 0);
}

void Moved(HWND window)
{
    RECT rectangle;
    GetWindowRect(window, &rectangle);
    mainwindow::UserSettings().miniMapLeft = rectangle.left;
    mainwindow::UserSettings().miniMapTop = rectangle.top;

    POINT origin = {0, 0};
    ClientToScreen(mainwindow::MiniMapWindow(), &origin);
    EnableEngineMiniMap(origin.x, origin.y);
    if (mainwindow::GfxEngineObject() != nullptr)
        EnableEngineMiniMap(origin.x, origin.y); /* the original calls it twice */
}

void CheckBoxClicked(HWND dialog, int32_t controlId, uint8_t &value)
{
    value = IsDlgButtonChecked(dialog, controlId) == BST_CHECKED;
    /* GfxEngine.dll IGfxEngine::ForceMiniMapRefresh */
    OriginalGlobal<void(__stdcall *)(void *)>(0x4450C8)(mainwindow::GfxEngineObject());
    DrawAtCursor();
    mainwindow::RedrawRequested() = 1;
}

/* a left click or drag on the diamond shaped map centres the view there */
void Mouse(HWND dialog, UINT message, LPARAM lParam)
{
    const int32_t x = LOWORD(lParam);
    const int32_t y = HIWORD(lParam);
    if (y >= 160)
        return;
    const int32_t half = y / 2;
    if (x < 80 - half || x >= 240 - half)
        return;
    if (mainwindow::MiniMapDragging() == 0 && message != WM_LBUTTONDOWN)
        return;

    const int32_t width = mapsupport::MapWidth(); /* the original calls the getter 0x41DF40 */
    mainwindow::MiniMapDragging() = 1;
    const double scale = width * static_cast<double>(kMiniMapScale);
    const int32_t row = static_cast<int32_t>(y * scale);
    const int32_t column = static_cast<int32_t>((x + half - 80) * scale);
    application::CenterViewOnMapIndices(column, row);
    if (message == WM_LBUTTONDOWN) {
        DrawAtCursor();
        application::InvalidateClientArea(GetParent(dialog));
    }
}

} // namespace

INT_PTR WINAPI MiniMapDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WindowMessage::InitDialog:
        Initialize(dialog);
        return 1;
    case WM_MOVE:
        Moved(dialog);
        return 1;
    case WM_CLOSE:
        SendMessageA(GetParent(dialog), WindowMessage::Command, kToggleMiniMapCommand, 0);
        return 1;
    case WindowMessage::Command: {
        const int32_t controlId = LOWORD(wParam);
        mainwindow::UserSettingsBlock &settings = mainwindow::UserSettings();
        if (controlId == 0x10) /* WM_CLOSE's number as a command id, as the original tests it */
            DestroyWindow(dialog);
        else if (controlId == MiniMapControl::ShowBuildings)
            CheckBoxClicked(dialog, controlId, settings.miniMapBuildings);
        else if (controlId == MiniMapControl::ShowSettlers)
            CheckBoxClicked(dialog, controlId, settings.miniMapSettlers);
        else if (controlId == MiniMapControl::ShowObjects)
            CheckBoxClicked(dialog, controlId, settings.miniMapObjects);
        else if (controlId == MiniMapControl::ShowPiles)
            CheckBoxClicked(dialog, controlId, settings.miniMapPiles);
        return 1;
    }
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
        Mouse(dialog, message, lParam);
        return 1;
    case WM_LBUTTONUP:
        mainwindow::MiniMapDragging() = 0;
        return 1;
    default:
        return 0;
    }
}

} // namespace editor::dialogs
