/**
 * @file startup.cpp
 * @brief Helpers called by WinMain during start-up
 * @details
 *   Version and data directory, command line, system check, event engine, language, window class and config tables.
 */

/*
 * startup.cpp - helper functions used by WinMain during game start-up.
 * Every function documents the original address it replaces.
 */
#include "io/FileLookup.hpp"
#include "s4.h"
#include "util/SAppGlobals.hpp"
#include "util/SCommandLine.hpp"
#include "util/SSystemInfo.hpp"
#include "util/GameHeap.hpp"
#include "util/MessageBox.hpp"
#include "config/CConfigManager.hpp"
#include "engine/IEventEngine.hpp"
#include "resources/CTextManager.hpp"
#include "engine/IGuiEngine.hpp"
#include "io/CFile.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/net/NetLog.hpp"
#include "startup.hpp"

using engine::IEventEngine;
using msvc6::MsvcTm;
using resources::CTextManager;
using msvc6::CatchTypeFrame;
#include "io/archive/CLibraryArchive.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "config/ConfigTableEntry.hpp"

using config::ConfigTableEntry;

/* the 15 static configuration tables the exe registers at start-up (0x5DC720 to 0x5E8588 and 0x5F4E90 in the exe) */
#include "startup/StaticConfigTables.inc"

/* 0x4f69b0 - printf-style trace into the BB_Support log (called from ~270 places) */
void CC_CDECL S4R_Trace(const char *fmt, ...)
{
    char buf[0x800];
    va_list ap;
    va_start(ap, fmt);
    crt_vsnprintf(buf, sizeof buf - 1, fmt, ap);
    va_end(ap);
    buf[sizeof buf - 1] = '\0'; /* not in the original: _vsnprintf does not terminate on overflow */
    game::net::NetLog::Trace(buf);
    BBSupportTracePrint(0, buf);
}

/* 0x47fa70 - leveled printf-style trace: the text always goes to the BB_Support log (category 1); level 0 stops there,
 * a null format does nothing. Level 1 and up also show it on the message line (CTextMsgHandler::ShowText, 0x4f5b10), with force set from level 2. */
extern "C" void CC_CDECL S4R_TraceLevel(int level, const char *fmt, ...)
{
    if (!fmt)
        return;
    char buf[0x800];
    va_list ap;
    va_start(ap, fmt);
    crt_vsnprintf(buf, sizeof buf - 1, fmt, ap);
    va_end(ap);
    buf[sizeof buf - 1] = '\0';
    game::net::NetLog::Trace(buf);
    BBSupportTracePrint(1, buf);
    const uint32_t uLevel = static_cast<uint32_t>(level); /* the original compares unsigned (jb / setae) */
    if (uLevel < 1)
        return;
    game::CTextMsgHandler::ShowText(buf, 0, 0, 0, uLevel >= 2 ? 1 : 0);
}

/* 0x583710 - read FILEVERSION of a module (custom __fastcall: ecx=path, edx=pMS, [esp+4]=pLS) */
bool CC_FASTCALL S4R_GetFileVersion(const char *path, DWORD *pMS, DWORD *pLS)
{
    bool  ok = false;
    DWORD handle;
    DWORD size = GetFileVersionInfoSizeA(path, &handle);
    if (size == 0)
        return false;

    void *data = crt_malloc(size);
    VS_FIXEDFILEINFO *ffi;
    UINT len;
    if (GetFileVersionInfoA(path, handle, size, data) &&
        VerQueryValueA(data, "\\", (void **)&ffi, &len)) {
        if (pMS) *pMS = ffi->dwFileVersionMS;
        if (pLS) *pLS = ffi->dwFileVersionLS;
        ok = true;
    }
    crt_free(data);
    return ok;
}

