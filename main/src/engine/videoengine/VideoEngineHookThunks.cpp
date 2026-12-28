/*
 * VideoEngineHookThunks.cpp - definitions of the hook thunks declared in VideoEngineHookThunks.hpp. Each one calls the member that
 * holds the port of the listing.
 */
#include "engine/videoengine/VideoEngineHookThunks.hpp"

using engine::videoengine::RebuiltVideoEngine;
using engine::videoengine::VideoPlayer;

/* 0x19401000 */
VideoPlayer *CC_THISCALL S4R_VideoPlayer_Construct(VideoPlayer *self) { return self->Construct(); }

/* 0x1940100F */
void CC_THISCALL S4R_VideoPlayer_Close(VideoPlayer *self) { self->Close(); }

/* 0x19401024 */
bool CC_THISCALL S4R_VideoPlayer_Open(VideoPlayer *self, const char *file, unsigned width, unsigned height)
{
    return self->Open(file, width, height);
}

/* 0x19401088 */
bool CC_THISCALL S4R_VideoPlayer_RenderToSurface(VideoPlayer *self, uint16_t *surface, unsigned pitch)
{
    return self->RenderToSurface(surface, pitch);
}

/* 0x194010F0 */
bool CC_THISCALL S4R_VideoPlayer_IsReady(VideoPlayer *self) { return self->IsReady(); }

/* 0x19401075 */
void CC_STDCALL S4R_RebuiltVideoEngine_SetSoundDriver(unsigned driver) { RebuiltVideoEngine::SetSoundDriver(driver); }
