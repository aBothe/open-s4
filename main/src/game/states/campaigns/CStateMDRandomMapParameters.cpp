/*
 * CStateMDRandomMapParameters.cpp - CStateMDRandomMapParameters, the random map parameters screen (opened from the
 * Single Player map settings). Step 1 of the rebuild: the factory 0x4DAB20, the deleting dtor 0x4DAEF0 and its body
 * 0x4DAF10, Run 0x4DBC00 and the dialog open helper 0x4DBC70. Still original: the constructor 0x4DAB80 (called by the
 * factory through its address), HandleEvent 0x4DAF60, the helper 0x4DBC90 and the dialog procedure 0x548070.
 */
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"

using ::game::states::CGameState;
using ::game::states::addons::CStateMDRandomMapParameters;

#define RANDOM_MAP_OBJECT_SIZE   0x0C       /* 0x4DAB20: the factory allocates 12 bytes (the object is larger than its vptr) */
#define RANDOM_MAP_CLOSE_DLG     9          /* 0x4DAF10: the dtor body closes dialog 9 */
#define RANDOM_MAP_DIALOG_PROC   0x00548070 /* 0x4DBC70: the dialog procedure of the screen (original, not rebuilt yet) */
#define RANDOM_MAP_FRAME_MS      30         /* 0x4DBC00: the frame period of Run */
#define ORIGINAL_RANDOM_MAP_CTOR 0x004DAB80 /* the original constructor: thiscall, one int (ret 4), returns this */

typedef CStateMDRandomMapParameters *(CC_THISCALL *RandomMapCtorProc)(CStateMDRandomMapParameters *self, int param);

/* 0x4DAB20: the factory (cdecl). The original allocates with the game's operator new, runs the constructor and returns
 * the object (0 when the allocation fails). The SEH frame of the original (a failed constructor deletes the object) is
 * not reproduced, see the C++ EH note in SKILL.md. */
CGameState *CC_CDECL CStateMDRandomMapParameters::Create(int param)
{
    void *mem = game_new(RANDOM_MAP_OBJECT_SIZE);
    if (mem == nullptr)
        return nullptr;
    ((RandomMapCtorProc)ORIGINAL_RANDOM_MAP_CTOR)((CStateMDRandomMapParameters *)mem, param);
    return (CGameState *)mem;
}

/* 0x4DAF10: the dtor body. The dialog 9 is closed; the vtable is set by the compiler as the original does. */
CStateMDRandomMapParameters::~CStateMDRandomMapParameters()
{
    engine::IGuiEngine::Current()->CloseDialog(RANDOM_MAP_CLOSE_DLG);
}

/* 0x4DBC00: a frame at most every 30 ms (the first call starts the clock). The GUI is drawn, the frame is rendered and
 * shown, then the clock is set to the time of the frame. */
bool CStateMDRandomMapParameters::Run()
{
    if (!(RenderFlags() & 1)) {
        RenderFlags() |= 1;
        LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (LastRender() + RANDOM_MAP_FRAME_MS < now) {
        LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4DBC70: the dialog is opened on g_currentDialog (the dialog id that the caller set) with the screen's procedure */
void CStateMDRandomMapParameters::Open()
{
    engine::IGuiEngine::Current()->OpenDialog(g_currentDialog, (GuiDialogProc)(uintptr_t)RANDOM_MAP_DIALOG_PROC);
}

/* hook entry points */
bool CC_THISCALL S4R_CStateMDRandomMapParameters_Run(CStateMDRandomMapParameters *self) { return self->CStateMDRandomMapParameters::Run(); }
void CC_THISCALL S4R_CStateMDRandomMapParameters_Open(CStateMDRandomMapParameters *self) { self->CStateMDRandomMapParameters::Open(); }
void CC_THISCALL S4R_CStateMDRandomMapParameters_dtor(CStateMDRandomMapParameters *self) { self->CStateMDRandomMapParameters::~CStateMDRandomMapParameters(); }
CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_DeletingDtor(CStateMDRandomMapParameters *self, int flags)
{
    self->CStateMDRandomMapParameters::~CStateMDRandomMapParameters();
    if (flags & 1)
        operator delete(self);
    return self;
}
