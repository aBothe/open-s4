/*
 * Status.hpp - the result of a piece that can end DrawObjects.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace engine::gfxengine::drawobjects {

enum class Status {
    Continue, /* go on with the next piece */
    Done,     /* return true (0x18C11C3F) */
    Failed    /* return false (the error rets) */
};

} /* namespace engine::gfxengine::drawobjects */
