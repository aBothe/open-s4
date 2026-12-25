/*
 * Status.hpp - the result of a piece that can end DrawObjects.
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_STATUS_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_STATUS_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::drawobjects {

enum class Status {
    Continue, /* go on with the next piece */
    Done,     /* return true (0x18C11C3F) */
    Failed    /* return false (the error rets) */
};

} /* namespace engine::gfxengine::drawobjects */

#endif
