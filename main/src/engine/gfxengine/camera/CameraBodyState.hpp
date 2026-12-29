/*
 * CameraBodyState.hpp - the state of the camera window draw body (CameraBody_BeginColumn.cpp) between its blocks.
 * S[N / 4] is [esp+N] of the body after its prologue (N < 0x110); the registers keep the original's values; cl, al and
 * dl are the row, column and second flags of the tile tests; result is the return value of the draw function.
 */
#ifndef S4R_ENGINE_GFXENGINE_CAMERA_BODYSTATE_HPP
#define S4R_ENGINE_GFXENGINE_CAMERA_BODYSTATE_HPP

#include <stdint.h>
#include "engine/gfxengine/landscape/ViewFrame.hpp"

namespace engine::gfxengine::camera {

struct CameraBodyState {
    /* the stack offsets (bytes) of the slots that are filled before the body starts; the body indexes S by offset */
    enum Slot : uint32_t {
        kRowOffsetY = 0x38,   /* ViewFrame::offsetY, then the running y offset */
        kRowStart = 0x74,     /* ViewFrame::rowStart */
        kDstRect = 0x50,      /* ViewFrame::dst, four dwords */
        kOffsetX = 0x98,      /* ViewFrame::offsetX */
        kSrcRect = 0xA8,      /* ViewFrame::src, four dwords */
        kViewWidth = 0xC0,    /* ViewFrame::width */
        kRowsEnd = 0xC8,      /* ViewFrame::rowsEnd */
        kColStart = 0xD4,     /* ViewFrame::colStart */
        kScaleX = 0xE4,       /* ViewFrame::scaleX */
        kCells = 0xF4,        /* the cell array of the map layer */
        kArg1 = 0x104,        /* scrollX of the draw ([P+0x104]; the listing reads it at 0x18C2C93D and 0x18C2C977) */
        kArg2 = 0x108,
        kFlag2F = 0x2F        /* a byte: ViewFrame::flag2f */
    };

    uint32_t S[0x110 / 4];
    int32_t eax, ebx, ecx, edx, ebp, edi, esi;
    uint8_t cl, al, dl;
    bool result;

    /* clears the state and stores the arguments of the draw and the results of the view setup in their slots */
    void Load(const landscape::ViewFrame &f, uint32_t scrollX, uint32_t scrollY, uint32_t cells)
    {
        *this = CameraBodyState{};
        At(kArg1) = scrollX;
        At(kArg2) = scrollY;
        At(kCells) = cells;
        At(kScaleX) = static_cast<uint32_t>(f.scaleX);
        At(kOffsetX) = static_cast<uint32_t>(f.offsetX);
        At(kRowOffsetY) = static_cast<uint32_t>(f.offsetY);
        At(kViewWidth) = static_cast<uint32_t>(f.width);
        At(kRowsEnd) = static_cast<uint32_t>(f.rowsEnd);
        At(kColStart) = static_cast<uint32_t>(f.colStart);
        At(kRowStart) = static_cast<uint32_t>(f.rowStart);
        for (unsigned i = 0; i < 4; i++) {
            At(kDstRect + 4 * i) = static_cast<uint32_t>(f.dst[i]);
            At(kSrcRect + 4 * i) = static_cast<uint32_t>(f.src[i]);
        }
        reinterpret_cast<uint8_t *>(S)[kFlag2F] = f.flag2f;
    }

    uint32_t &At(uint32_t offset) { return S[offset / 4]; }
};

} // namespace engine::gfxengine::camera

#endif
