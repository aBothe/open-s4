/* WindowMouse.cpp - the mouse messages of the window procedure 0x4086C0 (WindowProcedure.cpp; not edited for this).
 * Ported from the switch at 0x40C016 (byte table 0x40C960 indexed by message - 0x200, target table 0x40C944) and its blocks:
 *   0x200 WM_MOUSEMOVE    byte 0 -> target 0x40C56D (MouseMove)
 *   0x201 WM_LBUTTONDOWN  byte 1 -> target 0x40C15B (LeftButtonDown; the dialog branch at 0x40C2F8 is in it)
 *   0x202 WM_LBUTTONUP    byte 2 -> target 0x40C3C4 (LeftButtonUp)
 *   0x204 WM_RBUTTONDOWN  byte 3 -> target 0x40C076 (RightButtonDown)
 *   0x205 WM_RBUTTONUP    byte 4 -> target 0x40C471 (RightButtonUp)
 *   0x233 WM_DROPFILES    byte 5 -> target 0x40C034 (DropFiles)
 *   every other message of the table (0x203, 0x206 to 0x232) -> target 0x40C769: DefWindowProcA, which is the caller's job.
 * Every block that the switch reaches leaves 0 in eax (the blocks end at 0x40C765 or with xor eax, eax).
 * The original has no x87 arithmetic in these blocks. Names of globals are guesses from their use unless a header says so.
 * The stack offsets of the listing are translated to the locals of each function (the comments give the listing's
 * offsets, the argument order is that of the pushes). */
#include "placement/PlaceDirectKeys.hpp"
#include "placement/PlaceGroundFlag.hpp"
#include "placement/PlaceGround.hpp"
#include "placement/PlaceMapTool.hpp"
#include "placement/PlaceNeighbourHeight.hpp"
#include "placement/PlaceObjectEntries.hpp"
#include "placement/PlaceObjectKind.hpp"
#include "placement/PlaceOwnerMark.hpp"
#include "placement/PlaceToolListEntry.hpp"
#include "placement/PlacePickRecord.hpp"
#include "placement/PlaceRiver.hpp"
#include "placement/PlaceTailOnly.hpp"
#include "placement/PlaceWeighted.hpp"
#include "placement/PlacementSelectedTool.hpp"
#include "placement/PlacementStroke.hpp"
#include "mainwindow/WindowMouse.hpp"

#include <shellapi.h>
#include <stdint.h>
#include <windows.h>

#include "Original.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "dialogs/EditorDialogMessages.hpp"
#include "dialogs/LargeDialogProcs.hpp"
#include "editing/EditingClosestMapPoint.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ViewAndFileCommand.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "msvc6.h"
#include "objects/CursorCheck.hpp"
#include "objects/ObjectKinds.hpp"
#include "objects/ObjectRecord.hpp"
#include "objects/ObjectRecordList.hpp"
#include "settings/EditorSettings.hpp"
#include "tools/MapViewRedraw.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "world/WorldGlobals.hpp"
#include "world/WorldPendingObjects.hpp"

