/* MapSaveFlow.hpp - the save of the map from the save and save-as commands (0x4107E0): the file is written with the
 * extension .edm and the title of the window is set; with a map check, the check's report or an error is shown, and a
 * second copy of the map goes to the user's map directory of the registry. Static: no object. */
#ifndef S4E_WORLD_MAPSAVEFLOW_HPP
#define S4E_WORLD_MAPSAVEFLOW_HPP

#include <stdint.h>
#include <windows.h>

#include "msvc6.h"

namespace editor {
namespace world {

class MapSaveFlow {
public:
    /* 0x4107E0 (cdecl, four arguments: the path, the window, whether to run the map check (runMapCheck), whether to keep
     * the path and the title (keepPathAndTitle); ret; returns the result of the last MapFile::Save, 0 on failure).
     * Without keepPathAndTitle the path is rewritten with drive, directory and file name and the extension .edm, and it is
     * copied into the user settings' map file name; the window title is set after the save. The path buffer must be
     * writable. */
    static int32_t CC_CDECL Save(char *path, HWND window, int32_t runMapCheck, int32_t keepPathAndTitle);
};

} // namespace world
} // namespace editor

#endif
