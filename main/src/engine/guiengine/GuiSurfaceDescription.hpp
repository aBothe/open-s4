/* GuiSurfaceDescription.hpp - the 0x14-byte description that OpenDialog fills for CreateGuiSurface (GuiEngine2 listing). */
#ifndef S4R_GUI_GUISURFACEDESCRIPTION_HPP
#define S4R_GUI_GUISURFACEDESCRIPTION_HPP

#include <stdint.h>

namespace engine::guiengine {

struct GuiSurfaceDescription {
    int32_t left;      /* +0x00: dialog x (guess: left edge) */
    int32_t top;       /* +0x04: dialog y (guess: top edge) */
    int32_t right;     /* +0x08: x + w */
    int32_t bottom;    /* +0x0C: y + h */
    uint8_t flag10;    /* +0x10: set to 1 by OpenDialog (meaning not known); the other three bytes are zeroed here */
    uint8_t pad[3];
};

} /* namespace engine::guiengine */

static_assert(sizeof(engine::guiengine::GuiSurfaceDescription) == 0x14, "GuiSurfaceDescription is 0x14 bytes");

#endif
