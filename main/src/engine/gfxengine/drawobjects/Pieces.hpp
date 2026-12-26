/*
 * Pieces.hpp - the pieces of DrawObjects (0x18C11BB0), one .cpp each; DrawObjects.cpp has the loops.
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_PIECES_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_PIECES_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/drawobjects/Frame.hpp"
#include "engine/gfxengine/drawobjects/Status.hpp"
#include "engine/gfxengine/drawobjects/Step.hpp"

namespace engine::gfxengine::drawobjects {

struct Pieces {
    static Status Setup(Frame &f);                    /* Setup.cpp: 0x18C11BB0..0x18C11EA2 */
    static Step RowHead(Frame &f);                    /* Ground.cpp: 0x18C11EA3..0x18C11F77; Cells, RowExtras or NextRow */
    static Step Ground(Frame &f);                     /* Ground.cpp: 0x18C11F78..0x18C12480; Objects or NextCell (or the
                                                         other exits the listing has) */
    static void CellObjects(Frame &f);                /* CellObjects.cpp: 0x18C12481..0x18C12D91 */
    static void Lists(Frame &f);                      /* Lists.cpp: 0x18C13011..0x18C13FF4 */
    static bool Fill(Frame &f);                       /* Fill.cpp: 0x18C13FF5..0x18C15753; true: run the final row loop */
    static Status Finish(Frame &f, uint8_t cameraView, bool finalRows); /* Finish.cpp: 0x18C15754..0x18C15B30 */
    /* Finish.cpp: the outline of the selection rectangle on the final render surface (0x18C158C6..0x18C15A63) */
    static void DrawSelectionOutline();
};

} /* namespace engine::gfxengine::drawobjects */

#endif
