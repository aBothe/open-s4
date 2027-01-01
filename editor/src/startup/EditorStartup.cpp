/* EditorStartup.cpp - the entry of S4Editor.exe (0x405900, a WinMain), see EditorStartup.hpp.
 * The listing's stack offsets are named locals here. Each step names the listing address it follows (for example "0x405B34").
 * The error exits of the listing are three kinds: a message box only (0x40642E, 0x40641D); a message box and the release of the
 * language module (0x405A7C, 0x405A89, 0x405C0C); and a message box, the release of the mutex and of the language module
 * (0x405BE6, 0x405C5E, 0x405E01). They are ShowErrorBox, ShowLoadedMessage and FailWithMessage below. */
#include "startup/EditorStartup.hpp"

#include <stdio.h>
#include <string.h>

#include <commctrl.h>
#include <windows.h>
#include <winver.h>

#include "Original.hpp"
#include "VisualStyles.hpp"
#include "WindowMessage.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "editing/EditingRegistryRecord.hpp"
#include "files/ArchiveEntryPoints.hpp"
#include "gfx/GfxManager.hpp"
#include "gfx/GfxRenderConfiguration.hpp"
#include "gfx/GfxRenderGlobals.hpp"
#include "mainwindow/StartupNotice.hpp"
#include "mainwindow/WindowLayout.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeFunctions.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ViewAndFileCommand.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "settings/EditorSettings.hpp"
#include "startup/EditorStartupGlobals.hpp"
#include "startup/StartupGfxManagerObject.hpp"
#include "startup/StartupGfxOptions.hpp"
#include "tools/MapData.hpp"
#include "imports/GfxEngineImports.hpp"
#include "imports/BBSupportImports.hpp"
#include "util/BoundedText.hpp"

