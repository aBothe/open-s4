/* game/CScreenManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#pragma once

#include "msvc6.h"
#include "engine/IGuiEngine.hpp"
#include "engine/GuiDialog.hpp"

/* CScreenManager.cpp */

/* The screen manager (a singleton behind 0xA30E54; the class names here are guesses, none has RTTI):
   it knows which GUI graphics file (screen) is loaded for the current GuiEngine and swaps it. */
namespace game {
struct CScreenManager {
    static CScreenManager *&Current() { static CScreenManager *current = nullptr; return current; } /* the pointer at 0xA30E54 */
    int current; /* the screen's graphics file, -1: none */

    static CScreenManager *Get();     /* 0x572480: created on first use */
    static void            Reset();   /* 0x5724f0: forget the screen */
    static void            Destroy(); /* 0x572500 */
    CScreenManager        *Construct(); /* 0x572530 */
    /* 0x572550: replace the GuiEngine by a new one that shows graphics file `screen` with the given GUI
       set and dialog; false when it could not be created or initialised */
    bool Show(int screen, void *guiSet, engine::GuiDialog dialog, GuiDialogProc proc);
    int  CurrentScreen();                   /* 0x5726b0 */
};
}

game::CScreenManager *CC_CDECL S4R_CScreenManager_Get();
void CC_CDECL S4R_CScreenManager_Reset();
void CC_CDECL S4R_CScreenManager_Destroy();
game::CScreenManager *CC_THISCALL S4R_CScreenManager_Construct(game::CScreenManager *self);
bool CC_THISCALL S4R_CScreenManager_Show(game::CScreenManager *self, int screen, void *guiSet, engine::GuiDialog dialog, GuiDialogProc proc);
int CC_THISCALL S4R_CScreenManager_Current(game::CScreenManager *self);
