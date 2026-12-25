/* GuiEventStruct.hpp - see GuiEventProc.hpp (GuiEngine2 event procedure 0x18804B60). */
#ifndef S4R_GUI_GUIEVENTSTRUCT_HPP
#define S4R_GUI_GUIEVENTSTRUCT_HPP

#include <stdint.h>

namespace engine::guiengine {

/* the event the engine passes in (SEventStruct of the DLL): the part of CEvn_Event from its type on */
struct GuiEventStruct {
    uint32_t type;      /* +0x00: an engine::EvnEventType id */
    uint32_t wParam;    /* +0x04 */
    uint32_t lParam;    /* +0x08 */
    uint32_t tick;      /* +0x0C: the tick counter when the event was made */
    uint32_t handled;   /* +0x10: the handled byte and padding of CEvn_Event */
};

} /* namespace engine::guiengine */

#endif
