/*
 * Step.hpp - where the loop of DrawObjects goes on after a piece.
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_STEP_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_STEP_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::drawobjects {

enum class Step {
    Objects,   /* the cell's object layers: 0x18C12481 */
    CellDone,  /* the cell's delayed draw: 0x18C12D92 */
    NextCell,  /* the column advance: 0x18C12DEB */
    Cells,     /* RowHead: enter the cell loop at 0x18C11F78 */
    RowExtras, /* the row's extra list: 0x18C12E15 */
    NextRow    /* the row advance: 0x18C12F75 */
};

} /* namespace engine::gfxengine::drawobjects */

#endif
