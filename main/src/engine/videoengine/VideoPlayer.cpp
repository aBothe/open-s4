/*
 * VideoPlayer.cpp - the movie part of VideoEngine.dll (engine::videoengine::VideoPlayer). Port of the listing at 0x19401024,
 * 0x1940100F, 0x194010F0, 0x19401088, 0x194010E0 and 0x194010E8.
 */
#include "engine/videoengine/VideoPlayer.hpp"
#include "engine/videoengine/VideoEngineImports.hpp"

namespace engine {
namespace videoengine {

bool VideoPlayer::Open(const char *file, unsigned width, unsigned height)
{
    bink = VideoEngineImports::BinkOpen(file, 0);
    if (bink == nullptr)
        return false;
    if (bink->width > width)
        return false;
    if (bink->height > height)
        return false;
    return true;
}

void VideoPlayer::Close()
{
    if (bink != nullptr) {
        VideoEngineImports::BinkClose(bink);
        bink = nullptr;
    }
}

bool VideoPlayer::IsReady() const { return VideoEngineImports::BinkWait(bink) == 0; }

/* 0x1940106A (thiscall, ret 0; returns eax): bink->height, read without a null check as the original does */
unsigned VideoPlayer::MovieHeight() const { return bink->height; }

/* 0x19401070 (thiscall, ret 0; returns eax): bink->width, read without a null check as the original does */
unsigned VideoPlayer::MovieWidth() const { return bink->width; }

unsigned CC_THISCALL S4R_VideoPlayer_MovieHeight(VideoPlayer *self)
{
    unsigned height = self->MovieHeight();
    S4R_NO_TAIL_JUMP();
    return height;
}

unsigned CC_THISCALL S4R_VideoPlayer_MovieWidth(VideoPlayer *self)
{
    unsigned width = self->MovieWidth();
    S4R_NO_TAIL_JUMP();
    return width;
}

bool VideoPlayer::RenderToSurface(uint16_t *surface, unsigned pitch)
{
    if (bink == nullptr)
        return false;
    if (surfaceFormat < 0)
        return false;
    if (VideoEngineImports::BinkWait(bink) != 0)
        return true;
    VideoEngineImports::BinkDoFrame(bink);
    VideoEngineImports::BinkCopyToBuffer(bink, surface, (int)pitch, bink->height, 0, 0, (unsigned)surfaceFormat);
    if (bink->frameNum == bink->frames)
        return false;
    VideoEngineImports::BinkNextFrame(bink);
    return true;
}

void VideoPlayer::SetSurfaceFormat(int format) { surfaceFormat = format; }

/* 0x19401000 (thiscall, ecx = the block): mov eax, ecx; [eax] = 0; [eax+4] = -1; ret. Returns the block. */
VideoPlayer *VideoPlayer::Construct()
{
    bink = nullptr;
    surfaceFormat = -1;
    return this;
}

} /* namespace videoengine */
} /* namespace engine */
