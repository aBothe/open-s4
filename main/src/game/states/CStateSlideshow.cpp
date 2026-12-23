/**
 * @file CStateSlideshow.cpp
 * @brief CStateSlideshow (0x4DC8E0-0x4DCD70, vtable 0x5DA3B0)
 * @details
 *   the slideshow: parameter 0 is the startup state (STATE_STARTUP, before the videos and the main menu), parameter 1 is pushed by the main menu and opens DEMO.HTM with the shell when it ends (0x4ED430, not run in the tests). The surface of the slides (0x4E1DB0, original) fails on this machine, so the state ends at once: the same as the original (main menu at 1 s in both). A key 0x20 or a click ends it. Checked: start with the main menu, same screenshot as the original at 1 s.
 */

/*
 * CStateSlideshow.cpp - CStateSlideshow, the startup slides (parameter 0) and the demo page state (parameter 1)
 */
#include "s4.h"
#include "engine/IGfxEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateSlideshow.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::menus::CStateSlideshow;
using msvc6::MsvcString;

#define SLIDE_KEY_SPACE                 0x20 /* the slideshow ends with this key (CEvn_Event type 0xD) */
#define SLIDE_CLICK_EVENT               7
#define SLIDE_MODE_DEMO_PAGE            1
#define g_slideRenderInit               GAME_VAR(uint8_t, 0x007B8928)
#define g_slideLastRender               GAME_VAR(DWORD, 0x007B892C)
#define crt_sprintf                     ((int (CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x005C1780))
#define SLIDE_DEMO_FILE                 "DEMO.HTM"
#define g_slideSurfaceMode              GAME_VAR(int32_t, 0x007B8A08)         /* the mode of the slides (CreateSlideSurface) */
#define g_slideDesc                     GAME_VAR(engine::GfxGuiSurfaceDescription, 0x007B89F0)
#define g_slideSurface                  GAME_VAR(int32_t, 0x00653E60)         /* the GUI surface handle of the slides */
#define g_slideKeyCount                 GAME_VAR(int32_t, 0x007B8A0C)         /* incremented by CountKeyPress; the body reads it (0..10) */
/* imports of the game (the original calls them through its import table; none of them is linked by the rebuild) */
#define SLIDE_LR_LOADFROMFILE           0x10
#define IMP_LoadImageA                  ((HANDLE (CC_STDCALL *)(HINSTANCE, const char *, UINT, int, int, UINT))IAT_PTR(0x005C18F0))
#define IMP_CreateCompatibleDC          ((HDC (CC_STDCALL *)(HDC))IAT_PTR(0x005C10F0))
#define IMP_SelectObject                ((HGDIOBJ (CC_STDCALL *)(HDC, HGDIOBJ))IAT_PTR(0x005C10DC))
#define IMP_DeleteDC                    ((BOOL (CC_STDCALL *)(HDC))IAT_PTR(0x005C10E8))
#define IMP_DeleteObject                ((BOOL (CC_STDCALL *)(HGDIOBJ))IAT_PTR(0x005C10E4))
#define IMP_BitBlt                      ((BOOL (CC_STDCALL *)(HDC, int, int, int, int, HDC, int, int, DWORD))IAT_PTR(0x005C10E0))

/* 0x4DC8E0 */
CGameState *CC_CDECL CStateSlideshow::Create(int mode) { return new CStateSlideshow(mode); }

