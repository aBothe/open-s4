/*
 * BinkHandle.hpp - the movie handle that binkw32.dll returns from BinkOpen (VideoEngine.dll). Only the first four DWORDs are read:
 * width and height (the size checks of VideoPlayer::Open and the getters), the frame count and the number of the current frame
 * (VideoPlayer::RenderToSurface). The names of the last two are deduced from the listing; the layout is the one of Bink's BINK struct.
 */
#ifndef S4R_VIDEOENGINE_BINKHANDLE_HPP
#define S4R_VIDEOENGINE_BINKHANDLE_HPP

#include <stddef.h>

namespace engine {
namespace videoengine {

struct BinkHandle {
    unsigned width;    /* +0x00: the width of the movie */
    unsigned height;   /* +0x04: the height of the movie */
    unsigned frames;   /* +0x08: the number of frames */
    unsigned frameNum; /* +0x0C: the frame that is decoded next (RenderToSurface stops when it equals frames) */
};

static_assert(offsetof(BinkHandle, width) == 0x00, "BinkHandle::width");
static_assert(offsetof(BinkHandle, height) == 0x04, "BinkHandle::height");
static_assert(offsetof(BinkHandle, frames) == 0x08, "BinkHandle::frames");
static_assert(offsetof(BinkHandle, frameNum) == 0x0C, "BinkHandle::frameNum");

} /* namespace videoengine */
} /* namespace engine */

#endif
