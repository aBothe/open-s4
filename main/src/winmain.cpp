/**
 * @file winmain.cpp
 * @brief WinMain of S4_Main.exe (original at 0x582800)
 * @details
 *   WinMain, including its C++ catch handlers, which are emulated with SEH.
 */

/*
 * winmain.cpp - WinMain of S4_Main.exe (original at 0x582800)
 *
 * The second half of the original WinMain is a C++ try block with six catch
 * clauses (types from its MSVC FuncInfo at 0x61C2A0):
 *     catch (std::bad_alloc&)            catch (CBBMemoryException&)
 *     catch (CS4InvalidMapException&)    catch (CS4ErrorException& e)
 *     catch (CBBException& e)            catch (char* msg)
 * There is no catch(...), so non-C++ exceptions (access violations) still go to
 * BB_Support's unhandled-exception filter.
 * The rebuild is compiled without C++ exceptions (clang cannot produce VC6 EH
 * data), so the same behaviour is built from x86 SEH directly: an
 * exception registration record whose handler recognises MSVC C++ exceptions
 * (code 0xE06D7363), unwinds the nested C++ frames with RtlUnwind exactly like
 * __CxxFrameHandler does, and resumes in the catch code with __builtin_longjmp.
 */
#include "thrown/CBBException.hpp"
#include "CS4ErrorException.hpp"
#include "engine/ExeFile.hpp"
#include "game/info/CInstallationInfo.hpp"
#include "msvc6.h"
#include "SystemInfo.hpp"
#include "util/Traces.hpp"
#include "winmain.hpp"
#include "startup.hpp"
#include "util/SAppGlobals.hpp"
#include "util/SSystemInfo.hpp"
#include "TestSwitches.hpp"
#include "util/MessageBox.hpp"
#include "engine/IEventEngine.hpp"
#include "resources/CTextManager.hpp"
#include "io/PackedEncoder.hpp"
#include "io/PackedDecoder.hpp"
#include "game/CGameStateHandler.hpp"
#include "io/CFileSystem.hpp"
#include "config/CConfigManager.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "util/Log.hpp"
#include "util/BoundedText.hpp"

enum CatchClause {
    CATCH_BAD_ALLOC,
    CATCH_BB_MEMORY,
    CATCH_INVALID_MAP,
    CATCH_S4_ERROR,
    CATCH_BB_EXCEPTION,
    CATCH_C_STRING,
    CATCH_COUNT
};

/* decorated type names, in catch-clause order */
static const char *const kCatchTypes[CATCH_COUNT] = {
    MSVC_TYPE_BAD_ALLOC,
    MSVC_TYPE_CBBMEMORYEXCEPTION,
    MSVC_TYPE_CS4INVALIDMAPEXCEPTION,
    MSVC_TYPE_CS4ERROREXCEPTION,
    MSVC_TYPE_CBBEXCEPTION,
    MSVC_TYPE_CHAR_POINTER, /* char* (".PBD": const char*) */
};

namespace msvc6 {
struct SehRegistration {
    SehRegistration *next;
    void            *handler;
};
}

using game::CGameStateHandler;
using msvc6::MsvcCatchableType;
using msvc6::MsvcCatchableTypeArray;
using msvc6::MsvcThrowInfo;
using msvc6::SehRegistration;

static void            *g_catchJmpBuf[5];
static int              g_caughtClause;
static char             g_caughtText[0x400];
static bool             g_caughtTextIsNull;

