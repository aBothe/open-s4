/* WindowTimer.cpp - the WM_TIMER case (0x113) of 0x4086C0, the window procedure of the editor's main window (WindowTimer.hpp).
 * Ported from the listing of the block 0x40BCAA to 0x40C015 (build\editor\listing\0040b0c0.asm, lines 889 to 1134). Every
 * exit of the block leaves eax = 0 (the exits 0x40C765 and 0x40C788 of the procedure's epilogue), so the procedure
 * returns 0 after this function.
 *
 * Called ported code: S4R_ClosestGfxMapPoint (0x428BF0), CursorCheck::RecreatePicture (0x4106A0), CursorCheck::Show
 * (0x417DF0), EditorSettings::ShowGuiSurface and HideGuiSurface (0x429B30, 0x429940), MapViewRedraw::Redraw (0x417BA0).
 * Not ported, through Original<>: InvalidateClientArea (0x406950, cdecl, the window).
 *
 * The tick scaling uses integer arithmetic instead of x87: 0x445694 is 0.015f, which is 16106128 / 2^30 (the mantissa and
 * the exponent of its bits 0x3C75C290). GetTickCount times it is exact in 56 bits, and _ftol (0x44455C, the import
 * MSVCRT _ftol at 0x44527C) truncates it, so a shift of the integer product gives the same dword.
 *
 * Guessed names (from their use in this block; the addresses are certain): 0x46AA50 LastAnimationTick, 0x46CDD4
 * NoRedrawFlag, 0x46CDD8 ScrollFromDragOrigin, 0x46CDA0 DragActive, 0x46CD90 and 0x46CD94 DragStart, 0x46CDA4 and 0x46CDA8
 * DragOrigin, 0x46AA4C and 0x46B00C DragDelta, 0x456F88 and 0x456F8C LastRedraw, 0x46CDDC ViewRedrawFlag (its name
 * WindowSizeChanged in MainWindowLargeGlobals.hpp is a guess too), 0x46CE5C RenderFailedFlag (its use in WM_SIZE is
 * the same byte). 0x46CE64 is the window whose placement the block saves and restores; the global is the one that
 * SaveCommandWindow names in ViewAndFileCommandGlobals.hpp, whose name is a guess too. */
#include "mainwindow/WindowTimer.hpp"

#include <stdint.h>
#include <windows.h>

#include "Original.hpp"
#include "editing/EditingClosestMapPoint.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "msvc6.h"
#include "objects/CursorCheck.hpp"
#include "settings/EditorSettings.hpp"
#include "startup/EditorStartupGlobals.hpp"
#include "tools/MapViewRedraw.hpp"
#include "views/MapViewGlobals.hpp"
#include "world/WorldGlobals.hpp"

