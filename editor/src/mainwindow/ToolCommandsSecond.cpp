/* ToolCommandsSecond.cpp - the WM_COMMAND cases 0x9C9C, 0x9C9D and 0x9C9E of 0x4086C0 (see ToolCommandsSecond.hpp): the
 * blocks 0x40AB4F, 0x40AD44 and 0x40AF05 of 0040a2b0.asm. The three share their tail (ApplyRenderMode, from 0x405540 on) and
 * their failure menu. */
#include "mainwindow/ToolCommandsSecond.hpp"

#include "Original.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "gfx/GfxRenderGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "objects/CursorCheck.hpp"
#include "tools/MapViewRedraw.hpp"

namespace editor::mainwindow {

namespace {

/* 0x46C910: the render mode chosen by the menu items 0x9C9C (1), 0x9C9D (2) and 0x9C9E (3); 0 when none (guess) */
int32_t &ChosenRenderMode()
{
    return OriginalGlobal<int32_t>(0x46C910);
}

/* 0x46CE70: a mode item is taken only when this is at least its mode number (guess: how many render modes the engine offers) */
int32_t &OfferedRenderModes()
{
    return OriginalGlobal<int32_t>(0x46CE70);
}

/* the menu item of the check mark; MF_CHECKED is 8 and MF_UNCHECKED 0 (as in ToolCommands.cpp) */
void SetMenuCheck(HWND window, uint32_t menuItem, bool checked)
{
    CheckMenuItem(GetMenu(GetParent(window)), menuItem, checked ? MF_CHECKED : MF_UNCHECKED);
}

/* EnableMenuItem with MF_GRAYED (1) or MF_ENABLED (0), as the original pushes them */
void SetMenuGrayed(HWND window, uint32_t menuItem, bool grayed)
{
    EnableMenuItem(GetMenu(GetParent(window)), menuItem, grayed ? MF_GRAYED : MF_ENABLED);
}

/* the failure menu of all three cases: no check mark on the three items, 0x9C9D and 0x9C9E grayed */
void ShowRenderModeFailure(HWND window)
{
    SetMenuCheck(window, 0x9C9C, false);
    SetMenuCheck(window, 0x9C9D, false);
    SetMenuCheck(window, 0x9C9E, false);
    SetMenuGrayed(window, 0x9C9E, true);
    SetMenuGrayed(window, 0x9C9D, true);
}

/* the end that the three cases share (in each block of the listing, from the call of 0x405540 on): the edition letter of the
 * mode (0x405540; the original keeps its result only in a stack byte that is never read, so it is not kept here), then the
 * engine's render environment. When the engine refuses it, the mode is reset to 0, the engine is asked again and the menu
 * shows the failure state. Then the visibility of the GUI surface, the GfxManager is recreated (the original reads the
 * stack byte [esp + 0x13] that decides this; the value is not set on these paths, so it is always taken here, as decided),
 * the cursor picture is recreated and the map view is redrawn. */
void ApplyRenderMode(HWND window, int32_t mode)
{
    application::SetEditionLetter(mode);
    /* not in the original: the stored configuration has the view's screen position of the last resize; a move of the
     * window updates only the engine. Without this the picture is shown shifted after a move, until the next one. */
    POINT origin = {0, 0};
    if (ClientToScreen(static_cast<HWND>(gfx::RenderWindowHandle()), &origin)) {
        gfx::RenderConfiguration().screenOriginX = static_cast<int32_t>(origin.x);
        gfx::RenderConfiguration().screenOriginY = static_cast<int32_t>(origin.y);
    }
    if (!gfx::RebuildRenderEnvironment()(gfx::GfxEngineObject(), gfx::RenderConfiguration())) {
        ChosenRenderMode() = 0;
        application::SetEditionLetter(0);
        gfx::RebuildRenderEnvironment()(gfx::GfxEngineObject(), gfx::RenderConfiguration());
        ShowRenderModeFailure(window);
    }
    gfx::SetVisibilityOfGuiSurface()(gfx::GfxEngineObject(), 0, true);
    /* the original calls 0x4055A0 only when [esp + 0x13] is nonzero; that byte is not set on these paths, so the call is
     * made here every time (decided with the coordinator). The result is not read by the original either. */
    RecreateGfxManager();
    objects::CursorCheck::RecreatePicture(window);
    tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow());
}

/* 0x40AB4F, command 0x9C9C. Mode 1 is taken when the mode is 0 and at least 1 is offered; otherwise the mode becomes 0. */
void SelectRenderModeFirst(HWND window)
{
    if (ChosenRenderMode() < 1 && OfferedRenderModes() >= 1) {
        ChosenRenderMode() = 1;
        SetMenuCheck(window, 0x9C9C, true);
        SetMenuCheck(window, 0x9C9D, false);
        SetMenuCheck(window, 0x9C9E, false);
        SetMenuGrayed(window, 0x9C9D, false);
        SetMenuGrayed(window, 0x9C9E, true);
    } else {
        ChosenRenderMode() = 0;
        SetMenuCheck(window, 0x9C9C, false);
        SetMenuCheck(window, 0x9C9D, false);
        SetMenuCheck(window, 0x9C9E, false);
        SetMenuGrayed(window, 0x9C9D, true);
        SetMenuGrayed(window, 0x9C9E, true);
    }
    ApplyRenderMode(window, ChosenRenderMode());
}

/* 0x40AD44, command 0x9C9D. Mode 2 is taken when the mode is below 2 and at least 2 is offered; otherwise the mode becomes 1
 * (as the listing has it: mov [0x46C910], 1). The check of 0x9C9C is not touched on either path. */
void SelectRenderModeSecond(HWND window)
{
    if (ChosenRenderMode() < 2 && OfferedRenderModes() >= 2) {
        ChosenRenderMode() = 2;
        SetMenuCheck(window, 0x9C9D, true);
        SetMenuCheck(window, 0x9C9E, false);
        SetMenuGrayed(window, 0x9C9E, false);
    } else {
        SetMenuCheck(window, 0x9C9D, false);
        ChosenRenderMode() = 1;
        SetMenuCheck(window, 0x9C9E, false);
        SetMenuGrayed(window, 0x9C9E, true);
    }
    ApplyRenderMode(window, ChosenRenderMode());
}

/* 0x40AF05, command 0x9C9E. Mode 3 is taken when the mode is below 3 and at least 3 is offered; otherwise the mode becomes 2.
 * Only the check of 0x9C9E changes here (the listing: no grayed state). */
void SelectRenderModeThird(HWND window)
{
    if (ChosenRenderMode() < 3 && OfferedRenderModes() >= 3) {
        ChosenRenderMode() = 3;
        SetMenuCheck(window, 0x9C9E, true);
    } else {
        ChosenRenderMode() = 2;
        SetMenuCheck(window, 0x9C9E, false);
    }
    ApplyRenderMode(window, ChosenRenderMode());
}

} // namespace

bool HandleToolCommandSecond(HWND window, uint32_t command, LPARAM lParam)
{
    (void)lParam; /* none of the ported cases reads it */
    switch (command) {
    case 0x9C9C: /* 0x40AB4F */
        SelectRenderModeFirst(window);
        return true;
    case 0x9C9D: /* 0x40AD44 */
        SelectRenderModeSecond(window);
        return true;
    case 0x9C9E: /* 0x40AF05 */
        SelectRenderModeThird(window);
        return true;
    default:
        return false;
    }
}

} // namespace editor::mainwindow