/* What __CxxFrameHandler's catch-clause search does: first clause whose type is one of the thrown object's catchable types. */
static int MatchCatchClause(const EXCEPTION_RECORD *rec, void **pCaught)
{
    if (rec->ExceptionCode != MSVC_CPP_EXCEPTION_CODE || rec->NumberParameters < 3 ||
        rec->ExceptionInformation[0] != MSVC_EH_MAGIC_VC6)
        return -1;
    void                *object    = (void *)rec->ExceptionInformation[1];
    const MsvcThrowInfo *throwInfo = (const MsvcThrowInfo *)rec->ExceptionInformation[2];
    if (throwInfo == NULL || object == NULL) /* "throw;" rethrow - not handled here */
        return -1;

    const MsvcCatchableTypeArray *types = throwInfo->pCatchableTypeArray;
    for (int clause = 0; clause < CATCH_COUNT; clause++) {
        for (int t = 0; t < types->nCatchableTypes; t++) {
            const MsvcCatchableType *ct   = types->arrayOfCatchableTypes[t];
            const char              *name = ct->pType->name;
            bool match = strcmp(name, kCatchTypes[clause]) == 0 ||
                         (clause == CATCH_C_STRING && strcmp(name, ".PBD") == 0);
            if (!match)
                continue;
            if (clause == CATCH_C_STRING)
                *pCaught = *(void **)object; /* the thrown value is the pointer */
            else
                *pCaught = Msvc_AdjustThis(object, &ct->thisDisplacement);
            return clause;
        }
    }
    return -1;
}

extern "C" EXCEPTION_DISPOSITION CC_CDECL S4R_WinMainCatchHandler(EXCEPTION_RECORD *rec, void *frame, CONTEXT *ctx, void *dispatcherContext)
{
    (void)ctx;
    (void)dispatcherContext;
    if (rec->ExceptionFlags & (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND))
        return ExceptionContinueSearch;

    void *caught = NULL;
    int   clause = MatchCatchClause(rec, &caught);
    if (clause < 0)
        return ExceptionContinueSearch;

    /* Take what the catch body needs from the exception object while it still exists. */
    memset(g_caughtText, 0, sizeof g_caughtText);
    g_caughtTextIsNull = false;
    if (clause == CATCH_S4_ERROR || clause == CATCH_BB_EXCEPTION) {
        /* char buf[0x400] = "Unknown error!"; e.GetErrorMessage(buf, sizeof buf); */
        util::CopyText(g_caughtText, "Unknown error!");
        if (clause == CATCH_S4_ERROR)
            static_cast<CS4ErrorException *>(caught)->CopyTextTo(g_caughtText, sizeof g_caughtText);
        else
            static_cast<CBBException *>(caught)->GetErrorMessage(g_caughtText, sizeof g_caughtText);
        g_caughtText[sizeof g_caughtText - 1] = '\0';
    } else if (clause == CATCH_C_STRING) {
        if (caught)
            lstrcpynA(g_caughtText, (const char *)caught, sizeof g_caughtText);
        else
            g_caughtTextIsNull = true;
    }
    g_caughtClause = clause;

    Seh_UnwindTo(frame, rec); /* destructors of everything between throw and WinMain */
    __builtin_longjmp(g_catchJmpBuf, 1);
}
__asm__(".safeseh _S4R_WinMainCatchHandler");

/* bodies of the six catch clauses; all end in "cleanup; return 0" */
static int RunCatchClause(int clause)
{
    static const char kOutOfMemory[] =
        "Fatal error: Not enough memory!\n\nPlease check your virtual memory settings and disk space!";
    char message[0x408];

    switch (clause) {
    case CATCH_BAD_ALLOC:
        BBSupportTracePrint(3, "EXCEPTION: Out of memory (bad_alloc)!");
        S4R_ShowFatalError(kOutOfMemory);
        break;
    case CATCH_BB_MEMORY:
        BBSupportTracePrint(3, "EXCEPTION: Out of memory!");
        S4R_ShowFatalError(kOutOfMemory);
        break;
    case CATCH_INVALID_MAP:
        BBSupportTracePrint(3, "EXCEPTION: Invalid map or save game!");
        S4R_ShowFatalError("Fatal error: Invalid map or save game!");
        break;
    case CATCH_S4_ERROR:
        BBSupportTracePrintF(3, "ERROR: %s", g_caughtText);
        S4R_ShowFatalError(g_caughtText);
        break;
    case CATCH_BB_EXCEPTION:
        BBSupportTracePrintF(3, "EXCEPTION: %s", g_caughtText);
        memset(message, 0, sizeof message);
        util::FormatText(message, "Fatal error: %s", g_caughtText);
        S4R_ShowFatalError(message);
        break;
    case CATCH_C_STRING: {
        const char *text = g_caughtTextIsNull ? "Unknown exception!" : g_caughtText;
        BBSupportTracePrintF(3, "UNINTENTIONAL EXCEPTION: %s", text);
        memset(message, 0, sizeof message);
        util::FormatText(message, "Fatal error: %s", text);
        S4R_ShowFatalError(message);
        break;
    }
    }
    CGameStateHandler::Cleanup();
    return 0;
}