/* 0x5836e0 */
bool CC_CDECL S4R_IsDirectory(const char *path)
{
    if (path == NULL || *path == '\0')
        return false;
    DWORD attr = GetFileAttributesA(path);
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

static bool EndsWithI(const char *s, size_t len, const char *suffix, size_t suffixLen)
{
    return crt_stricmp(suffix, s + len - suffixLen) == 0;
}

/*
 * 0x583500 - when started from a build-output folder ("\exe", "\_release", ...)
 * step up to the folder above it, and from "...\s4_main" jump to "..\s4_data".
 * For the retail layout this moves "<game>\Exe" to "<game>".
 */
void CC_CDECL S4R_FixupWorkingDirectory()
{
    char cwd[0x400];

    if (!crt_getcwd(cwd, 0x3FF))
        return;
    cwd[0x3FF] = '\0';
    size_t len = strlen(cwd);
    if ((int)len < 11)
        return;

    if (EndsWithI(cwd, len, "\\exe", 4)) {
        crt_chdir("..");
        return;
    }
    if (EndsWithI(cwd, len, "\\_debug", 7) || EndsWithI(cwd, len, "\\_debugfast", 11) ||
        EndsWithI(cwd, len, "\\_demo", 6) || EndsWithI(cwd, len, "\\_openbeta", 10) ||
        EndsWithI(cwd, len, "\\_release", 9) || EndsWithI(cwd, len, "\\_production", 12))
        crt_chdir("..");

    if (!crt_getcwd(cwd, 0x3FF))
        return;
    cwd[0x3FF] = '\0';
    len = strlen(cwd);
    if ((int)len < 11)
        return;
    if (EndsWithI(cwd, len, "\\s4_main", 8))
        crt_chdir("..\\s4_data");
}

/* 0x583650 - "MMDDhhmm" from the PE link timestamp of `module` */
void CC_CDECL S4R_FormatModuleBuildDate(char *buf, int size, HMODULE module)
{
    if (buf == NULL)
        return;
    memset(buf, 0, size);
    int32_t stamp = BBSupportGetModuleTimeDateStamp(module);
    if (stamp == 0)
        return;
    MsvcTm tm = *crt_gmtime(&stamp);
    crt_snprintf(buf, size, "%02i%02i%02i%02i", tm.mon + 1, tm.mday, tm.hour, tm.min);
}

/*
 * 0x583480 - read the CD key. Note: opens HKLM with KEY_ALL_ACCESS, which fails
 * without administrator rights; util::SAppGlobals::SerialNumber() then simply stays empty.
 */
void CC_CDECL S4R_ReadSerialNumber()
{
    HKEY  hKey;
    DWORD type, size;

    S4R_Trace("Opening registry key '%s' in %s mode", "SOFTWARE\\BlueByte\\Settlers4\\", "reading");
    if (RegCreateKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\BlueByte\\Settlers4\\", 0, NULL, 0,
                        KEY_ALL_ACCESS, NULL, &hKey, NULL) != ERROR_SUCCESS)
        return;
    size = 100;
    RegQueryValueExA(hKey, "SerialNumber", NULL, &type, (BYTE *)util::SAppGlobals::SerialNumber(), &size);
    RegCloseKey(hKey);
}

/*
 * 0x5833c0 - number of space-separated arguments (quotes group words).
 * Reproduces a quirk of the original: after a run of spaces the first
 * character of the next argument is skipped, so a quote there is not seen.
 */
int CC_CDECL S4R_CountCommandLineArgs(const char *cmdLine)
{
    bool     inQuote = false;
    int      separators = 0;
    unsigned i = 0;

    if (strlen(cmdLine) != 0) {
        do {
            char c = cmdLine[i];
            if (c == '"') {
                inQuote = !inQuote;
            } else if (c == ' ' && !inQuote) {
                separators++;
                while (i < strlen(cmdLine)) {
                    char next = cmdLine[i + 1];
                    i++;
                    if (next != ' ')
                        break;
                }
            }
            i++;
        } while (i < strlen(cmdLine));

        if (inQuote)
            S4R_Trace("Framework.cpp: Quote error parsing commandline. Continued anyway...!");
    }
    return separators + 1;
}

/*
 * 0x583280 - split GetCommandLineA() into util::SCommandLine::Argc()/util::SCommandLine::Argv() (allocated with the game's
 * operator new). Quotes are kept in the arguments. With keepProgramName == false
 * the first token (the executable path) is dropped.
 */
