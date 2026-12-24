/**
 * @file RTComp.cpp
 * @brief -
 * @details
 *   the loader of RTComp.dll (0x4ECA70)
 */

/*
 * RTComp.cpp - the run-time compiler library RTComp.dll, loaded by the start-up (CGameStateHandler::Init).
 * The handle is g_hStateModule (FreeLibrary at shutdown), the instance g_stateModuleAux.
 */
#include "s4.h"
#include "game/CGameStateHandler.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"

/* 0x4eca70 - loads RTComp.dll, checks GetLibVersion() == 1 and takes the instance from GetLibInstance().
 * Failures are traced at level 3. The library is freed on the failures after it was loaded, except when
 * GetLibVersion is missing (the handle is kept, as in the original: see BUGS.md). */
bool CC_CDECL S4R_InitRTCompiler()
{
    ::game::CGameStateHandler::StateModule() = LoadLibraryA("RTComp.dll");
    crt_controlfp(0x000A031F, 0x030F031F);  /* the game's MSVCRT (IAT), as the original: it sets the FPU control word */

    if (::game::CGameStateHandler::StateModule() == NULL) {
        BBSupportTracePrintF(3, "RTComp: Could not load library!");
        return false;
    }

    FARPROC getVersion = GetProcAddress(::game::CGameStateHandler::StateModule(), "GetLibVersion");
    if (getVersion == NULL) {
        BBSupportTracePrintF(3, "RTComp: Could not get GetLibVersion()!");   /* the library is not freed (original) */
        return false;
    }

    if (((int (CC_CDECL *)(void))getVersion)() != 1) {
        BBSupportTracePrintF(3, "RTComp: Wrong Version! ");
        FreeLibrary(::game::CGameStateHandler::StateModule());
        return false;
    }

    FARPROC getInstance = GetProcAddress(::game::CGameStateHandler::StateModule(), "GetLibInstance");
    if (getInstance == NULL) {
        BBSupportTracePrintF(3, "RTComp: Could not get instance function!");
        FreeLibrary(::game::CGameStateHandler::StateModule());
        return false;
    }

    ::game::CGameStateHandler::StateModuleAux() = ((int (CC_CDECL *)(void))getInstance)();
    if (::game::CGameStateHandler::StateModuleAux() != 0)
        return true;

    BBSupportTracePrintF(3, "RTComp: Could not get instance!");
    FreeLibrary(::game::CGameStateHandler::StateModule());
    return false;
}