namespace {

/* not in the original: a 1516 S4_Main.exe in an installation whose other files were not patched starts, but some screens (the end
   statistics) break. game.lib tells the two apart: its Adler-32, as the multiplayer join compares other files. The value is the
   one of the GOG and of the patched German Gold+ game.lib. */
void WarnIfOldGameData()
{
    constexpr uint32_t kGameLib1516 = 0x45F53E5F;
    const uint32_t checksum = game::info::CInstallationInfo::FileRoutine("game.lib", 1);
    if (checksum == kGameLib1516)
        return;
    S4R_Log("game.lib is not the one of 2.50.1516: checksum %08X, expected %08X", checksum, kGameLib1516);
    util::ShowMessage(nullptr,
                      "The game files in this folder are not those of version 2.50.1516 (game.lib differs), "
                      "for example of version 1508 or earlier. There may be incompatibilities, "
                      "such as a broken end statistics screen.\n\n"
                      "Please install the 2.50.1516 patch for the whole game, not only S4_Main.exe.",
                      "S4Rebuild: different game version", MB_ICONWARNING);
}

} /* namespace */

/* The part of WinMain inside the try block. */
static int WinMainTryBody(HINSTANCE hInstance)
{
    S4R_CreateEventEngine();
    if (engine::IEventEngine::Current() == NULL)
        return 0;

    int language = S4R_GetSystemLanguage();
    S4R_RegisterLibraries();
    resources::CTextManager::Current() = S4R_CreateTextManager(language);

    if (!::io::CFileSystem::Current()->StartupCheck(1)) {
        /* text 0x7B1 of the language table explains the failure */
        const char *text = resources::CTextManager::Current()->GetText(0x7B1);
        util::ShowMessage(NULL, text, "S4", MB_OK);
        CGameStateHandler::Cleanup();
        return 0;
    }
    if (resources::CTextManager::Current())
        delete resources::CTextManager::Current();
    resources::CTextManager::Current() = NULL;

    if (!S4R_RegisterWindowClass(hInstance)) {
        CGameStateHandler::Cleanup();
        return 0;
    }

    game::info::CInstallationInfo *const installationInfo = (&game::info::CInstallationInfo::Instance());
    util::SAppGlobals::DisplayValue0() = static_cast<int>(installationInfo->LoadStartupConfigs());
    util::SAppGlobals::DisplayValue1() = static_cast<int>(installationInfo->RunStartResources());
    util::SAppGlobals::DisplayValue2() = static_cast<int>(installationInfo->LoadStartupGfx());
    WarnIfOldGameData();

    S4R_RegisterConfigTables();
    S4R_ReadSettings();
    S4R_ApplyConfigOverrides();

    DWORD       style = ::config::CConfigManager::Fullscreen() ? WS_POPUP : WS_OVERLAPPEDWINDOW;
    const char *title = ::config::CConfigManager::Language() == 1 ? "Die Siedler IV" : "The Settlers IV";
    HWND hWnd = CreateWindowExA(0, "S4", title, style, 0, 0, ::config::CConfigManager::WindowWidth(), ::config::CConfigManager::WindowHeight(),
                                NULL, NULL, hInstance, NULL);
    if (hWnd == NULL) {
        CGameStateHandler::Cleanup();
        return 0;
    }
    util::SAppGlobals::MainWindow() = hWnd;
    if (::config::CConfigManager::Fullscreen()) {
        ShowWindow(hWnd, SW_HIDE);
        EnableWindow(NULL, FALSE);
    } else {
        ShowWindow(hWnd, SW_SHOWNORMAL);
    }

    if (!CGameStateHandler::Init()) {
        S4R_Trace("*** CGameStateHandler::Init() failed! ***");
        CGameStateHandler::Cleanup();
        return 0;
    }
    engine::IEventEngine::Current()->window = util::SAppGlobals::MainWindow();
    S4R_Log("initialization complete, entering main loop");
    S4R_TestSwitchLoop(); /* test builds only: the self-tests named by the environment (TestSwitches.hpp) */

    MSG msg; /* never filled: the loop pumps messages inside the event engine */
    memset(&msg, 0, sizeof msg);
    while (CGameStateHandler::Tick())
        CGameStateHandler::WaitWhileInMenus();

    if (::config::CConfigManager::Fullscreen())
        EnableWindow(NULL, TRUE);
    CGameStateHandler::Shutdown();
    S4R_FreeCommandLine();
    DeleteFileA("Crashinfo.txt");
    if (util::SAppGlobals::InstanceMutex())
        CloseHandle(util::SAppGlobals::InstanceMutex());
    S4R_Log("main loop left, normal exit");
    return (int)msg.wParam;
}