bool CC_CDECL S4R_ParseCommandLine(bool keepProgramName)
{
    char *cmd = GetCommandLineA();
    BBSupportTracePrintF(1, "Commandline: '%s'", cmd);

    int len   = (int)strlen(cmd);
    int count = S4R_CountCommandLineArgs(cmd) - (keepProgramName ? 0 : 1);
    util::SCommandLine::Argc() = count;
    util::SCommandLine::Argv() = util::NewArray<char *>(count);

    bool skipNext = !keepProgramName;
    bool inQuote  = false;
    int  pos = 0;

    for (int i = 0; i < count; i++) {
        int end = pos;
        while (end < len) {
            char c = cmd[end];
            if (c == '"')
                inQuote = !inQuote;
            else if (c == ' ' && !inQuote)
                break;
            end++;
        }

        if (skipNext) {
            skipNext = false;
            i--; /* the program name does not occupy a slot */
        } else {
            char *arg = util::NewBytes<char>(end - pos + 1);
            util::SCommandLine::Argv()[i] = arg;
            for (int k = pos; k < end; k++)
                arg[k - pos] = cmd[k];
            arg[end - pos > 0 ? end - pos : 0] = '\0';
        }

        if (cmd[end] == ' ' && !inQuote) {
            while ((unsigned)end < strlen(cmd)) {
                char next = cmd[end + 1];
                end++;
                if (next != ' ')
                    break;
            }
        }
        pos = end;
    }
    return true;
}

/* 0x583440 */
void CC_CDECL S4R_FreeCommandLine()
{
    for (unsigned i = 0; i < util::SCommandLine::Argc(); i++)
        game_delete(util::SCommandLine::Argv()[i]);
    game_delete(util::SCommandLine::Argv());
}

/* 0x4e2a70 - fill the system information block (util::SSystemInfo::Block()) and refuse to run on unsupported systems */
bool CC_CDECL S4R_CheckSystem(bool traceInfo)
{
    memset(&util::SSystemInfo::Block(), 0, sizeof(util::SystemInformationBlock));

    if (!S4R_CheckOS())
        S4R_Trace("DebugInfo.cpp: Error calling CheckOS(); LastError: %d", GetLastError());
    if (!S4R_CheckCPU())
        S4R_Trace("DebugInfo.cpp: Error calling CheckCPU(); LastError: %d", GetLastError());
    if (!S4R_CheckMemory())
        S4R_Trace("DebugInfo.cpp: Error calling CheckMemory(); LastError: %d", GetLastError());
    if (traceInfo)
        S4R_TraceSystemInfo();

    if (util::SSystemInfo::OsType() == 10 && util::SSystemInfo::HasMMX() != 1) {
        util::ShowMessage(util::SAppGlobals::MainWindow(),
                    "Settlers IV running on Windows NT4.0 requires processor with MMX!\n"
                    "Siedler IV unter Windows NT4.0 ben\xF6tigt einen Prozessor mit MMX!",
                    "S4", MB_ICONWARNING);
        return false;
    }
    if (!S4R_IsSupportedOS()) {
        util::ShowMessage(util::SAppGlobals::MainWindow(),
                    "Settlers IV needs at least Windows NT4.0 or Windows 95!\n"
                    "Siedler IV ben\xF6tigt zumindest Windows NT4.0 oder Windows 95!",
                    "S4", MB_ICONWARNING);
        return false;
    }

    util::SSystemInfo::HasWinsock2() = S4R_HasWinsock2();
    if (!util::SSystemInfo::HasWinsock2())
        S4R_Trace("DebugInfo.cpp: Winsock2 not found !!!!");
    S4R_CheckSystemStub();
    return true;
}

