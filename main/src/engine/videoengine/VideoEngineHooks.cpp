/*
 * VideoEngineHooks.cpp - installs the rebuilt exports of VideoEngine.dll (engine::videoengine). kHooks is the table: each entry is
 * {original entry, its first 5 bytes, the replacement, the S4REBUILD_SKIP tag}. The expected bytes were read from the file with pefile.
 * The constructor (0x19401104) is in the table: its SEH frame is ported with msvc6::UnwindGuard (see RebuiltVideoEngine.cpp).
 */
#include "msvc6.h"
#include "engine/DllHook.hpp"
#include "engine/DllHooks.hpp"
#include "engine/videoengine/RebuiltVideoEngine.hpp"
#include "engine/videoengine/VideoEngineHooks.hpp"
#include "engine/videoengine/VideoPlayer.hpp"
#include "engine/videoengine/VideoEngineHookThunks.hpp"

/* ---- the thunks: each keeps the calling convention and the ret N of its original entry ---- */
namespace {

using engine::videoengine::RebuiltVideoEngine;

/* 0x194010FE: GetVideoInterfaceVersion (stdcall, ret 0) */
unsigned CC_STDCALL VideoEngineHook_RebuiltVideoEngine_GetVideoInterfaceVersion()
{
    unsigned v = RebuiltVideoEngine::GetVideoInterfaceVersion();
    S4R_NO_TAIL_JUMP();
    return v;
}
/* 0x19401141: destructor (thiscall, ret 0) */
void CC_THISCALL VideoEngineHook_RebuiltVideoEngine_Destruct(RebuiltVideoEngine *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}
/* 0x19401172: Init (stdcall, ret 8) */
bool CC_STDCALL VideoEngineHook_RebuiltVideoEngine_Init(RebuiltVideoEngine *self, unsigned digitalDriver)
{
    bool ok = self->Init(digitalDriver);
    S4R_NO_TAIL_JUMP();
    return ok;
}
/* 0x19401191: StartVideo (stdcall, ret 0x10) */
bool CC_STDCALL VideoEngineHook_RebuiltVideoEngine_StartVideo(RebuiltVideoEngine *self, const char *file, unsigned width,
                                                              unsigned height)
{
    bool ok = self->StartVideo(file, width, height);
    S4R_NO_TAIL_JUMP();
    return ok;
}
/* 0x194011AB: StopVideo (stdcall, ret 4) */
bool CC_STDCALL VideoEngineHook_RebuiltVideoEngine_StopVideo(RebuiltVideoEngine *self)
{
    bool ok = self->StopVideo();
    S4R_NO_TAIL_JUMP();
    return ok;
}
/* 0x194011BB: GetVideoHeight (stdcall, ret 4) */
int CC_STDCALL VideoEngineHook_RebuiltVideoEngine_GetVideoHeight(RebuiltVideoEngine *self)
{
    int h = self->GetVideoHeight();
    S4R_NO_TAIL_JUMP();
    return h;
}
/* 0x194011C9: GetVideoWidth (stdcall, ret 4) */
int CC_STDCALL VideoEngineHook_RebuiltVideoEngine_GetVideoWidth(RebuiltVideoEngine *self)
{
    int w = self->GetVideoWidth();
    S4R_NO_TAIL_JUMP();
    return w;
}
/* 0x194011D7: RenderToSurface (stdcall, ret 0xC) */
bool CC_STDCALL VideoEngineHook_RebuiltVideoEngine_RenderToSurface(RebuiltVideoEngine *self, uint16_t *surface, unsigned pitch)
{
    bool ok = self->RenderToSurface(surface, pitch);
    S4R_NO_TAIL_JUMP();
    return ok;
}
/* 0x194011ED: Set_555_GfxMode (stdcall, ret 4) */
void CC_STDCALL VideoEngineHook_RebuiltVideoEngine_Set_555_GfxMode(RebuiltVideoEngine *self)
{
    self->Set_555_GfxMode();
    S4R_NO_TAIL_JUMP();
}
/* 0x194011FB: Set_565_GfxMode (stdcall, ret 4) */
void CC_STDCALL VideoEngineHook_RebuiltVideoEngine_Set_565_GfxMode(RebuiltVideoEngine *self)
{
    self->Set_565_GfxMode();
    S4R_NO_TAIL_JUMP();
}
/* 0x19401209: IsReadyForNextFrame (stdcall, ret 4) */
bool CC_STDCALL VideoEngineHook_RebuiltVideoEngine_IsReadyForNextFrame(RebuiltVideoEngine *self)
{
    bool ok = self->IsReadyForNextFrame();
    S4R_NO_TAIL_JUMP();
    return ok;
}
/* 0x19401104: constructor (thiscall, ret 0, returns this) */
RebuiltVideoEngine *CC_THISCALL VideoEngineHook_RebuiltVideoEngine_Construct(RebuiltVideoEngine *self)
{
    self->Construct();
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x19401217: operator= (thiscall, ret 4) */
RebuiltVideoEngine *CC_THISCALL VideoEngineHook_RebuiltVideoEngine_Assign(RebuiltVideoEngine *self, const RebuiltVideoEngine *src)
{
    RebuiltVideoEngine *r = self->Assign(src);
    S4R_NO_TAIL_JUMP();
    return r;
}

} /* namespace */

namespace engine {
namespace videoengine {

/* the hook table; kHooks[] is constant data (no dynamic initialiser) */
const engine::DllHook kHooks[] = {
    {0x194010FE, {0xB8, 0x97, 0x00, 0x00, 0x00}, (void *)VideoEngineHook_RebuiltVideoEngine_GetVideoInterfaceVersion, "VideoEngine::RebuiltVideoEngine::GetVideoInterfaceVersion"},
    {0x19401104, {0xB8, 0x5E, 0x14, 0x40, 0x19}, (void *)VideoEngineHook_RebuiltVideoEngine_Construct, "VideoEngine::RebuiltVideoEngine::ctor"},
    {0x19401141, {0x8B, 0x0D, 0x10, 0x30, 0x40}, (void *)VideoEngineHook_RebuiltVideoEngine_Destruct, "VideoEngine::RebuiltVideoEngine::Destruct"},
    {0x19401172, {0x83, 0x7C, 0x24, 0x08, 0x00}, (void *)VideoEngineHook_RebuiltVideoEngine_Init, "VideoEngine::RebuiltVideoEngine::Init"},
    {0x19401191, {0xFF, 0x74, 0x24, 0x10, 0x8B}, (void *)VideoEngineHook_RebuiltVideoEngine_StartVideo, "VideoEngine::RebuiltVideoEngine::StartVideo"},
    {0x194011AB, {0x8B, 0x0D, 0x10, 0x30, 0x40}, (void *)VideoEngineHook_RebuiltVideoEngine_StopVideo, "VideoEngine::RebuiltVideoEngine::StopVideo"},
    {0x194011BB, {0x8B, 0x0D, 0x10, 0x30, 0x40}, (void *)VideoEngineHook_RebuiltVideoEngine_GetVideoHeight, "VideoEngine::RebuiltVideoEngine::GetVideoHeight"},
    {0x194011C9, {0x8B, 0x0D, 0x10, 0x30, 0x40}, (void *)VideoEngineHook_RebuiltVideoEngine_GetVideoWidth, "VideoEngine::RebuiltVideoEngine::GetVideoWidth"},
    {0x194011D7, {0xFF, 0x74, 0x24, 0x0C, 0x8B}, (void *)VideoEngineHook_RebuiltVideoEngine_RenderToSurface, "VideoEngine::RebuiltVideoEngine::RenderToSurface"},
    {0x194011ED, {0x8B, 0x0D, 0x10, 0x30, 0x40}, (void *)VideoEngineHook_RebuiltVideoEngine_Set_555_GfxMode, "VideoEngine::RebuiltVideoEngine::Set_555_GfxMode"},
    {0x194011FB, {0x8B, 0x0D, 0x10, 0x30, 0x40}, (void *)VideoEngineHook_RebuiltVideoEngine_Set_565_GfxMode, "VideoEngine::RebuiltVideoEngine::Set_565_GfxMode"},
    {0x19401209, {0x8B, 0x0D, 0x10, 0x30, 0x40}, (void *)VideoEngineHook_RebuiltVideoEngine_IsReadyForNextFrame, "VideoEngine::RebuiltVideoEngine::IsReadyForNextFrame"},
    {0x19401217, {0x8B, 0xC1, 0x8B, 0x4C, 0x24}, (void *)VideoEngineHook_RebuiltVideoEngine_Assign, "VideoEngine::RebuiltVideoEngine::Assign"},
    {0x1940106A, {0x8B, 0x01, 0x8B, 0x40, 0x04}, (void *)S4R_VideoPlayer_MovieHeight, "VideoEngine::VideoPlayer::MovieHeight (0x1940106A)"},
    {0x19401070, {0x8B, 0x01, 0x8B, 0x00, 0xC3}, (void *)S4R_VideoPlayer_MovieWidth, "VideoEngine::VideoPlayer::MovieWidth (0x19401070)"},
    {0x19401000, {0x8B, 0xC1, 0x83, 0x20, 0x00}, reinterpret_cast<void *>(S4R_VideoPlayer_Construct), "VideoEngine::VideoPlayer::Construct (0x19401000)"},
    {0x1940100F, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, reinterpret_cast<void *>(S4R_VideoPlayer_Close), "VideoEngine::VideoPlayer::Close (0x1940100F)"},
    {0x19401024, {0x56, 0x6A, 0x00, 0xFF, 0x74}, reinterpret_cast<void *>(S4R_VideoPlayer_Open), "VideoEngine::VideoPlayer::Open (0x19401024)"},
    {0x19401075, {0xFF, 0x74, 0x24, 0x04, 0xFF}, reinterpret_cast<void *>(S4R_RebuiltVideoEngine_SetSoundDriver), "VideoEngine::RebuiltVideoEngine::SetSoundDriver (0x19401075)"},
    {0x19401088, {0x56, 0x8B, 0xF1, 0x8B, 0x06}, reinterpret_cast<void *>(S4R_VideoPlayer_RenderToSurface), "VideoEngine::VideoPlayer::RenderToSurface (0x19401088)"},
    {0x194010F0, {0xFF, 0x31, 0xFF, 0x15, 0x34}, reinterpret_cast<void *>(S4R_VideoPlayer_IsReady), "VideoEngine::VideoPlayer::IsReady (0x194010F0)"},
};

void S4R_InstallVideoEngineHooks()
{
    engine::InstallDllHooks("VideoEngine.dll", 0x19400000, kHooks, sizeof kHooks / sizeof kHooks[0]);
}

} /* namespace videoengine */
} /* namespace engine */
