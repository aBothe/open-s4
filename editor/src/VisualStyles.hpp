/* VisualStyles.hpp - the modern look of the common controls (not in the original, which uses version 5). */
#pragma once

namespace editor {

/* Activates the DLL's common controls 6 manifest on the calling thread for the rest of the process. Call it once, on the
 * user interface thread, before any window class is registered or window created. */
void EnableVisualStyles();

} // namespace editor
