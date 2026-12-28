/*
 * VideoEngineHookThunks.hpp - hook entry points of VideoEngine.dll for the functions that are not in VideoEngineHooks.cpp: the
 * VideoPlayer members (constructor, Close, Open, RenderToSurface, IsReady) and the sound driver setter of RebuiltVideoEngine. Each
 * keeps the calling convention and the ret N of its original entry (definitions in VideoEngineHookThunks.cpp).
 */
#ifndef S4R_VIDEOENGINE_VIDEOENGINEHOOKTHUNKS_HPP
#define S4R_VIDEOENGINE_VIDEOENGINEHOOKTHUNKS_HPP

#include "msvc6.h"
#include "engine/videoengine/RebuiltVideoEngine.hpp"
#include "engine/videoengine/VideoPlayer.hpp"

/* 0x19401000 (thiscall, ecx = the block, ret 0; returns the block in eax): VideoPlayer::Construct */
engine::videoengine::VideoPlayer *CC_THISCALL S4R_VideoPlayer_Construct(engine::videoengine::VideoPlayer *self);
/* 0x1940100F (thiscall, ret 0): VideoPlayer::Close */
void CC_THISCALL S4R_VideoPlayer_Close(engine::videoengine::VideoPlayer *self);
/* 0x19401024 (thiscall, ret 0xC): VideoPlayer::Open(file, width, height) */
bool CC_THISCALL S4R_VideoPlayer_Open(engine::videoengine::VideoPlayer *self, const char *file, unsigned width, unsigned height);
/* 0x19401088 (thiscall, ret 8): VideoPlayer::RenderToSurface(surface, pitch) */
bool CC_THISCALL S4R_VideoPlayer_RenderToSurface(engine::videoengine::VideoPlayer *self, uint16_t *surface, unsigned pitch);
/* 0x194010F0 (thiscall, ret 0): VideoPlayer::IsReady */
bool CC_THISCALL S4R_VideoPlayer_IsReady(engine::videoengine::VideoPlayer *self);
/* 0x19401075 (stdcall, ret 4, no this): RebuiltVideoEngine::SetSoundDriver */
void CC_STDCALL S4R_RebuiltVideoEngine_SetSoundDriver(unsigned driver);

#endif
