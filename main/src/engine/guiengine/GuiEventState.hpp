/* GuiEventState.hpp - see GuiEventProc.hpp (GuiEngine2 event procedure 0x18804B60). */
#ifndef S4R_GUI_GUIEVENTSTATE_HPP
#define S4R_GUI_GUIEVENTSTATE_HPP

#include <stdint.h>

namespace engine::guiengine {

/* the two locals of the original that the cases share with the end of the procedure */
struct GuiEventState {
    uint8_t handled;    /* [esp+0x12] of the original: the return value, 0 at the start */
    uint8_t redraw;     /* [esp+0x30]: non-zero makes the end set RedrawFlag() and render all dialogs (0x18803C70(-1)) */
};

} /* namespace engine::guiengine */

#endif