namespace editor::startup {

using mainwindow::GfxEngineObject;
using mainwindow::GfxManagerInstance;
using mainwindow::LanguageModule;
using mainwindow::MessageCaptionBuffer;
using mainwindow::MessageTextBuffer;
using mainwindow::SaveCommandWindow;

namespace {


/* import slots (the IAT entries of S4Editor.exe) of GfxEngine.dll and BB_Support.dll */

constexpr UINT kErrorBoxFlags = 0x2010;                       /* MB_ICONERROR | MB_TASKMODAL */
constexpr uint32_t kGfxManagerBytes = 0xC10;
constexpr uint32_t kGfxEngineBytes = 0x28;
constexpr int32_t kGfxModeWithFlag = 2;                       /* GetGfxMode result that sets the constructor's flag */
constexpr DWORD kCommonControlsClasses = 0x4FF;               /* INITCOMMONCONTROLSEX::dwICC of the original */
constexpr DWORD kVersionInfoBytes = 0x94;                     /* sizeof(OSVERSIONINFOA) */
constexpr WPARAM kOpenCommandLineMap = 0x6B;                  /* wParam of WM_COMMAND to a running editor (guess) */
constexpr int32_t kCenteredSize = 0x80;                       /* CenterViewOnMapIndices(0x80, 0x80) when no map opens */
constexpr int32_t kMainWindowMaximizedShow = 3;               /* SW_SHOWMAXIMIZED */
constexpr int32_t kMainWindowNormalShow = 1;                  /* SW_SHOWNORMAL */
constexpr DWORD kMainWindowStyle = 0x2CF0000;                 /* WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN */
constexpr int32_t kAcceleratorTableId = 0x8F;
constexpr char kBatchModeCharacter = '!';
constexpr uint32_t kEngineVersionExpected = 0xE5;
constexpr uint32_t kBbSupportVersionExpected = 0x145;

/* the reload callback type of the engine (P6GPAXH_N0: void * stdcall (int, bool, bool)) */
using ReloadCallback = void *(CC_STDCALL *)(int32_t, bool, bool);
using ConstructorFunction = void *(CC_THISCALL *)(void *);
using DestructorFunction = void(CC_THISCALL *)(void *);
using VersionFunction = uint32_t(CC_STDCALL *)();
using SetCameraModeFunction = void(CC_STDCALL *)(void *engine, int32_t mode);
using SetTickCounterFunction = void(CC_STDCALL *)(void *engine, uint32_t *counter);
using InitEngineFunction = bool(CC_STDCALL *)(void *engine, gfx::GfxRenderConfiguration configuration, bool windowed,
                                              int32_t *firstOutput, int32_t *secondOutput, int32_t *thirdOutput);
using SetVisibilityFunction = bool(CC_STDCALL *)(void *engine, int32_t surface, bool visible);
using GetGfxModeFunction = int32_t(CC_STDCALL *)(void *engine);
using SetReloadCallbackFunction = void(CC_STDCALL *)(void *engine, ReloadCallback callback);
using RebuildRenderEnvironmentFunction = bool(CC_STDCALL *)(void *engine, gfx::GfxRenderConfiguration configuration);
using TraceFileFunction = void(CC_STDCALL *)(int32_t enable, const char *path);
using GfxManagerConstructorFunction = GfxManager *(CC_THISCALL *)(void *block, int32_t flag, int32_t one);
using GfxManagerDestructorFunction = void(CC_THISCALL *)(GfxManager *manager);
using AllocateFunction = void *(CC_CDECL *)(uint32_t byteCount);

void *Allocate(uint32_t byteCount) { return malloc(byteCount); }

void Free(void *block) { free(block); }

/* the language DLL of the hybrid (0x46CE6C) is freed and cleared (0x405C0C and the other exits). The standalone's module is the
 * exe itself: it is only cleared. */
void ReleaseLanguageModule()
{
    HINSTANCE languageModule = LanguageModule();
    if (languageModule != nullptr && !OwnResourceModule())
        FreeLibrary(languageModule);
    LanguageModule() = nullptr;
}

/* The language of this thread is English (the one language of the standalone): its locale (LoadStringA takes the strings of the
 * locale's language) and its UI language (the lookup of dialogs and menus without a language). SetThreadUILanguage is Windows
 * Vista and later: looked up by name. */
void UseEnglishOnThisThread()
{
    using SetThreadUILanguageFunction = LANGID(WINAPI *)(LANGID);
    const LANGID english = 0x0409; /* LANG_ENGLISH, SUBLANG_ENGLISH_US: editor\resources\LngSat00.rc */
    SetThreadLocale(MAKELCID(english, SORT_DEFAULT));
    const HMODULE kernel = GetModuleHandleA("kernel32.dll");
    const FARPROC setter = kernel != nullptr ? GetProcAddress(kernel, "SetThreadUILanguage") : nullptr;
    if (setter != nullptr)
        reinterpret_cast<SetThreadUILanguageFunction>(setter)(english);
}

/* the message box of an error text and caption of the exe's own strings (0x40641D, 0x405986, 0x405E01 tail) */
void ShowErrorBox(const char *text, const char *caption)
{
    MessageBoxA(nullptr, text, caption, kErrorBoxFlags);
}

/* 0x408660 with the ids (messageId, 2, 0), then the message box of the two buffers (0x405A7C, 0x4059C7, 0x405E01) */
void ShowLoadedMessage(uint32_t messageId)
{
    mainwindow::LoadTextBuffers(messageId, 2, 0);
    MessageBoxA(nullptr, MessageTextBuffer(), MessageCaptionBuffer(), kErrorBoxFlags);
}

/* the error exit that holds the mutex: the message, the mutex release, the language module (0x405BE6, 0x405C5E, 0x405E01) */
int32_t FailWithMessage(uint32_t messageId, HANDLE mutex)
{
    ShowLoadedMessage(messageId);
    ReleaseMutex(mutex);
    ReleaseLanguageModule();
    return 0;
}

/* the GfxManager (0x48DB10) and the GfxEngine (0x46CE60) are destroyed and freed; the globals are not cleared (0x406055,
 * 0x40605F and 0x40637F of the listing). */
void DisposeGraphics()
{
    GfxManager *manager = GfxManagerInstance();
    if (manager != nullptr) {
        startup::S4R_GfxManager_Destruct(manager);
        Free(manager);
    }
    void *engine = GfxEngineObject();
    if (engine != nullptr) {
        ::editor::imports::gfxengine::IGfxEngineDestructor()(engine);
        Free(engine);
    }
}

/* 0x405C0C and 0x4063D2: another editor runs already. Its window gets the map of the command line as WM_COMMAND (wParam
 * kOpenCommandLineMap), and this copy leaves. */
int32_t ForwardToRunningEditor(char *commandLine)
{
    HWND window = FindWindowA(FirstWindowClassBuffer(), nullptr);
    if (window == nullptr) {
        ReleaseLanguageModule();
        return 0;
    }
    SetForegroundWindow(window);
    if (strlen(commandLine) != 0)
        SendMessageA(window, WindowMessage::Command, kOpenCommandLineMap, reinterpret_cast<LPARAM>(commandLine));
    ReleaseLanguageModule();
    return 0;
}

} // namespace

bool &OwnResourceModule()
{
    static bool own = false;
    return own;
}

/* the body of 0x405900: see EditorWinMain */
static int32_t RunEditor(HINSTANCE instance, HINSTANCE previousInstance, char *commandLine, int32_t showCommand)
{
    (void)instance;
    (void)showCommand;

    EnableVisualStyles();                     /* not in the original: common controls 6 */

    char pathBuffer[0x20A];                   /* 0x144: the module file name, then the DLL name, then the version file name */
    char windowTitle[0xF8];                   /* 0x4C: the title of the main window */
    MSG message;                              /* 0x30: the message loop; the result is message.wParam */
    INITCOMMONCONTROLSEX controls;            /* 0x28 */
    OSVERSIONINFOA versionInfo;               /* 0xB0 */
    WIN32_FIND_DATAA findData;                /* the find data of the map on the command line */
    editing::RegistryRecord registryPrimary;  /* 0x350: the registry values; EditorSettings views the same bytes */
    editing::RegistryRecord registryDemo;     /* 0xE7C: the values of the source map folder */

    settings::EditorSettings *primarySettings = reinterpret_cast<settings::EditorSettings *>(&registryPrimary);
    settings::EditorSettings *demoSettings = reinterpret_cast<settings::EditorSettings *>(&registryDemo);

    /* 0x405900-0x40593B: the registry value names, and the probe that the editor's registry values exist */
    primarySettings->CopyDefaultRegistryNames();
    if (!primarySettings->ProbeEditorRegistry()) {
        ShowErrorBox("S4 Editor was not installed properly!\r\nDer Siedler IV Editor wurde nicht richtig installiert!", "Error:");
        return 0;
    }

    /* 0x40593B-0x405986: the language module "<editor path>LngSat<number>.dll" */
    const uint32_t languageNumber = editing::S4R_RegistryRecord_ReadDwordValue(&registryPrimary);           /* 0x42A1F0 */
    const char *languagePath = reinterpret_cast<const char *>(editing::S4R_RegistryRecord_ReadTextValue514(&registryPrimary)); /* 0x42A0A0 */
    util::FormatText(pathBuffer, "%sLngSat%02d.dll", languagePath, static_cast<int>(languageNumber));
    /* the hybrid: the language DLL holds the texts and the artwork. The standalone takes no file of the game: its own module
     * holds the texts (English, editor\resources\LngSat00.rc) and it has no artwork left */
    if (OwnResourceModule()) {
        UseEnglishOnThisThread();
        LanguageModule() = GetModuleHandleA(nullptr);
    } else {
        LanguageModule() = LoadLibraryA(pathBuffer);
        if (LanguageModule() == nullptr) {
            ShowErrorBox("The requested language is not available!\r\nDie gew\xFCnschte Sprache ist nicht verf\xFCgbar!", "Error:");
            return 0;
        }
    }

    /* 0x40599B-0x4059E4: GfxEngine.dll must be version 0xE5 and BB_Support.dll version 0x145 */
    if (::editor::imports::gfxengine::GetGfxInterfaceVersion()() != kEngineVersionExpected) {
        ShowLoadedMessage(0x209);
        return 0;
    }
    if (::editor::imports::bbsupport::DllVersion()() != kBbSupportVersionExpected) {
        ShowLoadedMessage(0x20A);
        return 0;
    }

    /* 0x4059E4-0x405A28: the Windows version; NT 4 sets the flag */
    memset(&versionInfo, 0, kVersionInfoBytes);
    versionInfo.dwOSVersionInfoSize = kVersionInfoBytes;
    GetVersionExA(&versionInfo);
    if (versionInfo.dwPlatformId == VER_PLATFORM_WIN32_NT && versionInfo.dwMajorVersion == 4)
        WindowsNt4Flag() = 1;

    /* 0x405A28-0x405B34: the version of this exe, shown in the title (VERSION.dll) */
    HMODULE module = GetModuleHandleA(nullptr);
    if (module != nullptr && GetModuleFileNameA(module, pathBuffer, sizeof pathBuffer) != 0) {
        DWORD versionHandle = 0;                                                        /* 0x405A60: written by the call */
        const DWORD versionSize = GetFileVersionInfoSizeA(pathBuffer, &versionHandle);  /* 0x42D63C */
        void *versionBlock = Allocate(versionSize);                                     /* 0x405A6E */
        if (versionBlock == nullptr) {
            ShowLoadedMessage(7);                                                       /* 0x405A7C */
            ReleaseLanguageModule();
            return 0;
        }
        if (versionSize != 0 && GetFileVersionInfoA(pathBuffer, 0, versionSize, versionBlock) != 0) { /* 0x405AC8, 0x42D636 */
            void *fixedInfo = nullptr;                                                  /* 0x405AF4: the pointer VerQueryValueA sets */
            UINT fixedLength = versionSize;                                             /* 0x405AEC: the length it sets */
            if (VerQueryValueA(versionBlock, "\\", &fixedInfo, &fixedLength) != 0) {    /* 0x42D630 */
                const uint32_t *fixedWords = static_cast<const uint32_t *>(fixedInfo);  /* +8: FileVersionMS, +0xC: FileVersionLS */
                const uint32_t mostSignificant = fixedWords[2];
                const uint32_t leastSignificant = fixedWords[3];
                util::FormatText(VersionTextBuffer(), kVersionTextBufferBytes, " Version %d.%d.%d", static_cast<int>(mostSignificant >> 16),
                        static_cast<int>(mostSignificant & 0xFFFF), static_cast<int>(leastSignificant >> 16));
            }
        }
        Free(versionBlock);                                                             /* 0x405B2B */
    }

    /* 0x405B34-0x405B7B: the application name (string 0x189) and the child frame class name */
    mainwindow::LoadTextBuffers(0x189, 0, 0);
    util::CopyText(FirstWindowClassBuffer(), MessageTextBuffer(), kFirstWindowClassBufferBytes);
    util::FormatText(SecondWindowClassBuffer(), ::editor::application::kSecondWindowClassBufferBytes, "%sChildFrame", FirstWindowClassBuffer());

    /* 0x405B7E-0x405BAC: the mutex that keeps one editor running */
    HANDLE mutex = CreateMutexA(nullptr, TRUE, "S4EDMOBB0106UNI6");
    const DWORD mutexError = GetLastError();
    if (mutex == nullptr || mutexError == ERROR_ALREADY_EXISTS || mutexError == ERROR_INVALID_HANDLE)
        return ForwardToRunningEditor(commandLine);                                     /* 0x4063D2 */

    /* 0x405BB5-0x405C39: the user settings, then the registry probe again */
    mainwindow::LoadUserSettings(&mainwindow::UserSettings());
    primarySettings->CopyDefaultRegistryNames();
    if (!primarySettings->ProbeEditorRegistry())
        return FailWithMessage(0x196, mutex);                                           /* 0x405BDE */

    /* 0x405C39-0x405C56: the working directory from the registry */
    const char *workingDirectory = reinterpret_cast<const char *>(editing::S4R_RegistryRecord_ReadTextValue618(&registryPrimary));
    if (workingDirectory != nullptr && SetCurrentDirectoryA(workingDirectory) == FALSE)
        return FailWithMessage(0x196, mutex);                                           /* 0x405C56 */

    /* 0x405CAC-0x405D52: the default map "576_Demo.edm" gets the source map folder of the registry in front of its name */
    if (strcmp(DefaultMapFileBuffer(), "576_Demo.edm") == 0) {
        demoSettings->CopyDefaultRegistryNames();                                       /* 0x429E00 on the second record */
        const char *sourceMapDirectory =
            reinterpret_cast<const char *>(editing::S4R_RegistryRecord_ReadTextValue30C(&registryDemo)); /* 0x42A2E0 */
        if (sourceMapDirectory == nullptr)
            return FailWithMessage(0x196, mutex);                                       /* 0x405C56 */
        util::CopyText(DefaultMapFileBuffer(), sourceMapDirectory, kDefaultMapFileBufferBytes);
        util::AppendText(DefaultMapFileBuffer(), "576_Demo.edm", kDefaultMapFileBufferBytes);
    }

    /* 0x405D52-0x405D6E: the trace file of BB_Support; the command line's '!' sets the batch flag */
    ::editor::imports::bbsupport::OpenTraceFile()(1, nullptr);
    if (commandLine[0] == kBatchModeCharacter)                                          /* 0x405D5B */
        BatchModeFlag() = 1;

    /* 0x405D6E-0x405D9A: the common controls */
    controls.dwSize = sizeof controls;
    controls.dwICC = kCommonControlsClasses;
    if (InitCommonControlsEx(&controls) == FALSE)
        return FailWithMessage(0x199, mutex);                                           /* 0x405D8D */

    /* 0x405D9A-0x405DD0: the display must have the raster capabilities 1, 8 and 0x200 (RASTERCAPS) */
    HDC screen = GetWindowDC(nullptr);
    const int32_t rasterCapabilities = GetDeviceCaps(screen, 0x26);
    ReleaseDC(nullptr, screen);
    if ((rasterCapabilities & 1) == 0 || (rasterCapabilities & 8) == 0 || (rasterCapabilities & 0x200) == 0)
        return FailWithMessage(0x18D, mutex);                                           /* 0x4063C5 */

    /* 0x405DD3-0x405E01: the archives game.lib and gfx.lib, then the map data */
    editor::MountLibrary(ArchiveObject(), nullptr, "game.lib", 0);
    editor::MountLibrary(ArchiveObject(), nullptr, "gfx.lib", 0);
    if (tools::MapData::Create() == 0)
        return FailWithMessage(1, mutex);                                               /* 0x405DFC */

    /* 0x405E4F-0x405E69: the GfxEngine object (0x28 bytes); its constructor returns the object */
    void *engineBlock = Allocate(kGfxEngineBytes);
    void *engine = nullptr;
    if (engineBlock != nullptr)
        engine = ::editor::imports::gfxengine::IGfxEngineConstructor()(engineBlock);
    GfxEngineObject() = engine;

    /* 0x405E76-0x405F26: the camera, the tick counter, the edition and InitEngine's three outputs */
    int32_t firstOutput = 0;
    int32_t secondOutput = 0;
    int32_t thirdOutput = 0;
    if (engine != nullptr) {
        ::editor::imports::gfxengine::SetCameraMode()(engine, 1);
        if (BatchModeFlag() == 0) {
            ::editor::imports::gfxengine::SetTickCounterAddress()(engine, &GfxTickCounter()); /* 0x405E91 */
            application::SetEditionLetter(EditionNumber());                             /* 0x405EA3 */
            ::editor::imports::gfxengine::InitEngine()(engine, gfx::RenderConfiguration(), true,
                                                                  &firstOutput, &secondOutput, &thirdOutput);
            /* 0x405EE0-0x405EF9: a second output of 0 sets the fallback mode to 1, else the mode stays */
            int32_t fallbackMode = 0;
            if (secondOutput == 0) {
                EngineFallbackMode() = 1;
                fallbackMode = 1;
            } else {
                fallbackMode = EngineFallbackMode();
            }
            /* 0x405EFD: a third output of 0 sets the fallback mode to 3 */
            if (thirdOutput == 0) {
                EngineFallbackMode() = 3;
                fallbackMode = 3;
            }
            /* 0x405F0B: the edition number is lowered to the fallback mode (signed comparison) */
            int32_t edition = EditionNumber();
            if (edition > fallbackMode) {
                edition = fallbackMode;
                EditionNumber() = edition;
            }
            application::SetEditionLetter(edition);
        } else {
            secondOutput = 0;                                                           /* 0x405E88 */
        }
    }

    /* 0x405F28-0x405F36: without an engine, or with a first output (nonzero: failed), the editor needs the batch mode */
    if (engine == nullptr || firstOutput != 0) {
        if (BatchModeFlag() == 0)
            return FailWithMessage(0x201, mutex);                                       /* 0x405F43 */
    } else if (BatchModeFlag() == 0) {
        /* 0x405F50-0x40602F: the GfxManager of the engine's mode (0xC10 bytes) */
        GfxManager *manager = nullptr;
        void *managerBlock = Allocate(kGfxManagerBytes);                                /* 0x405F5D */
        if (managerBlock != nullptr) {
            const int32_t gfxMode = ::editor::imports::gfxengine::GetGfxMode()(GfxEngineObject()); /* 0x405F79 */
            const int32_t withFlag = gfxMode == kGfxModeWithFlag ? 1 : 0;
            manager = reinterpret_cast<GfxManager *>(startup::S4R_GfxManager_Construct(managerBlock, withFlag, 1));
        }
        GfxManagerInstance() = manager;                                                 /* 0x405F91 */
        if (manager == nullptr)
            return FailWithMessage(0x201, mutex);                                       /* 0x405F9B */
        if (!mainwindow::RecreateGfxManager()) {                                        /* 0x405FA7 */
            GfxManager *failed = GfxManagerInstance();                                  /* 0x405FB0 */
            if (failed != nullptr) {
                startup::S4R_GfxManager_Destruct(failed);
                Free(failed);
            }
            GfxManagerInstance() = nullptr;                                             /* 0x405FCA */
            return FailWithMessage(0x206, mutex);
        }
        /* 0x405FDD-0x40601F: the reload callback and the render environment */
        ::editor::imports::gfxengine::SetReloadCallback()(
            GfxEngineObject(), reinterpret_cast<ReloadCallback>(startup::S4R_ApplyStartupGfxOptions));
        if (!::editor::imports::gfxengine::RebuildRenderEnvironment()(
                GfxEngineObject(), gfx::RenderConfiguration()))
            return FailWithMessage(0x201, mutex);                                       /* 0x405BE6 */
        ::editor::imports::gfxengine::SetVisibilityOfGuiSurface()(GfxEngineObject(), 0, true); /* 0x406024 */
    }

    /* 0x406031-0x40604E: the window classes, unless another instance of the program was started (hPrevInstance) */
    if (previousInstance == nullptr) {
        if (static_cast<uint16_t>(application::RegisterEditorWindowClasses(LanguageModule())) == 0) { /* 0x406450 */
            ReleaseMutex(mutex);                                                        /* 0x40604E */
            DisposeGraphics();
            ReleaseLanguageModule();
            return 0;
        }
    }

    /* 0x406093-0x4060D4: the main window, at the position and size of the user settings */
    const auto &settingsBlock = mainwindow::UserSettings();
    HWND mainWindow = CreateWindowExA(0, FirstWindowClassBuffer(), FirstWindowClassBuffer(), kMainWindowStyle,
                                      settingsBlock.mainWindowLeft, settingsBlock.mainWindowTop,
                                      settingsBlock.mainWindowWidth, settingsBlock.mainWindowHeight,
                                      nullptr, nullptr, LanguageModule(), nullptr);
    SaveCommandWindow() = mainWindow;
    if (mainWindow == nullptr) {
        ReleaseMutex(mutex);                                                            /* 0x4060D6 */
        UnregisterClassA(FirstWindowClassBuffer(), LanguageModule());
        UnregisterClassA(SecondWindowClassBuffer(), LanguageModule());
        DisposeGraphics();
        ReleaseLanguageModule();
        return 0;
    }

    /* 0x40611B-0x4061FB: the title is "<name> - [<string 3>]", then the window is shown */
    util::CopyText(windowTitle, FirstWindowClassBuffer());
    util::AppendText(windowTitle, " - [");
    mainwindow::LoadTextBuffers(3, 0, 0);
    util::AppendText(windowTitle, MessageTextBuffer());
    util::AppendText(windowTitle, "]");
    SetWindowTextA(mainWindow, windowTitle);
    if (OwnResourceModule()) {
        /* the window appears at its final place: arranged while hidden, and once more shown, when the system tells the
         * real frame widths. The text stays until the first picture of the map covers it (loading takes a while). */
        mainwindow::WindowLayout::Arrange(mainWindow);
        mainwindow::StartupNotice::Pending() = true;
        ShowWindow(mainWindow, kMainWindowNormalShow);
        mainwindow::WindowLayout::Arrange(mainWindow);
        UpdateWindow(mainWindow);
    } else {
        ShowWindow(mainWindow, settingsBlock.mainWindowMaximized != 0 ? kMainWindowMaximizedShow : kMainWindowNormalShow);
    }

    /* 0x406209-0x406224: the accelerator table of the language module */
    HACCEL accelerators = LoadAcceleratorsA(LanguageModule(), MAKEINTRESOURCEA(kAcceleratorTableId));

    /* 0x406228-0x4062C4: a map on the command line is posted to the window; otherwise the view is centred */
    bool openedMap = false;
    char *mapPath = commandLine;
    if (mapPath != nullptr && mapPath[0] != 0) {
        if (mapPath[0] == kBatchModeCharacter) {                                        /* 0x40623A */
            BatchModeFlag() = 1;
            ++mapPath;
        }
        const HANDLE findHandle = FindFirstFileA(mapPath, &findData);                   /* 0x406260 */
        if (findHandle != INVALID_HANDLE_VALUE && strlen(mapPath) <= 0x104) {          /* 0x406274 */
            util::CopyText(OpenMapPathBuffer(), mapPath, kOpenMapPathBufferBytes);                                       /* 0x406292 */
            PostMessageA(SaveCommandWindow(), WindowMessage::Command,
                         static_cast<WPARAM>(mainwindow::ViewAndFileCommand::OpenPendingMap), 0); /* 0x4062B1 */
            openedMap = true;
        }
        FindClose(findHandle);                                                          /* 0x4062B9: also for an invalid handle */
    }
    if (!openedMap)
        application::CenterViewOnMapIndices(kCenteredSize, kCenteredSize);             /* 0x4062C4 */

    /* 0x4062D6-0x406331: the message loop; GetMessageA returns 0 at WM_QUIT */
    /* not in the original: Windows hands out WM_TIMER only when no other message waits. A mouse move draws a whole frame
     * here and waits for the screen, so moves keep waiting and the animations (drawn by the timer) would stand still while
     * the mouse moves. A timer message that is due is therefore also taken out between the others. */
    constexpr DWORD kTimerPeriod = 0x28; /* the period of the main window's timer */
    DWORD lastTimer = GetTickCount();
    while (GetMessageA(&message, nullptr, 0, 0) != 0) {
        const bool timerMessage = message.message == WM_TIMER;
        if (TranslateAcceleratorA(message.hwnd, accelerators, &message) == 0) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        if (timerMessage) {
            lastTimer = GetTickCount();
        } else if (GetTickCount() - lastTimer >= kTimerPeriod) {
            lastTimer = GetTickCount();
            MSG timer;
            if (PeekMessageA(&timer, nullptr, WM_TIMER, WM_TIMER, PM_REMOVE) != 0) {
                /* PeekMessage returns WM_QUIT whatever the filter: it goes back into the queue */
                if (timer.message == WM_QUIT)
                    PostQuitMessage(static_cast<int>(timer.wParam));
                else
                    DispatchMessageA(&timer);
            }
        }
    }

    /* 0x406333-0x4063B4: the exit: mutex, window classes, graphics, language module; the result is the message's wParam */
    ReleaseMutex(mutex);
    UnregisterClassA(FirstWindowClassBuffer(), LanguageModule());
    UnregisterClassA(SecondWindowClassBuffer(), LanguageModule());
    DisposeGraphics();
    ReleaseLanguageModule();
    return static_cast<int32_t>(message.wParam);
}

/* 0x405900 (stdcall, four stack arguments; ret 0x10; returns the wParam of the last message, or 0). The blocks follow the
 * listing in order. The instance and the show command are never read by the listing. The moved data of the exe (see
 * data/MovedData.hpp) is switched to the DLL's copy before the first line and copied back when the editor has ended, so
 * the exit code of the exe (atexit, the C runtime) runs on the exe's own memory. */
int32_t CC_STDCALL EditorWinMain(HINSTANCE instance, HINSTANCE previousInstance, char *commandLine, int32_t showCommand)
{
    data::MovedData::Switch();
    const int32_t result = RunEditor(instance, previousInstance, commandLine, showCommand);
    data::MovedData::SwitchBack();
    return result;
}

} // namespace editor::startup
