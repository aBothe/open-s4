/**
 * @file CStateVideo.cpp
 * @brief CStateVideo (0x4DDE70-0x4DE2F0, vtable 0x5DA65C)
 * @details
 *   a video (`Video\*.bik`, names at 0x6534DC) as a game state: the intro and cut scenes. Triggered by `ShowVideos = 1` in `Config\Video.cfg` (the start plays `UbiSoft_Logo`, then `BB_Logo`, ...). Frames go through `VideoEngine.dll` into the graphics engine's 16 bit surface; a click or Esc (events 3, 8, key 0xD with Esc) stops a playing video; the state ends when the video engine is gone or the video stopped. Bug 74. Checked: UbiSoft_Logo plays, hands over to BB_Logo, and the frames show in screenshots; the other videos were not played. Closing the window with WM_CLOSE during a video does not close the game, the original does the same (`S4REBUILD=0`).
 */

/*
 * CStateVideo.cpp - CStateVideo, a video (Video\*.bik) played as a game state (the intro and the cut scenes)
 *
 * Trigger: ShowVideos = 1 in Config\Video.cfg (ADVGAMESETTINGS) plays the intro at the start.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "addons/SStartScreens.hpp"
#include "util/GameHeap.hpp"
#include "resources/CSoundManager.hpp"
#include "engine/ISoundEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateVideo.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IVideoEngine.hpp"
#include "io/CFileSystem.hpp"
#include "game/CGameStateHandler.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::menus::CStateVideo;
using engine::IGuiEngine;
using engine::IVideoEngine;
using msvc6::MsvcString;

#define VIDEO_WIDTH           0x280                            /* 640 x 480 */
#define VIDEO_HEIGHT          0x1E0
#define VIDEO_EV_8            8    /* events that stop a playing video (the type numbers of the original) */
#define VIDEO_EV_3            3

/* 0x4DDE70 */
CGameState *CC_CDECL CStateVideo::Create(int index) { return new CStateVideo(index); }

/* 0x4DDED0: the GUI engine and its set are closed, the sound stops, the video engine is created and initialised
 * (the digital driver of the sound engine); with a video mode 1 or 2 the 555 / 565 mode is set and the video of
 * `index` plays. Without that (no video mode, mode 0, a failed init) the video engine is dropped. */
CStateVideo::CStateVideo(int index)
{
    /* the game's vtable 0x005DA65C replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005DA65C);
    if (engine::IGuiEngine::Current()) {
        IGuiEngine *gui = engine::IGuiEngine::Current();
        IGuiEngine_dtor(gui);
        game_delete(gui);
        engine::IGuiEngine::Current() = NULL;
    }
    if (::addons::SStartScreens::GuiSet()) {
        game_delete(::addons::SStartScreens::GuiSet());
        ::addons::SStartScreens::GuiSet() = NULL;
    }
    m_index = index;
    resources::CSoundManager::Current()->StopMusic();
    unsigned digitalDriver = 0;
    if (engine::ISoundEngine::Current())
        digitalDriver = engine::ISoundEngine::Current()->GetDigitalDriver();
    m_playing = false;

    /* bug of the original kept: the result of new is not tested; a null object would be initialised */
    IVideoEngine *engine = util::NewBytes<IVideoEngine>(1);
    if (engine)
        engine = engine->Construct();
    IVideoEngine::Current() = engine;

    if (engine->Init(digitalDriver) && engine::IGfxEngine::Current()->EnableVideoMode(true)) {
        int mode = engine::IGfxEngine::Current()->GetGfxMode();
        if (mode != 0) {
            if (mode == 1)
                engine->Set_555_GfxMode();
            else if (mode == 2)
                engine->Set_565_GfxMode();
            S4R_Log("video state created: %s", CStateVideo::VideoFileNames()[m_index]);
            PlayVideo(CStateVideo::VideoFileNames()[m_index]);
            return;
        }
    }
    if (IVideoEngine::Current()) {
        IVideoEngine::Current()->Destruct();
        game_delete(IVideoEngine::Current());
    }
    IVideoEngine::Current() = NULL;
}

