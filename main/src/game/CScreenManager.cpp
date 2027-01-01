/**
 * @file CScreenManager.cpp
 * @brief CScreenManager (singleton at 0xA30E54), CTextScroller
 * @details
 *   CScreenManager: which GUI graphics file is shown; it swaps the GuiEngine (0x572480-0x572550, 0x5726B0).
 *   CTextScroller, the briefing text scroller: wrapping by the GuiEngine with `_mbs*` calls, line starts, up and down
 *   (0x572750-0x572B30). Both class names are guesses. The briefing of Vikings 1 is byte-identical to the original's
 *   (wrapped text). Not exercised: scrolling of a text longer than its box, the CJK wrap path.
 */

/* CScreenManager.cpp - CScreenManager (CScreenManager.hpp): which GUI graphics file is shown */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "resources/CGfxManager.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
using engine::IGuiEngine;
#include "game/CScreenManager.hpp"
#include "config/CConfigManager.hpp"
#include "engine/GuiDialog.hpp"
using game::CScreenManager;


/* 0x572530 */
CScreenManager *CScreenManager::Construct()
{
    current = -1;
    return this;
}

/* 0x572480. bug of the original kept: when the allocation fails the null pointer is written through */
CScreenManager *CScreenManager::Get()
{
    if (!CScreenManager::Current()) {
        CScreenManager *m = (CScreenManager *)operator new(sizeof(CScreenManager));
        CScreenManager::Current()  = m ? m->Construct() : NULL;
        CScreenManager::Current()->current = -1;
    }
    return CScreenManager::Current();
}

/* 0x5724F0 */
void CScreenManager::Reset()
{
    if (CScreenManager::Current())
        CScreenManager::Current()->current = -1;
}

/* 0x572500 */
void CScreenManager::Destroy()
{
    if (CScreenManager::Current()) {
        operator delete(CScreenManager::Current());
        CScreenManager::Current() = NULL;
    }
}

/* 0x572550 (ret 0x10) */
bool CScreenManager::Show(int screen, void *guiSet, engine::GuiDialog dialog, GuiDialogProc proc)
{
    if (!resources::CGfxManager::Current())
        return false;
    if (!engine::IGfxEngine::Current())
        return false;
    if (IGuiEngine *old = engine::IGuiEngine::Current()) {
        old->Destruct();
        operator delete(old);
        /* the old screen's graphics file is released if it is loaded; bug of the original kept: at -1 (no
           screen) the slot before the first one is read */
        if (*(void **)((char *)resources::CGfxManager::Current() + 0x88C + current * 16))
            resources::CGfxManager::Current()->DisableGfxFile(current);
    }
    resources::CGfxManager::Current()->EnableGfxFile(screen, 9, true, -1);
    IGuiEngine *gui = (IGuiEngine *)operator new(1);
    if (gui)
        engine::IGuiEngine::Construct(gui);
    engine::IGuiEngine::Current() = gui;
    if (!gui)
        return false;
    if (!gui->Init(engine::IGfxEngine::Current(), resources::CGfxManager::Current(), guiSet, dialog, proc, ::config::CConfigManager::Language()))
        return false;
    engine::IGuiEngine::Current()->CloseDialog(dialog);
    current = screen;
    return true;
}

/* 0x5726B0 */
int CScreenManager::CurrentScreen()
{
    if (!resources::CGfxManager::Current()) {
        current = -1;
        return -1;
    }
    return current;
}

CScreenManager *CC_CDECL S4R_CScreenManager_Get() { return CScreenManager::Get(); }
void CC_CDECL S4R_CScreenManager_Reset() { CScreenManager::Reset(); }
void CC_CDECL S4R_CScreenManager_Destroy() { CScreenManager::Destroy(); }
CScreenManager *CC_THISCALL S4R_CScreenManager_Construct(CScreenManager *self) { return self->Construct(); }
bool CC_THISCALL S4R_CScreenManager_Show(CScreenManager *self, int screen, void *guiSet, engine::GuiDialog dialog, GuiDialogProc proc)
{
    return self->Show(screen, guiSet, dialog, proc);
}
int CC_THISCALL S4R_CScreenManager_Current(CScreenManager *self) { return self->CurrentScreen(); }
