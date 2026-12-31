/* ViewAndFileCommand.hpp - the command ids (LOWORD of WM_COMMAND's wParam) that the case blocks of 0x4086C0 between
 * 0x408FB0 and 0x40A2B0 handle. The names follow the labels of menu 102 and the accelerators of LngSat01.dll. */
#ifndef S4E_MAINWINDOW_VIEWANDFILECOMMAND_HPP
#define S4E_MAINWINDOW_VIEWANDFILECOMMAND_HPP

#include <stdint.h>

namespace editor::mainwindow {

enum class ViewAndFileCommand : uint32_t {
    /* tool bar buttons (guess: from the handlers; they have the handlers of the menu commands below) */
    ToolBarUndo = 0x04,
    ToolBarRedo = 0x05,
    /* the eight zoom buttons of the tool bar, one after the other */
    ToolBarZoomLevel0 = 0x06,
    ToolBarZoomLevel1 = 0x07,
    ToolBarZoomLevel2 = 0x08,
    ToolBarZoomLevel3 = 0x09,
    ToolBarZoomLevel4 = 0x0A,
    ToolBarZoomLevel5 = 0x0B,
    ToolBarZoomLevel6 = 0x0C,
    ToolBarZoomLevel7 = 0x0D,
    ToolBarShowObjects = 0x0E,

    /* sent by the editor itself after the map's path was put into 0x463A00 (guess: a dropped file) */
    OpenPendingMap = 0x69,
    /* outside this range: sent here when a map cannot be loaded (guess: a new map) */
    NewMapAfterLoadError = 0x6A,

    /* the zoom accelerators (F5 to F12) */
    ZoomLevel0 = 0xC9,
    ZoomLevel1 = 0xCA,
    ZoomLevel2 = 0xCB,
    ZoomLevel3 = 0xCC,
    ZoomLevel4 = 0xCD,
    ZoomLevel5 = 0xCE,
    ZoomLevel6 = 0xCF,
    ZoomLevel7 = 0xD0,

    About = 0x9C41,
    ShowToolSelection = 0x9C53,
    OpenMap = 0x9C55,
    /* outside this range */
    SaveMap = 0x9C56,
    Exit = 0x9C57,
    SaveMapAs = 0x9C58,
    CheckMap = 0x9C5D,
    ShowObjects = 0x9C60,
    ShowAnimations = 0x9C61,
    Undo = 0x9C64,
    Redo = 0x9C65,
    /* outside this range: only enabled or grayed here */
    VictoryConditions = 0x9C7E,
};

} // namespace editor::mainwindow

#endif