namespace editor::mainwindow {

namespace {

/* ---- globals of the mouse blocks (guesses from their use; the addresses say which) ---- */

/* 0x46CE5D: 1 while the right button drags the view: set by the right button down, cleared by its up (guess: right drag) */
uint8_t &RightDragActive() { return OriginalGlobal<uint8_t>(0x46CE5D); }

/* 0x46CECC: 1 while a left click cannot place: set by a left button down on a record whose key is 1, cleared by a left
 * button up (guess: placement lock) */
uint8_t &PlacementLocked() { return OriginalGlobal<uint8_t>(0x46CECC); }

/* 0x46CDA0: right button ups that the window still gets from the mouse moves (guess) */
int32_t &PendingRightButtonUps() { return OriginalGlobal<int32_t>(0x46CDA0); }

/* 0x46CDA4 (x) and 0x46CDA8 (y): the offset that a right button up takes off the view position (guess) */
int32_t &DragOffsetX() { return OriginalGlobal<int32_t>(0x46CDA4); }
int32_t &DragOffsetY() { return OriginalGlobal<int32_t>(0x46CDA8); }

/* 0x46CDD4: 1 when the control key was down at the right button down (guess) */
int32_t &ControlDownAtRightPress() { return OriginalGlobal<int32_t>(0x46CDD4); }

/* 0x46CDD8: 1 between a right button down and its up, while the cursor is centred on the window (guess) */
int32_t &CursorCentredForDrag() { return OriginalGlobal<int32_t>(0x46CDD8); }

/* 0x46CD90 (x) and 0x46CD94 (y): the screen position that the right button down moved the cursor to (guess) */
int32_t &CentredCursorX() { return OriginalGlobal<int32_t>(0x46CD90); }
int32_t &CentredCursorY() { return OriginalGlobal<int32_t>(0x46CD94); }

/* 0x46CE04 (x) and 0x46CE08 (y): the cursor position at the right button down, from GetCursorPos */
int32_t &RightPressCursorX() { return OriginalGlobal<int32_t>(0x46CE04); }
int32_t &RightPressCursorY() { return OriginalGlobal<int32_t>(0x46CE08); }

/* 0x46CB2E and 0x46CB2F: two bytes of the tool state, given to the placement function 0x4182F0 (guess) */
uint8_t &ToolStateByteA() { return OriginalGlobal<uint8_t>(0x46CB2E); }
uint8_t &ToolStateByteB() { return OriginalGlobal<uint8_t>(0x46CB2F); }

/* 0x46C8B8: a dword of the tool state, given to the placement function 0x4182F0 (guess) */
int32_t &ToolStateDword() { return OriginalGlobal<int32_t>(0x46C8B8); }

/* 0x46CE54: the cursor picture as the editor settings object (EditorSettings: surfaceFilled at +0x80040); may be null */
settings::EditorSettings *CursorSettings() { return OriginalGlobal<settings::EditorSettings *>(0x46CE54); }

/* 0x48DB00: the list of placed objects; its first field is the records (20 bytes each) */
objects::ObjectRecordList *ObjectList() { return OriginalGlobal<objects::ObjectRecordList *>(0x48DB00); }

/* the table of 56-byte records at 0x44F0C0 (world\WorldRecords): the key word at +6 is 0x44F0C6 + 56 * index, the value
 * word at 0x44F0C8 + 56 * index */
uint16_t RecordKey(int32_t index) {
    return OriginalGlobal<uint16_t>(static_cast<uintptr_t>(0x44F0C6u + 56u * static_cast<uint32_t>(index)));
}
uint16_t RecordValue(int32_t index) {
    return OriginalGlobal<uint16_t>(static_cast<uintptr_t>(0x44F0C8u + 56u * static_cast<uint32_t>(index)));
}

/* 0x485580: the random map settings object whose function 0x424B10 gives the dialog of a record (thiscall) */
constexpr uintptr_t kRandomMapSetup = 0x485580;

/* the words of a message's lParam (the listing's and 0xFFFF and shr 16) */
int32_t LowWord(LPARAM value) { return static_cast<int32_t>(static_cast<uint32_t>(value) & 0xFFFF); }
int32_t HighWord(LPARAM value) { return static_cast<int32_t>(static_cast<uint32_t>(value) >> 16); }

/* ---- imports of the exe that the DLL does not link (SHELL32 and GfxEngine.dll) ---- */

/* IGfxEngine::FixCursor(bool, bool) (stdcall: the engine first; import slot 0x4450C0) */
void FixCursor(void *engine, int32_t first, int32_t second) {
    OriginalGlobal<void(CC_STDCALL *)(void *, int32_t, int32_t)>(0x4450C0)(engine, first, second);
}

/* ---- the functions that the blocks call but that are not ported (their listings give the arguments) ---- */

/* 0x4182F0 (cdecl, nine arguments, the caller pops them; returns eax; ported for some tool keys). The arguments in the order of the
 * function, which the listing pushes in the reverse order: the map position, the record key, two tool state bytes, the
 * tool state dword, the control and shift flags of wParam, and one flag (1 for a left button down, 0 for a mouse move).
 * Guess: the placement of the current tool at a map position. */
int32_t PlaceAt(int32_t mapX, int32_t mapY, uint32_t recordKey, uint32_t stateByteB, int32_t stateDword, uint32_t stateByteA,
                uint32_t control, uint32_t flag, uint32_t shift) {
    const int32_t key = static_cast<int32_t>(recordKey);
    const int32_t brushRadius = static_cast<int32_t>(stateByteB);
    const int32_t footprintCount = static_cast<int32_t>(stateByteA);
    /* the tool keys whose paths are ported; the others still go to the original */
    switch (recordKey) {
    case 1: case 2: case 0x3E9: case 0x3EA: case 0x3EB: case 0x3EC: case 0x3EE: case 0x3EF:
        return placement::PlaceStroke(mapX, mapY, key, brushRadius, stateDword, footprintCount, static_cast<int32_t>(control),
                                      static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0xC9: case 0xCA: case 0xCB: case 0xCC: case 0xCD: case 0xCE: case 0xCF: case 0xD0: case 0xD1: case 0xD2:
    case 0xD8: case 0xDA: case 0xDB: case 0xDC: case 0xDD: case 0xDE: case 0xDF: case 0xE0: case 0xE1:
        return placement::PlaceGround(mapX, mapY, key, brushRadius, stateDword, footprintCount, static_cast<int32_t>(control),
                                      static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0xE3: case 0xE4: case 0xE5: case 0xE6: case 0xE7: case 0xE8:
        return placement::PlaceNeighbourHeight(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                               static_cast<int32_t>(control), static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0xD3: case 0xD4: case 0xD5: case 0xD6:
        return placement::PlaceRiver(mapX, mapY, key, brushRadius, stateDword, footprintCount, static_cast<int32_t>(control),
                                     static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0xF7: case 0xF8: case 0xF9: case 0xFA: case 0xFB: case 0xFC: case 0xFD: case 0xFE:
        return placement::PlaceWeighted(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                        static_cast<int32_t>(control), static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0xD9: case 0xE2: case 0xE9:
        return placement::PlaceTailOnly(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                        static_cast<int32_t>(control), static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0xF4: case 0xF5:
        return placement::PlaceGroundFlag(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                          static_cast<int32_t>(control), static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0x12C:
        return placement::PlaceOwnerMark(mapX, mapY, key, brushRadius, stateDword, footprintCount, static_cast<int32_t>(control),
                                         static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0xEA: case 0xEB: case 0xEC: case 0xEE: case 0xEF: case 0xF0: case 0xF1: case 0xF2: case 0xF3:
        return placement::PlaceObjectKind(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                          static_cast<int32_t>(control), static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0x1F5: case 0x1F6: case 0x2710: case 0x3E8: case 0x3ED:
        return placement::PlaceObjectEntries(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                             static_cast<int32_t>(control), static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0x196: case 0x1A1:
        return placement::PlaceToolListEntry(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                             static_cast<int32_t>(control), static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0x1A0:
        return placement::PlacePickRecord(mapX, mapY, key, brushRadius, stateDword, footprintCount, static_cast<int32_t>(control),
                                          static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0xD7: case 0xF6:
        return placement::PlaceDirectKeys(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                          static_cast<int32_t>(control), static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0x12D: case 0x12E: case 0x12F: case 0x130: case 0x131: case 0x132: case 0x133: case 0x134: case 0x135:
    case 0x190: case 0x191: case 0x192: case 0x193: case 0x194: case 0x195:
        return placement::PlaceMapTool(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                       static_cast<int32_t>(control), static_cast<int32_t>(flag), static_cast<int32_t>(shift));
    case 0x197: case 0x198: case 0x199: case 0x19A: case 0x19B: case 0x19C: case 0x19D: case 0x19E: case 0x19F:
    case 0x2711: case 0x2712: case 0x2713:
        return placement::PlaceSelectedTool(mapX, mapY, key, brushRadius, stateDword, footprintCount,
                                            static_cast<int32_t>(control), static_cast<int32_t>(flag),
                                            static_cast<int32_t>(shift));
    default:
        break;
    }
    return Original<int32_t(CC_CDECL *)(int32_t, int32_t, uint32_t, uint32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
        0x4182F0)(mapX, mapY, recordKey, stateByteB, stateDword, stateByteA, control, flag, shift);
}

/* 0x424B10 (thiscall on the random map settings, one argument; ret 4; returns eax): the dialog kind of a record */
uint32_t DialogKindOfRecord(uint32_t kind) {
    return Original<uint32_t(CC_THISCALL *)(void *, int32_t)>(0x424B10)(reinterpret_cast<void *>(kRandomMapSetup),
                                                                       static_cast<int32_t>(kind));
}

/* the 2-argument form of the redraw of the map view (0x417BA0; the original's third and fourth arguments are not read) */
void RedrawMapView(HWND window) {
    tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow());
    application::InvalidateClientArea(window);
}

/* the map position of a client point (0x428BF0: S4R_ClosestGfxMapPoint, cdecl, four arguments) */
void MapPositionOf(int32_t x, int32_t y, int32_t &mapX, int32_t &mapY) {
    editing::S4R_ClosestGfxMapPoint(x, y, &mapX, &mapY);
}

/* true when the cursor picture stops a left click: the picture is in use (surfaceFilled > 0), the record's value is not
 * 0xFFFD, and neither shift nor control is held. The original returns 0 at that point (0x40C15B, 0x40C65A). */
bool PictureBlocksClick(WPARAM wParam) {
    settings::EditorSettings *picture = CursorSettings();
    if (picture == nullptr || static_cast<int32_t>(picture->surfaceFilled) <= 0) {
        return false;
    }
    if (RecordValue(world::CurrentRecordIndexWord()) == 0xFFFD) {
        return false;
    }
    return (static_cast<uint32_t>(wParam) & (MK_SHIFT | MK_CONTROL)) == 0;
}

/* ---- WM_DROPFILES (0x233), block 0x40C034 ---- */
void DropFiles(HWND window, WPARAM wParam) {
    const HDROP drop = reinterpret_cast<HDROP>(wParam);
    /* DragQueryFileA(drop, 0, PendingMapPath(), MAX_PATH) and DragFinish(drop) (SHELL32 import slots 0x4452F4 and 0x4452E8) */
    OriginalGlobal<UINT(CC_STDCALL *)(HDROP, UINT, LPSTR, UINT)>(0x4452F4)(drop, 0, PendingMapPath(), 0x104);
    OriginalGlobal<void(CC_STDCALL *)(HDROP)>(0x4452E8)(drop);
    /* WM_COMMAND with OpenPendingMap and the path, sent to the window itself */
    SendMessageA(window, WM_COMMAND, static_cast<WPARAM>(ViewAndFileCommand::OpenPendingMap),
                 reinterpret_cast<LPARAM>(PendingMapPath()));
}

/* ---- WM_RBUTTONDOWN (0x204), block 0x40C076 ---- */
void RightButtonDown(HWND window, WPARAM wParam) {
    RightDragActive() = 1;
    settings::EditorSettings *picture = CursorSettings();
    if (picture != nullptr) {
        picture->HideGuiSurface();
        application::InvalidateClientArea(window);
    }

    POINT cursor;
    GetCursorPos(&cursor);
    RightPressCursorY() = cursor.y; /* 0x46CE08 */
    RightPressCursorX() = cursor.x; /* 0x46CE04 */
    if ((static_cast<uint32_t>(wParam) & MK_CONTROL) != 0) {
        ControlDownAtRightPress() = 1;
    }

    void *engine = GfxEngineObject();
    if (engine != nullptr) {
        FixCursor(engine, 1, 0);
    }
    CursorCentredForDrag() = 1;
    WindowSizeChanged() = 1;
    DragOffsetX() = 0;
    DragOffsetY() = 0;

    /* the centre of the client area, in screen coordinates; the cursor moves there */
    RECT client;
    GetClientRect(window, &client);
    POINT centre = {client.right / 2, client.bottom / 2};
    ClientToScreen(window, &centre);
    CentredCursorX() = centre.x;
    CentredCursorY() = centre.y;
    SetCursorPos(centre.x, centre.y);
    PendingRightButtonUps() += 1;
}

/* ---- WM_MOUSEMOVE (0x200), block 0x40C56D ---- */
void MouseMove(HWND window, WPARAM wParam, LPARAM lParam) {
    /* a right button up that is still owed is sent when the right button is no longer held */
    if (PendingRightButtonUps() > 0 && (static_cast<uint32_t>(wParam) & MK_RBUTTON) == 0) {
        PendingRightButtonUps() = 0;
        SendMessageA(window, WM_RBUTTONUP, 0, lParam);
    }

    const int32_t x = LowWord(lParam);
    const int32_t y = HighWord(lParam);
    MouseClientX() = x;
    MouseClientY() = y;

    settings::EditorSettings *picture = CursorSettings();
    if (picture != nullptr) {
        picture->FitGuiSurfaceToOutput(x, y, (static_cast<uint32_t>(wParam) & MK_LBUTTON) != 0);
    }

    /* no button down: a redraw of the cursor picture when the view asks for one (the message queue has to be empty) */
    if ((static_cast<uint32_t>(wParam) & (MK_LBUTTON | MK_RBUTTON)) == 0) {
        MSG message;
        if (PeekMessageA(&message, window, 0, 0, 0) == 0 && RedrawRequested() != 0) {
            RedrawRequested() = 0;
            objects::CursorCheck::RecreatePicture(window);
        }
    }

    /* the left button is down and no drag of the right button or placement lock is active: place the tool */
    if ((static_cast<uint32_t>(wParam) & MK_LBUTTON) != 0 && RightDragActive() == 0 && PlacementLocked() == 0) {
        int32_t mapX = 0;
        int32_t mapY = 0;
        MapPositionOf(x, y, mapX, mapY);
        if (PictureBlocksClick(wParam)) {
            return;
        }
        const int32_t selected = world::CurrentRecordIndexWord();
        PlaceAt(mapX, mapY, RecordKey(selected), ToolStateByteB(), ToolStateDword(), ToolStateByteA(),
                static_cast<uint32_t>(wParam) & MK_CONTROL, 0, static_cast<uint32_t>(wParam) & MK_SHIFT);
        WindowSizeChanged() = 1;
        dialogs::ConfirmationEnabled() = 1;
        return;
    }

    /* the right button is down: nothing else happens (0x40C765) */
    if ((static_cast<uint32_t>(wParam) & MK_RBUTTON) != 0) {
        return;
    }

    /* the status bar shows the map position of the cursor, and the cell under the cursor is checked */
    int32_t mapX = 0;
    int32_t mapY = 0;
    MapPositionOf(x, y, mapX, mapY);
    dialogs::UpdateStatusBarParts(StatusBarWindow(), -1, mapX, mapY, nullptr);
    if (objects::CursorCheck::Show(mapX, mapY, RecordKey(world::CurrentRecordIndexWord())) != 0) {
        WindowSizeChanged() = 1;
    }
}

/* ---- WM_LBUTTONDOWN (0x201), block 0x40C15B (and its dialog branch at 0x40C2F8) ---- */

/* the dialog of a record whose kind is 46 to 48 (0x40C2F8): a dialog that the record's dialog kind selects */
void OpenRecordDialog(HWND window, int32_t recordIndex, const objects::ObjectRecord &record) {
    uint32_t dialogKind = DialogKindOfRecord(record.kind);
    if (dialogKind == 0xFF) {
        dialogKind = 0;
    }
    /* 1: dialog 0xED, 2: dialog 0xEE, 4: dialog 0x10C, every other value: dialog 0x90 */
    uint32_t dialogTemplate = 0x90;
    if (dialogKind == 1) {
        dialogTemplate = 0xED;
    } else if (dialogKind == 2) {
        dialogTemplate = 0xEE;
    } else if (dialogKind == 4) {
        dialogTemplate = 0x10C;
    }
    /* DialogBoxParamA(language module, template, window, the garrison dialog procedure, the record index) */
    DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(dialogTemplate), window, dialogs::GarrisonDialogProc,
                    static_cast<LPARAM>(recordIndex));
    CommandDialogOpen() = 0;
}

void LeftButtonDown(HWND window, WPARAM wParam) {
    if (RightDragActive() != 0 || PlacementLocked() != 0) {
        return;
    }

    POINT cursor;
    GetCursorPos(&cursor);
    ScreenToClient(window, &cursor);
    int32_t mapX = 0;
    int32_t mapY = 0;
    MapPositionOf(cursor.x, cursor.y, mapX, mapY);
    if (PictureBlocksClick(wParam)) {
        return;
    }

    const int32_t selected = world::CurrentRecordIndexWord();
    const int32_t result = PlaceAt(mapX, mapY, RecordKey(selected), ToolStateByteB(), ToolStateDword(), ToolStateByteA(),
                                   static_cast<uint32_t>(wParam) & MK_CONTROL, 1, static_cast<uint32_t>(wParam) & MK_SHIFT);
    if (RecordKey(world::CurrentRecordIndexWord()) == 1) {
        PlacementLocked() = 1;
    }
    dialogs::ConfirmationEnabled() = 1;
    RedrawMapView(window);
    if (result < 0) {
        return;
    }

    /* the record at the index that the placement returned: a message box for kinds outside 46 to 48, else its dialog */
    CommandDialogOpen() = 1;
    const objects::ObjectRecord &record = ObjectList()->records[result];
    if (!objects::S4R_ObjectKinds_IsKindFrom46To48(record.variant)) {
        LoadTextBuffers(0x168, 0x189, 0);
        MessageBoxA(window, MessageTextBuffer(), MessageCaptionBuffer(), 0x40);
        CommandDialogOpen() = 0;
        return;
    }
    OpenRecordDialog(window, result, record);
}

/* ---- WM_LBUTTONUP (0x202), block 0x40C3C4 ---- */
void LeftButtonUp(HWND window, WPARAM wParam, LPARAM lParam) {
    int32_t mapX = 0;
    int32_t mapY = 0;
    MapPositionOf(LowWord(lParam), HighWord(lParam), mapX, mapY);
    PlacementLocked() = 0;

    void *engine = GfxEngineObject();
    if (engine != nullptr) {
        ForceMiniMapRefresh(engine);
    }
    if ((static_cast<uint32_t>(wParam) & MK_RBUTTON) == 0) {
        objects::CursorCheck::Show(mapX, mapY, RecordKey(world::CurrentRecordIndexWord()));
        RedrawMapView(window);
    }
    world::S4R_ReleasePendingObjects();
}

/* ---- WM_RBUTTONUP (0x205), block 0x40C471 ---- */
void RightButtonUp(HWND window, LPARAM lParam) {
    /* the view moves by the drag offset, which is then cleared */
    CursorRow() = CursorRow() - DragOffsetY();
    CursorColumn() = CursorColumn() - DragOffsetX();
    RightDragActive() = 0;
    DragOffsetX() = 0;
    DragOffsetY() = 0;

    int32_t mapX = 0;
    int32_t mapY = 0;
    MapPositionOf(LowWord(lParam), HighWord(lParam), mapX, mapY);
    /* the status bar text is the buffer at 0x463788 (CurrentNameText) */
    dialogs::UpdateStatusBarParts(StatusBarWindow(), -1, mapX, mapY, CurrentNameText());
    SetCursorPos(RightPressCursorX(), RightPressCursorY());

    PendingRightButtonUps() = 0;
    ControlDownAtRightPress() = 0;
    CursorCentredForDrag() = 0;
    void *engine = GfxEngineObject();
    if (engine != nullptr) {
        FixCursor(engine, 0, 0);
    }
    settings::EditorSettings *picture = CursorSettings();
    if (picture != nullptr) {
        picture->ShowGuiSurface();
    }
    RedrawMapView(window);
}

} // namespace

bool HandleMouseMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam, LRESULT &result) {
    switch (message) {
    case WM_MOUSEMOVE:
        MouseMove(window, wParam, lParam);
        break;
    case WM_LBUTTONDOWN:
        LeftButtonDown(window, wParam);
        break;
    case WM_LBUTTONUP:
        LeftButtonUp(window, wParam, lParam);
        break;
    case WM_RBUTTONDOWN:
        RightButtonDown(window, wParam);
        break;
    case WM_RBUTTONUP:
        RightButtonUp(window, lParam);
        break;
    case WM_DROPFILES:
        DropFiles(window, wParam);
        break;
    default:
        return false;
    }
    result = 0;
    return true;
}

} // namespace editor::mainwindow