/* 0x4DE070 */
CStateVideo::~CStateVideo()
{
    if (IVideoEngine::Current()) {
        IVideoEngine::Current()->Destruct();
        game_delete(IVideoEngine::Current());
    }
    IVideoEngine::Current() = NULL;
}

/* 0x4DE0E0: one frame of the video (when the engine is ready); the state ends when the video engine is gone, the
 * video stopped, or after the last frame with a stop. Returns true in every case. */
bool CStateVideo::Run()
{
    IVideoEngine *engine = IVideoEngine::Current();
    if (!engine) {
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    }
    if (!m_playing) {
        Stop();
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    }
    if (!engine->IsReadyForNextFrame())
        return true;

    unsigned pitch = 0;
    uint16_t *surface = engine::IGfxEngine::Current()->BeginWriteToVideoSurface(pitch);
    bool drawn = engine->RenderToSurface(surface, pitch);
    engine::IGfxEngine::Current()->EndWriteToVideoSurface();
    engine::IGfxEngine::Current()->RenderFrame(false, false);
    engine::IGfxEngine::Current()->ShowFrame();
    if (!drawn)
        Stop();
    return true;
}

/* 0x4DE180: events 3 and 8, or Esc (key 0xD, wParam 0x1B), stop a playing video; every event is taken */
bool CStateVideo::HandleEvent(const CEvn_Event *ev)
{
    bool skip = ev->type == VIDEO_EV_3 || ev->type == VIDEO_EV_8 || (ev->type == EV_KEY_D && ev->wParam == VK_ESC);
    if (skip && m_playing)
        Stop();
    return true;
}

/* 0x4DE1C0: the file is looked up in the game's file system (archive or disk); the video engine plays it at
 * 640x480. The name string is released again in both cases. */
bool CStateVideo::PlayVideo(const char *file)
{
    IVideoEngine *engine = IVideoEngine::Current();
    if (!engine)
        return false;
    engine::IGfxEngine::Current()->SetCursorShape(false, engine::IGfxEngine::Current()->GetCursorShape());

    MsvcString name;
    name.InitEmpty();
    bool played = false;
    if (::io::CFileSystem::Current()->FindFile(&name, file, 0x400001)) {
        if (engine->StartVideo(name.CStr(), VIDEO_WIDTH, VIDEO_HEIGHT)) {
            m_playing = true;
            played = true;
        }
    }
    name.Free();
    return played;
}

/* 0x4DE2F0: the video stops, and the video mode of the graphics engine is left */
bool CStateVideo::Stop()
{
    if (m_playing) {
        m_playing = false;
        IVideoEngine::Current()->StopVideo();
        S4R_Log("video stopped");
    }
    engine::IGfxEngine::Current()->EnableVideoMode(false);
    return true;
}

/* hook entry points: qualified calls with `this` in ECX (no virtual dispatch), see CGameState.hpp */
CStateVideo *CC_THISCALL S4R_CStateVideo_ctor(CStateVideo *self, int index) { return new (self) CStateVideo(index); }
void CC_THISCALL S4R_CStateVideo_dtor(CStateVideo *self) { self->CStateVideo::~CStateVideo(); }
CStateVideo *CC_THISCALL S4R_CStateVideo_DeletingDtor(CStateVideo *self, int flags)
{
    self->CStateVideo::~CStateVideo();
    if (flags & 1)
        operator delete(self);
    return self;
}
bool CC_THISCALL S4R_CStateVideo_Run(CStateVideo *self) { return self->CStateVideo::Run(); }
bool CC_THISCALL S4R_CStateVideo_HandleEvent(CStateVideo *self, const CEvn_Event *ev) { return self->CStateVideo::HandleEvent(ev); }
bool CC_THISCALL S4R_CStateVideo_PlayVideo(CStateVideo *self, const char *file) { return self->CStateVideo::PlayVideo(file); }
bool CC_THISCALL S4R_CStateVideo_Stop(CStateVideo *self) { return self->CStateVideo::Stop(); }
