/*
 * RebuiltVideoEngine.cpp - the exports of VideoEngine.dll (engine::videoengine::RebuiltVideoEngine), ported from the listing.
 * The game calls them through engine/IVideoEngine.hpp; the DLL is not loaded.
 */
#include "engine/videoengine/RebuiltVideoEngine.hpp"
#include "engine/videoengine/VideoEngineImports.hpp"
#include "UnwindGuard.hpp"

namespace engine {
namespace videoengine {

/* 0x194010FE: a constant */
unsigned RebuiltVideoEngine::GetVideoInterfaceVersion() { return 0x97; }

/* 0x19401141: the listing closes the movie, calls the close again (0x1940100A, a no-op once the handle is cleared) and deletes the
   player only when the global was set; it clears the global in every case */
void RebuiltVideoEngine::Destruct()
{
    VideoPlayer *player = Current();
    if (player != nullptr) {
        player->Close();
        msvc6::OperatorDelete(player);
    }
    Current() = nullptr;
}

/* 0x19401172 */
bool RebuiltVideoEngine::Init(unsigned digitalDriver)
{
    if (digitalDriver == 0)
        return false;
    SetSoundDriver(digitalDriver);
    return true;
}

/* 0x19401075 */
void RebuiltVideoEngine::SetSoundDriver(unsigned driver)
{
    if (s_directSound)
        VideoEngineImports::BinkSetSoundSystem(VideoEngineImports::BinkOpenDirectSoundAddress(), 0);
    else
        VideoEngineImports::BinkSetSoundSystem(VideoEngineImports::BinkOpenMilesAddress(), driver);
}

/* 0x19401191 */
bool RebuiltVideoEngine::StartVideo(const char *file, unsigned width, unsigned height)
{
    return Current()->Open(file, width, height);
}

/* 0x194011AB */
bool RebuiltVideoEngine::StopVideo()
{
    Current()->Close();
    return true;
}

/* 0x194011BB: handle->height */
int RebuiltVideoEngine::GetVideoHeight() { return (int)Current()->MovieHeight(); }

/* 0x194011C9: handle->width */
int RebuiltVideoEngine::GetVideoWidth() { return (int)Current()->MovieWidth(); }

/* 0x194011D7 */
bool RebuiltVideoEngine::RenderToSurface(uint16_t *surface, unsigned pitch)
{
    return Current()->RenderToSurface(surface, pitch);
}

/* 0x194011ED */
void RebuiltVideoEngine::Set_555_GfxMode() { Current()->SetSurfaceFormat(VideoPlayer::kSurfaceFormat555); }

/* 0x194011FB */
void RebuiltVideoEngine::Set_565_GfxMode() { Current()->SetSurfaceFormat(VideoPlayer::kSurfaceFormat565); }

/* 0x19401209 */
bool RebuiltVideoEngine::IsReadyForNextFrame() { return Current()->IsReady(); }

/* 0x19401217 */
/* 0x19401104 (thiscall, ret 0, returns this). Listing (FuncInfo 0x19402080):
       push -1 / SEH frame; push 8; call operator new; [ebp-0x10] = block; state 0;
       if block: eax = 0x19401000(block) (no movie: +0 = 0, +4 = -1); global 0x19403010 = eax; return this.
   The only unwind action (state 0 -> -1, at 0x19401454) is: push [ebp-0x10]; call operator delete. Ported as msvc6::UnwindGuard, so
   the block is deleted if the body is left by a throw after the allocation. The VideoPlayer constructor cannot throw. */
RebuiltVideoEngine *RebuiltVideoEngine::Construct()
{
    void *block = nullptr;
    VideoPlayer *player = nullptr;
    msvc6::UnwindGuard onThrow([&] { msvc6::OperatorDelete(block); });
    block = msvc6::OperatorNew(8);
    if (block != nullptr)
        player = static_cast<VideoPlayer *>(block)->Construct();
    Current() = player;
    onThrow.Dismiss();
    return this;
}

RebuiltVideoEngine *RebuiltVideoEngine::Assign(const RebuiltVideoEngine *src)
{
    marker = src->marker;
    return this;
}

} /* namespace videoengine */
} /* namespace engine */