/* 0x583090 - remove the read-only attribute from dir\pattern matches */
void CC_CDECL S4R_ClearReadOnly(const char *dir, const char *pattern)
{
    char             search[0x404] = {0};
    char             path[0x404]   = {0};
    WIN32_FIND_DATAA fd;

    if (dir == NULL || pattern == NULL || *pattern == '\0')
        return;

    wsprintfA(search, "%s%s", dir, pattern);
    memset(&fd, 0, sizeof fd);
    HANDLE hFind = FindFirstFileA(search, &fd);
    if (hFind == INVALID_HANDLE_VALUE)
        return;
    do {
        wsprintfA(path, "%s%s", dir, fd.cFileName);
        SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);
}

/* 0x583060 - graphics files copied from a CD may be read-only */
void CC_CDECL S4R_ClearReadOnlyGfxFiles()
{
    S4R_ClearReadOnly("Gfx\\", "1.*");
    S4R_ClearReadOnly("Gfx\\", "35.*");
}

/* 0x583170 */
void CC_CDECL S4R_CreateEventEngine()
{
    if (engine::IEventEngine::Current() != NULL)
        return;

    if (GetEvnInterfaceVersion() != EVENTENGINE_INTERFACE_VERSION) {
        util::ShowMessage(util::SAppGlobals::MainWindow(), "Wrong version of event engine!", "Error:", MB_ICONWARNING);
        S4R_Trace("Wrong version of evn engine!");
        return;
    }

    /* new IEventEngine: the constructor exported by EventEngine.dll, then the vtable of the game's
     * own copy of the class (RTTI ".?AVIEventEngine@@", vtable 0x604958, destructor 0x583230). */
    IEventEngine *engine = util::NewBytes<IEventEngine>(0x28);
    if (engine) {
        IEventEngine_ctor(engine);
        *(void **)engine = VTBL_IEventEngine;
    }
    engine::IEventEngine::Current() = engine;
    engine->SetGuiEventProc(GuiEngine2_EventProc);
}

/* 0x5825a0 - map the system language (2-letter abbreviation) to the game's language id */
int CC_CDECL S4R_GetSystemLanguage()
{
    static const struct { const char *abbrev; int id; } table[26] = {
        {"DE", 1},  {"GE", 1},  {"EN", 0},  {"CH", 7},  {"ZH", 7},  {"CZ", 13}, {"CE", 13},
        {"CS", 13}, {"DA", 9},  {"FI", 14}, {"FR", 2},  {"HE", 12}, {"HU", 11}, {"IT", 4},
        {"JP", 18}, {"JA", 18}, {"KO", 6},  {"NO", 10}, {"PO", 5},  {"PL", 5},  {"RU", 16},
        {"SP", 3},  {"ES", 3},  {"SW", 8},  {"SV", 8},  {"TH", 17},
    };
    char abbrev[0x400];

    GetLocaleInfoA(LOCALE_SYSTEM_DEFAULT, LOCALE_SABBREVLANGNAME, abbrev, 0x400);
    abbrev[2] = '\0'; /* "DEU" -> "DE" */
    for (int i = 0; i < 26; i++)
        if (strcmp(table[i].abbrev, abbrev) == 0)
            return table[i].id;
    return 0;
}

/* 0x4ec100 */
bool CC_CDECL S4R_RegisterLibraries()
{
    io::archive::CLibraryArchive::Instance().Mount("game.lib", 0);
    io::archive::CLibraryArchive::Instance().Mount("gfx.lib", 0);
    return true;
}

/* 0x4f5650 - new CTextManager(language) */
CTextManager *CC_CDECL S4R_CreateTextManager(int language)
{
    void *mgr = game_new(8);
    return mgr ? static_cast<CTextManager *>(mgr)->Construct(language) : NULL;
}

/* 0x581c00 - register window class "S4"; its window procedure comes from the event engine */
ATOM CC_CDECL S4R_RegisterWindowClass(HINSTANCE hInstance)
{
    if (engine::IEventEngine::Current() == NULL)
        return (ATOM)0xFFFF;

    WNDCLASSEXA wc;
    wc.cbSize        = sizeof wc;
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = engine::IEventEngine::Current()->GetEventFunction();
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = 0;
    wc.hInstance     = hInstance;
    wc.hIcon         = LoadIconA(hInstance, MAKEINTRESOURCEA(0x72));
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszMenuName  = NULL;
    wc.lpszClassName = "S4";
    wc.hIconSm       = NULL;
    return RegisterClassExA(&wc);
}

