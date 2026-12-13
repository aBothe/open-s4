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

/* 0x4eca70 - loads RTComp.dll, checks GetLibVersion() == 1 and takes the instance from GetLibInstance().
 * Failures are traced at level 3. The library is freed on the failures after it was loaded, except when
 * GetLibVersion is missing (the handle is kept, as in the original: see BUGS.md). */
bool CC_CDECL S4R_InitRTCompiler()
{
    g_hStateModule = LoadLibraryA("RTComp.dll");
    crt_controlfp(0x000A031F, 0x030F031F);  /* the game's MSVCRT (IAT), as the original: it sets the FPU control word */

    if (g_hStateModule == NULL) {
        BBSupportTracePrintF(3, "RTComp: Could not load library!");
        return false;
    }

    FARPROC getVersion = GetProcAddress(g_hStateModule, "GetLibVersion");
    if (getVersion == NULL) {
        BBSupportTracePrintF(3, "RTComp: Could not get GetLibVersion()!");   /* the library is not freed (original) */
        return false;
    }

    if (((int (CC_CDECL *)(void))getVersion)() != 1) {
        BBSupportTracePrintF(3, "RTComp: Wrong Version! ");
        FreeLibrary(g_hStateModule);
        return false;
    }

    FARPROC getInstance = GetProcAddress(g_hStateModule, "GetLibInstance");
    if (getInstance == NULL) {
        BBSupportTracePrintF(3, "RTComp: Could not get instance function!");
        FreeLibrary(g_hStateModule);
        return false;
    }

    g_stateModuleAux = ((int (CC_CDECL *)(void))getInstance)();
    if (g_stateModuleAux != 0)
        return true;

    BBSupportTracePrintF(3, "RTComp: Could not get instance!");
    FreeLibrary(g_hStateModule);
    return false;
}
