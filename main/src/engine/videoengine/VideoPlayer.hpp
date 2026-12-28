/*
 * VideoPlayer.hpp - engine::videoengine::VideoPlayer, the 8-byte object VideoEngine.dll allocates for the open movie (operator new(8)).
 * The engine keeps it in the global at 0x19403010 (RebuiltVideoEngine::Current). Layout from the listing:
 *   +0x00 the BinkHandle of the open movie, null when none is open
 *   +0x04 the surface format that RenderToSurface passes to BinkCopyToBuffer; -1 until Set_555/Set_565 is called
 */
#ifndef S4R_VIDEOENGINE_VIDEOPLAYER_HPP
#define S4R_VIDEOENGINE_VIDEOPLAYER_HPP

#include "msvc6.h"
#include "engine/videoengine/BinkHandle.hpp"

namespace engine {
namespace videoengine {

class VideoPlayer {
public:
    /* the values Set_555_GfxMode and Set_565_GfxMode store in +0x04 (the Bink surface formats the listing uses) */
    static const int kSurfaceFormat555 = 9;   /* 0x194010E0 */
    static const int kSurfaceFormat565 = 0xA; /* 0x194010E8 */

    BinkHandle *bink;          /* +0x00 */
    int         surfaceFormat; /* +0x04 */

    /* 0x19401024 (the body of StartVideo): BinkOpen(file, 0), stored even when it fails; then true only when the movie is no
       larger than width x height (unsigned compares) */
    bool Open(const char *file, unsigned width, unsigned height);
    /* 0x1940100F: BinkClose and clear the handle; nothing when no movie is open */
    void Close();
    /* 0x194010F0 (IsReadyForNextFrame): BinkWait(bink) == 0 */
    bool IsReady() const;
    /* 0x1940106A (thiscall, ret 0): the height of the open movie, bink->height (no null check, as the original) */
    unsigned MovieHeight() const;
    /* 0x19401070 (thiscall, ret 0): the width of the open movie, bink->width (no null check, as the original) */
    unsigned MovieWidth() const;
    /* 0x19401088 (the body of RenderToSurface): false without a movie or a format below zero; true while BinkWait reports a frame
       in progress; otherwise DoFrame, CopyToBuffer into surface with the pitch, then NextFrame unless frameNum == frames */
    bool RenderToSurface(uint16_t *surface, unsigned pitch);
    /* 0x194010E0 / 0x194010E8: store the format */
    void SetSurfaceFormat(int format);
    /* 0x19401000 (thiscall, ecx = the new block, eax = the block): no movie (+0 = 0), format -1 (+4); returns this */
    VideoPlayer *Construct();
};

static_assert(offsetof(VideoPlayer, bink) == 0x00, "VideoPlayer::bink");
static_assert(offsetof(VideoPlayer, surfaceFormat) == 0x04, "VideoPlayer::surfaceFormat");
static_assert(sizeof(VideoPlayer) == 8, "VideoPlayer is 8 bytes (operator new(8))");

/* the hook thunks of MovieHeight and MovieWidth: thiscall (the player in ecx), ret 0, the value in eax */
unsigned CC_THISCALL S4R_VideoPlayer_MovieHeight(VideoPlayer *self);
unsigned CC_THISCALL S4R_VideoPlayer_MovieWidth(VideoPlayer *self);

} /* namespace videoengine */
} /* namespace engine */

#endif