/* 0x4DC940 */
CStateSlideshow::CStateSlideshow(int mode)
{
    /* the game's vtable 0x005DA3B0 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005DA3B0;
    SetGuiModeIfNeeded();
    m_failed = false;
    m_mode   = mode;
    if (!CreateSlideSurface(mode))
        m_failed = true;
    S4R_Log("slideshow state created, mode %d", mode);
}

/* 0x4DC9E0: for parameter 1 the game's DEMO.HTM is opened (the full path in the current folder) */
CStateSlideshow::~CStateSlideshow()
{
    if (m_mode == SLIDE_MODE_DEMO_PAGE) {
        char dir[260];
        GetCurrentDirectoryA(sizeof(dir), dir);
        bool needSeparator = dir[0] == '\0' || dir[strlen(dir) - 1] != '\\';
        char path[260 + 16];
        crt_sprintf(path, needSeparator ? "%s\\%s" : "%s%s", dir, SLIDE_DEMO_FILE);
        MsvcString file;
        file.Init(path);
        /* the callee takes both strings and frees them; the parameters are empty */
        MsvcString params;
        params.Init("");
        S4R_ShowHtml(file, params);
    }
}

/* 0x4DCD70: a frame at most every 30 ms. A slideshow that failed to create its surface sends its end key (0x20)
 * once; a demo page (parameter 1) with a failed surface stops at once. */
bool CStateSlideshow::Run()
{
    if (m_failed) {
        if (m_mode == SLIDE_MODE_DEMO_PAGE)
            return false;
        S4R_SendCommand(0xD, SLIDE_KEY_SPACE, 0);
        m_failed = false;
    }
    if (!(g_slideRenderInit & 1)) {
        g_slideRenderInit |= 1;
        g_slideLastRender = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (g_slideLastRender + 30 < now) {
        g_slideLastRender = timeGetTime();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4E1E80 (cdecl, no arguments; ret 0): the counter 0x7B8A0C is incremented, then CountKeyBody runs and its al is the
   result. The body shows the upsell and downsell bitmaps by the counter. */
bool CC_CDECL CStateSlideshow::CountKeyPress()
{
    ++g_slideKeyCount;
    return CountKeyBody();
}

/* 0x4E1DB0 (cdecl, one argument: the mode; ret 0; al = result). The mode goes to 0x7B8A08, the counter 0x7B8A0C is reset to 0,
   and the GUI surface of the slides is made the size of the output (the description at 0x7B89F0; unk00, unk04 and flags are
   zero). When the engine returns -1 for the surface, the error is traced and false is returned. Otherwise the surface is
   shown and the result is CountKeyBody's al != 0. */
bool CC_CDECL CStateSlideshow::CreateSlideSurface(int mode)
{
    g_slideSurfaceMode   = mode;
    g_slideDesc.unk00    = 0;
    g_slideDesc.unk04    = 0;
    g_slideDesc.flags    = 0;
    g_slideKeyCount      = 0;
    g_slideDesc.height   = engine::IGfxEngine::Current()->GetOutputHeight();
    g_slideDesc.width    = engine::IGfxEngine::Current()->GetOutputWidth();
    const int32_t surface = engine::IGfxEngine::Current()->CreateGuiSurface(&g_slideDesc);
    g_slideSurface       = surface;
    if (surface == -1) {
        S4R_Trace("Slideshow.cpp: Error creating GUI Surface!");
        return false;
    }
    engine::IGfxEngine::Current()->SetVisibilityOfGuiSurface(surface, true);
    return CountKeyBody() != false;
}

/* 0x4E1E90 (cdecl, no arguments; ret 0; al = result). The counter 0x7B8A0C must be below 10. The bitmap "upsell<n>.bmp"
   (mode 0) or "downsell<n>.bmp" (mode 1) of the counter is loaded; when it is missing, the counter goes up and the next one is
   tried, up to 10. A found bitmap is drawn on the GUI surface (the output size, SRCCOPY) through a memory DC. Only the error of
   BitBlt returns false; then the DC, the bitmap and the surface DC are not released, as in the original (bug kept). */
bool CC_CDECL CStateSlideshow::CountKeyBody()
{
    if (g_slideKeyCount >= 10)
        return false;
    char    name[248];
    HBITMAP bitmap;
    for (;;) {
        if (g_slideSurfaceMode == 0)
            crt_sprintf(name, "upsell%d.bmp", g_slideKeyCount);
        else
            crt_sprintf(name, "downsell%d.bmp", g_slideKeyCount);
        bitmap = (HBITMAP)IMP_LoadImageA(NULL, name, 0 /* IMAGE_BITMAP */, 0, 0, SLIDE_LR_LOADFROMFILE);
        if (bitmap)
            break;
        ++g_slideKeyCount;
        if (g_slideKeyCount >= 10)
            break;
    }
    if (!bitmap)
        return false;

    HDC dc;
    engine::IGfxEngine::Current()->GetGuiSurfaceDC(g_slideSurface, &dc);
    HDC       memDC     = IMP_CreateCompatibleDC(NULL);
    HGDIOBJ   oldBitmap = IMP_SelectObject(memDC, bitmap);
    engine::IGfxEngine::Current()->GetOutputWidth();  /* the original reads the width and the height here and drops them */
    engine::IGfxEngine::Current()->GetOutputHeight();
    const int height = engine::IGfxEngine::Current()->GetOutputHeight();
    const int width  = engine::IGfxEngine::Current()->GetOutputWidth();
    if (!IMP_BitBlt(dc, 0, 0, width, height, memDC, 0, 0, SRCCOPY))
        return false;
    IMP_SelectObject(memDC, oldBitmap);
    if (!IMP_DeleteDC(memDC))
        S4R_Trace("SlideShow.cpp: Could not release compDC!");
    engine::IGfxEngine::Current()->ReleaseGuiSurfaceDC(g_slideSurface, dc);
    IMP_DeleteObject(bitmap);
    return true;
}

/* hook entry point for 0x4E1E80: the key check's counter step and body, cdecl, no arguments; returns the body's al */
bool CC_CDECL S4R_CStateSlideshow_CountKeyPress()
{
    const bool result = CStateSlideshow::CountKeyPress();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry point for 0x4E1DB0 (cdecl, one argument; ret 0) */
bool CC_CDECL S4R_CStateSlideshow_CreateSlideSurface(int mode)
{
    const bool result = CStateSlideshow::CreateSlideSurface(mode);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry point for 0x4E1E90 (cdecl, no arguments; ret 0) */
bool CC_CDECL S4R_CStateSlideshow_CountKeyBody()
{
    const bool result = CStateSlideshow::CountKeyBody();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4DCCA0: a click (event 7) sends the end key; key 0x20 ends the slideshow unless CountKeyPress says no */
bool CStateSlideshow::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case SLIDE_CLICK_EVENT:
        S4R_SendCommand(0xD, SLIDE_KEY_SPACE, 0);
        return true;
    case EV_KEY_D:
        if (ev->wParam == SLIDE_KEY_SPACE && !CountKeyPress())
            g_stateListChanged = 1;
        return true;
    default:
        return false;
    }
}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
CStateSlideshow *CC_THISCALL S4R_CStateSlideshow_ctor(CStateSlideshow *self, int mode) { return new (self) CStateSlideshow(mode); }
void CC_THISCALL S4R_CStateSlideshow_dtor(CStateSlideshow *self) { self->CStateSlideshow::~CStateSlideshow(); }
CStateSlideshow *CC_THISCALL S4R_CStateSlideshow_DeletingDtor(CStateSlideshow *self, int flags)
{
    self->CStateSlideshow::~CStateSlideshow();
    if (flags & 1)
        operator delete(self);
    return self;
}
bool CC_THISCALL S4R_CStateSlideshow_Run(CStateSlideshow *self) { return self->CStateSlideshow::Run(); }
bool CC_THISCALL S4R_CStateSlideshow_HandleEvent(CStateSlideshow *self, const CEvn_Event *ev) { return self->CStateSlideshow::HandleEvent(ev); }