/* try { WinMainTryBody } catch (...six clauses...) */
static int __attribute__((noinline)) WinMainGuarded(HINSTANCE hInstance)
{
    volatile SehRegistration registration;

    if (__builtin_setjmp(g_catchJmpBuf)) {
        /* back from S4R_WinMainCatchHandler: nested frames are unwound, our record is on top */
        Seh_SetHead(registration.next);
        S4R_Log("caught C++ exception (clause %d): %s", g_caughtClause, g_caughtText);
        return RunCatchClause(g_caughtClause);
    }

    registration.handler = (void *)S4R_WinMainCatchHandler;
    registration.next    = (SehRegistration *)Seh_Head();
    Seh_SetHead((SehRegistration *)&registration);

    int result = WinMainTryBody(hInstance);

    Seh_SetHead(registration.next);
    return result;
}

/* 0x582800 */
int CC_STDCALL S4R_WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR cmdLine, int nShow)
{
    char  modulePath[MAX_PATH];
    char  drive[0x504], dir[MAX_PATH], fname[MAX_PATH], ext[MAX_PATH];
    char  startDir[0x400], nowDir[0x400];
    HKEY  hKey;
    DWORD valueType, valueSize;
    (void)hPrev;
    (void)cmdLine;
    (void)nShow;

    S4R_Log("rebuilt WinMain entered");

    /* single instance */
    util::SAppGlobals::InstanceMutex() = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, "S4.EXE");
    if (util::SAppGlobals::InstanceMutex()) {
        util::ShowMessage(NULL, "The Settlers IV is already running!\nDie Siedler IV l\xE4uft bereits!", "S4", MB_ICONWARNING);
        return 0;
    }
    util::SAppGlobals::InstanceMutex() = CreateMutexA(NULL, TRUE, "S4.EXE");

    crt_controlfp(0xA031F, 0x30F031F); /* 24-bit precision, truncating, all FP exceptions masked */
    crt_srand(timeGetTime());

    util::SAppGlobals::Instance() = hInstance;
    /* the game's exe, not the process's (S4Rebuild.exe): its version is the game's, and Gfx lies next to it */
    lstrcpynA(modulePath, engine::ExeFile::Path(), MAX_PATH);
    S4R_GetFileVersion(modulePath, &util::SAppGlobals::FileVersionMS(), &util::SAppGlobals::FileVersionLS());
    util::SAppGlobals::VersionMajor() = util::SAppGlobals::FileVersionMS() >> 16;
    util::SAppGlobals::VersionMinor() = util::SAppGlobals::FileVersionMS() & 0xFFFF;
    util::SAppGlobals::VersionBuild() = util::SAppGlobals::FileVersionLS() >> 16;
    memset(startDir, 0, sizeof startDir);
    memset(nowDir, 0, sizeof nowDir);

    /* find the data directory (the one containing "Gfx") */
    if (!S4R_IsDirectory("Gfx")) {
        crt_splitpath(modulePath, drive, dir, fname, ext);
        util::FormatText(fname, "%s%s", drive, dir);
        SetCurrentDirectoryA(fname);
    }
    GetCurrentDirectoryA(0x3FF, startDir);
    S4R_FixupWorkingDirectory();
    GetCurrentDirectoryA(0x3FF, nowDir);

    if (!S4R_IsDirectory("Gfx") &&
        RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\BlueByte\\Settlers4\\", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        valueSize = 0x104;
        if (RegQueryValueExA(hKey, "Path", NULL, &valueType, (BYTE *)drive, &valueSize) == ERROR_SUCCESS) {
            SetCurrentDirectoryA(drive);
            GetCurrentDirectoryA(0x3FF, startDir);
            S4R_FixupWorkingDirectory();
            GetCurrentDirectoryA(0x3FF, nowDir);
        }
        /* the original never closes hKey */
    }

    if (!S4R_IsDirectory("Gfx")) {
        BBSupportSetErrorHandlingMode(1);
        BBSupportOpenTraceFile(1, NULL);
        BBSupportTracePrint(3, "FATAL ERROR: Can't find data directory!");
        BBSupportTracePrint(3, "");
        BBSupportTracePrintF(3, "Current directory at start: %s", startDir);
        BBSupportTracePrintF(3, "Current directory now:      %s", nowDir);
        util::ShowMessage(NULL, "Can't find data directory!    \n", "The Settlers IV - Fatal error", MB_ICONERROR);
        return 0;
    }
    if (!S4R_IsDirectory("Config"))
        CreateDirectoryA("Config", NULL);
    if (!S4R_IsDirectory("Save"))
        CreateDirectoryA("Save", NULL);

    S4R_ShowVersionTxt();

    /* logging and crash handling */
    BBSupportSetErrorHandlingMode(0);
    BBSupportSmartOpenTraceFile(NULL, NULL);
    int dbgHelpResult = BBSupportLoadDbgHelpDll(1);
    BBSupportActivateUnhandledExceptionFilter();
    BBSupportActivateNewHandler();
    BBSupportActivateDbgReportHook();

    S4R_FormatModuleBuildDate(util::SAppGlobals::BuildDate(), 16, hInstance);
    crt_snprintf(util::SAppGlobals::VersionString(), 100, "%s V%u.%02u.%04u (%s build%s%s)", "The Settlers IV",
                 util::SAppGlobals::VersionMajor(), util::SAppGlobals::VersionMinor(), util::SAppGlobals::VersionBuild(), "Production",
                 util::SAppGlobals::BuildDate()[0] ? " " : "", util::SAppGlobals::BuildDate());
    BBSupportTracePrint(1, "");
    BBSupportTracePrint(1, util::SAppGlobals::VersionString());
    BBSupportTracePrint(1, "");
    BBSupportTraceDumpModules();
    const char *buildKind = BBSupportIsDevelopmentMachine() ? "d" : "e";
    BBSupportTracePrintF(1, "BB_Support version %s%s.", BBSupportDllVersionString(), buildKind);
    BBSupportTracePrintF(1, "LoadDbgHelpDll() returned %i.", dbgHelpResult);
    BBSupportTracePrintF(1, "UploadDir: %s", util::SAppGlobals::SerialNumber());

    char  computerName[16] = {'?'};
    DWORD computerNameSize = sizeof computerName;
    GetComputerNameA(computerName, &computerNameSize);
    BBSupportTracePrintF(0, "Current directory is: \"\\\\%s\\%s\".", computerName, nowDir);

    S4R_Log("version: %s, data directory: %s", util::SAppGlobals::VersionString(), nowDir);

    /* (the original constructs a stack object with vtable 0x5D6FE0 here; it only matters during unwinding) */
    S4R_ReadSerialNumber();
    S4R_ParseCommandLine(false);
    if (!S4R_CheckSystem(true)) {
        CGameStateHandler::Cleanup();
        return 0;
    }
    if (util::SSystemInfo::HasMMX() != 1) {
        util::ShowMessage(NULL,
                    "The Settlers IV needs a CPU with MMX instruction set!\n"
                    "Die Siedler IV ben\xF6tigt einen MMX-kompatiblen Hauptprozessor!",
                    "S4", MB_ICONWARNING);
        CGameStateHandler::Cleanup();
        return 0;
    }
    S4R_ClearReadOnlyGfxFiles();

    return WinMainGuarded(hInstance);
}