/* 0x4ebd70 - register the static configuration tables, then the command line */
bool CC_CDECL S4R_RegisterConfigTables()
{
    const struct { const config::ConfigTableEntry *table; int count; } tables[] = {
        {kStaticConfigTable0, 0x17B},  {kStaticConfigTable1, 0x123},  {kStaticConfigTable2, 0x060},
        {kStaticConfigTable3, 0x012},  {kStaticConfigTable4, 0x02B},  {kStaticConfigTable5, 0x056},
        {kStaticConfigTable6, 0x1B2},  {kStaticConfigTable7, 0x006},  {kStaticConfigTable8, 0x00E},
        {kStaticConfigTable9, 0x06D},  {kStaticConfigTable10, 0x042}, {kStaticConfigTable11, 0x086},
        {kStaticConfigTable12, 0x77E}, {kStaticConfigTable13, 0x77F}, {kStaticConfigTable14, 0x011},
    };

    config::CConfigManager::Current() = S4R_GetConfig();
    for (size_t i = 0; i < sizeof tables / sizeof tables[0]; i++)
        config::CConfigManager::Current()->RegisterTable(tables[i].table, tables[i].count);
    S4R_LoadConfigFiles();
    config::CConfigManager::Current()->SetCommandLine("COMMANDLINE", util::SCommandLine::Argc(), util::SCommandLine::Argv());
    return true;
}

/* 0x4e8ff0 - without landscape hardware (NT4 never has it) every hardware rendering option is reset, and
 * GameSettings.cfg saved */
void CC_CDECL S4R_ApplyConfigOverrides()
{
    const GraphicsFlags flags = ::config::CConfigManager::Graphics();
    const bool nt4 = util::SSystemInfo::OsType() == util::SSystemInfo::kOsWindowsNt4;
    if (!nt4 && HasGraphicsFlag(flags, GraphicsFlags::LandscapeHardware))
        return;
    ::config::CConfigManager::SetGraphics(flags & (GraphicsFlags::PureSoftware | GraphicsFlags::ForceBlit));
    S4R_SaveGameSettings();
}

/* the try block of ShowVersionTxt (0x582300): opens Version.txt, zeroes the 0x80-byte buffer, reads the file into it, closes
 * the file and shows the text in a message box. false when a CBBFileException was thrown (the original's catch
 * (CBBFileException&) resumes after the try). */
static bool __attribute__((noinline)) TryShowVersionTxt(io::CFile *file, char *buf)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFile_OpenC(file, "Version.txt", 5, FILE_H, 0);
        long size = S4R_CFile_GetSize(file);
        memset(buf, 0, 0x80);
        S4R_CFile_Read(file, buf, (size_t)size, 1, FILE_H, 0);
        S4R_CFile_Close(file, FILE_H, 0);
        MessageBoxA(util::SAppGlobals::MainWindow(), buf, "S4", 0x30);
        CatchType_End(frame);
        return true;
    }
    return false;
}

/* 0x582300 (cdecl; ret 0): the version box shown by WinMain. A CFile named "test" with the delimiters " /\n\r\t" reads
 * Version.txt into a 0x80-byte buffer on the stack. The file is closed again and the two strings are freed after the try,
 * on both paths (the original's catch resumes at the same close and frees). */
void CC_CDECL S4R_ShowVersionTxt(void)
{
    io::CFile file;
    char buf[0x80];
    file.vptr = VTBL_IFile_base;
    file.name.Init("test");
    file.delimiters.Init(" /\n\r\t");
    file.isTextMode = 1;
    file.msvcFile = 0;
    file.vptr = VTBL_CFile;
    if (io::CanOpenFile("Version.txt"))
        TryShowVersionTxt(&file, buf);
    file.vptr = VTBL_CFile;
    S4R_CFile_Close(&file, FILE_H, 0);
    file.delimiters.Free();
    file.name.Free();
}