namespace editor::mainwindow {

namespace {

/* ---- globals of the block without a name elsewhere ---- */

/* 0x46CE5E: a byte; while it is set, the engine is not asked to render, so the block does nothing */
uint8_t &RenderInhibitedByte() { return OriginalGlobal<uint8_t>(0x46CE5E); }

/* 0x46CE54: the editor settings object of the cursor picture (CursorCheck.cpp); null when there is none */
settings::EditorSettings *&CursorSettings() { return OriginalGlobal<settings::EditorSettings *>(0x46CE54); }

/* 0x46CE64: the window that the block saves and restores the placement of (see the file header) */
HWND &PlacementWindow() { return OriginalGlobal<HWND>(0x46CE64); }

/* 0x46C8C0: the menu item 0x9C61 ShowAnimations (see WindowProcedure.cpp) */
int32_t &ShowAnimationsFlag() { return OriginalGlobal<int32_t>(0x46C8C0); }

/* 0x46AA50: the tick count of the last animation step */
int32_t &LastAnimationTick() { return OriginalGlobal<int32_t>(0x46AA50); }

/* 0x46CDDC: set to 1 when the view has to be drawn again, cleared when the view was asked to redraw */
int32_t &ViewRedrawFlag() { return OriginalGlobal<int32_t>(0x46CDDC); }

/* 0x46CDD4: while it is set, a change of the view only invalidates the client area */
int32_t &NoRedrawFlag() { return OriginalGlobal<int32_t>(0x46CDD4); }

/* 0x46CDD8: while it is set, the view offsets are measured from the drag origin */
int32_t &ScrollFromDragOrigin() { return OriginalGlobal<int32_t>(0x46CDD8); }

/* 0x46CDA0: the drag state; the block continues a drag while it is above zero */
int32_t &DragActive() { return OriginalGlobal<int32_t>(0x46CDA0); }

/* 0x46CD90 and 0x46CD94: the screen position where the drag started (the centre of the view) */
int32_t &DragStartX() { return OriginalGlobal<int32_t>(0x46CD90); }
int32_t &DragStartY() { return OriginalGlobal<int32_t>(0x46CD94); }

/* 0x46CDA4 and 0x46CDA8: the view offset at the drag origin */
int32_t &DragOriginX() { return OriginalGlobal<int32_t>(0x46CDA4); }
int32_t &DragOriginY() { return OriginalGlobal<int32_t>(0x46CDA8); }

/* 0x46AA4C and 0x46B00C: the last drag step */
int32_t &DragDeltaX() { return OriginalGlobal<int32_t>(0x46AA4C); }
int32_t &DragDeltaY() { return OriginalGlobal<int32_t>(0x46B00C); }

/* 0x456F88 and 0x456F8C: the view offsets of the last redraw */
int32_t &LastRedrawX() { return OriginalGlobal<int32_t>(0x456F88); }
int32_t &LastRedrawY() { return OriginalGlobal<int32_t>(0x456F8C); }

/* 0x46CE5C: set to 1 when the render environment failed, cleared when the view was redrawn */
uint8_t &RenderFailedFlag() { return OriginalGlobal<uint8_t>(0x46CE5C); }

/* 0x44F0C6: a table of 56-byte records whose first word is read here (the tool command of the current record) */
uint16_t ToolTableWord(int32_t index) {
    const uintptr_t address = static_cast<uintptr_t>(static_cast<intptr_t>(0x44F0C6) + 56 * static_cast<intptr_t>(index));
    return OriginalGlobal<uint16_t>(address);
}

/* 0x445694 (0.015f) = 16106128 / 2^30: see the file header */
constexpr uint64_t kTickScaleNumerator = 16106128;
constexpr uint32_t kTickScaleShift = 30;

/* 0x40BD8C to 0x40BDA4: 0x445694 times GetTickCount, truncated by _ftol (0x44455C); the dword of eax */
int32_t ScaledTickCount() {
    const uint64_t tickCount = GetTickCount();
    return static_cast<int32_t>(static_cast<uint32_t>((tickCount * kTickScaleNumerator) >> kTickScaleShift));
}

/* 0x40BE15 to 0x40BE60: the active window is the parent, or one of the two tool windows */
bool ActiveWindowBelongsToView(HWND window) {
    const HWND parent = GetParent(window);
    const HWND active = GetActiveWindow();
    return active == parent || active == ToolSelectionWindow() || active == ToolSettingsWindow();
}

/* 0x40BF32 to 0x40BF75: the centre of the client area, in screen coordinates, becomes the drag start, and the cursor is
 * moved there */
void CentreCursorOnView(HWND window) {
    RECT clientRectangle;
    GetClientRect(window, &clientRectangle);
    POINT centre = {clientRectangle.right / 2, clientRectangle.bottom / 2};
    ClientToScreen(window, &centre);
    DragStartX() = centre.x;
    DragStartY() = centre.y;
    SetCursorPos(centre.x, centre.y);
}

/* 0x40BE9F to 0x40BEE0: one drag step from the cursor position to the drag start */
void AdvanceDrag(const POINT &cursor) {
    const int32_t deltaX = DragStartX() - cursor.x;
    const int32_t deltaY = DragStartY() - cursor.y;
    DragDeltaX() = deltaX;
    DragOriginX() += deltaX;
    DragDeltaY() = deltaY;
    DragOriginY() += deltaY;
}

/* 0x40BE62 to 0x40BE9E (showOnView) and 0x40BE82 (otherwise): the cursor picture's settings object shows its GUI surface
 * over the view, or hides it elsewhere; the picture is recreated when there is none while shown. */
void UpdateCursorSurface(HWND window, bool showOnView) {
    settings::EditorSettings *settingsObject = CursorSettings();
    if (showOnView) {
        if (settingsObject == nullptr) {
            objects::CursorCheck::RecreatePicture(window);
        } else if (settingsObject->ShowGuiSurface()) {
            ViewRedrawFlag() = 1;
        }
        return;
    }
    if (settingsObject != nullptr && settingsObject->HideGuiSurface()) {
        ViewRedrawFlag() = 1;
    }
}

} // namespace

/* 0x40BCAA (the WM_TIMER case; wParam and lParam are not read by the original). */
void HandleTimerMessage(HWND window, WPARAM wParam, LPARAM lParam) {
    (void)wParam;
    (void)lParam;

    if (RenderInhibitedByte() != 0 || views::ViewGroundCells() == nullptr) {
        return;
    }

    POINT cursor;
    GetCursorPos(&cursor);
    RECT client;
    GetClientRect(window, &client);
    /* the client rectangle as screen coordinates: top left and bottom right */
    POINT viewTopLeft = {client.left, client.top};
    POINT viewBottomRight = {client.right, client.bottom};
    ClientToScreen(window, &viewTopLeft);
    ClientToScreen(window, &viewBottomRight);

    /* 0x40BD1C to 0x40BD89: a pending redraw recreates the picture and shows the tool's check at the cell under the cursor */
    if (RedrawRequested() != 0) {
        RedrawRequested() = 0;
        objects::CursorCheck::RecreatePicture(window);
        POINT cursorInClient;
        GetCursorPos(&cursorInClient);
        ScreenToClient(window, &cursorInClient);
        /* S4R_ClosestGfxMapPoint leaves the outputs as the engine sets them (the original's stack values otherwise) */
        int32_t closestColumn = 0;
        int32_t closestRow = 0;
        editing::S4R_ClosestGfxMapPoint(cursorInClient.x, cursorInClient.y, &closestColumn, &closestRow);
        objects::CursorCheck::Show(closestColumn, closestRow, ToolTableWord(world::CurrentRecordIndexWord()));
    }

    /* 0x40BD8C to 0x40BDCB: the animation tick; a new tick when the animations are shown and the marks are not */
    const int32_t scaledTicks = ScaledTickCount();
    if (views::ViewMarksShown() == 0 && ShowAnimationsFlag() != 0 && scaledTicks != LastAnimationTick()) {
        LastAnimationTick() = scaledTicks;
        startup::GfxTickCounter() = static_cast<uint32_t>(scaledTicks);
        ViewRedrawFlag() = 1;
    }

    /* 0x40BDD5 to 0x40BE60: the cursor is over the view and no dialog, menu, size or move is in progress */
    const bool cursorOverView = WindowFromPoint(cursor) == window && cursor.x >= viewTopLeft.x &&
                                cursor.x < viewBottomRight.x && cursor.y >= viewTopLeft.y && cursor.y < viewBottomRight.y;
    const bool showOnView = cursorOverView && ActiveWindowBelongsToView(window) && DragActive() == 0 &&
                            InSizeMove() == 0 && InMenuLoop() == 0 && CommandDialogOpen() == 0;
    UpdateCursorSurface(window, showOnView);

    /* 0x40BE9F to 0x40BEE0: a drag in progress */
    if (DragActive() > 0) {
        AdvanceDrag(cursor);
    }

    /* 0x40BEE5 to 0x40BF0B: the view offset of the cursor, measured from the drag origin when the flag is set */
    int32_t offsetX = CursorColumn();
    int32_t offsetY = CursorRow();
    if (ScrollFromDragOrigin() != 0) {
        offsetX -= DragOriginX();
        offsetY -= DragOriginY();
    }

    /* 0x40BF11 to 0x40BF28: nothing changed and no redraw is pending */
    if (offsetX == LastRedrawX() && offsetY == LastRedrawY() && ViewRedrawFlag() == 0) {
        return;
    }

    /* 0x40BF2E to 0x40BF75: a drag keeps the cursor at the centre of the view */
    if (DragActive() > 0) {
        CentreCursorOnView(window);
    }

    /* 0x40BF7B to 0x40BF9A */
    LastRedrawX() = offsetX;
    LastRedrawY() = offsetY;
    ViewRedrawFlag() = 0;
    if (NoRedrawFlag() != 0) {
        Original<void(CC_CDECL *)(HWND)>(0x406950)(window); /* InvalidateClientArea (cdecl, the window) */
        return;
    }

    /* 0x40BF9A to 0x40BFFF: MapViewRedraw::Redraw (0x417BA0, the two offsets); when it fails the window is restored to
     * the minimised placement that 0x40BFBC to 0x40BFEF gives */
    if (tools::MapViewRedraw::Redraw(offsetX, offsetY)) {
        RenderFailedFlag() = 0;
    } else {
        WINDOWPLACEMENT placement = {};
        placement.length = sizeof(WINDOWPLACEMENT);
        GetWindowPlacement(PlacementWindow(), &placement);
        placement.showCmd = SW_SHOWMINIMIZED;
        SetWindowPlacement(PlacementWindow(), &placement);
    }
    Original<void(CC_CDECL *)(HWND)>(0x406950)(window); /* InvalidateClientArea (cdecl, the window) */
}

} // namespace editor::mainwindow
