/*
 * BBSupportReport.cpp - bodies of the BB_Support.dll error report (engine::bbsupport::BBSupportReport). See BBSupportReport.hpp.
 * The stack dump 0x1800296C is BBSupportStackDump::DumpCurrentThreadStack.
 */
#include <stdarg.h>
#include "engine/WinApi.hpp"
#include "msvc6.h"
#include "engine/bbsupport/BBSupportEnvironment.hpp"
#include "engine/bbsupport/BBSupportFileNames.hpp"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/BBSupportReport.hpp"
#include "engine/bbsupport/BBSupportStackDump.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x18007090: the re-entrance counter of the report (-1 at rest) */
inline LONG &ReentranceCounter() { return GAME_VAR(LONG, 0x18007090u); }
/* 0x18007B30: the error handling mode (SetErrorHandlingMode); 3 ends the process after the stack dump */
inline int32_t ErrorHandlingMode() { return GAME_VAR(int32_t, 0x18007B30u); }
/* 0x18007B38: the flag SetErrorHandlingMode sets; when set, the message box offers Retry and Abort */
inline int32_t ErrorHandlingFlag() { return GAME_VAR(int32_t, 0x18007B38u); }

/* the DLL's own strings and tables (addresses written once, here) */
inline const char *DllText(uintptr_t address) { return reinterpret_cast<const char *>(address); }
/* 0x18007B24: the empty string */
inline const char *EmptyText() { return DllText(0x18007B24u); }
/* 0x180051AC: the lower-case level names: warning, error, assert, info */
inline const char *const *LevelPrefixes() { return reinterpret_cast<const char *const *>(0x180051ACu); }
/* 0x180051BC: the upper-case level names: WARNING, ERROR, ASSERT, INFO */
inline const char *const *LevelNames() { return reinterpret_cast<const char *const *>(0x180051BCu); }
/* 0x1800519C: the titles of the message box: Warning, Error, Assertion failed, Information */
inline const char *const *LevelTitles() { return reinterpret_cast<const char *const *>(0x1800519Cu); }
/* 0x1800518C: the trace level each report level writes at */
inline const int32_t *LevelTraceLevels() { return reinterpret_cast<const int32_t *>(0x1800518Cu); }

} /* namespace */

/* 0x180012E9 (stdcall, ret 0x10): see the header. The buffers are the original's: the "File %s, line %u." text, the "file (line)"
   text, the caption, the module name, the trace line and the message box text. */
int32_t BBSupportReport::ReportLine(int32_t levelArgument, const char *file, unsigned line, const char *message)
{
    const bool crtFlag = ((static_cast<uint32_t>(levelArgument) >> 30) & 1u) != 0;
    const int32_t level = levelArgument & static_cast<int32_t>(0xBFFFFFFFu);
    if (level < 0) {
        return -1;
    }
    if (level > 3) {
        return -1;
    }
    if (level == 0 || level == 3) {
        return 0;
    }

    char fileLineSentence[0x400] = {};
    char fileAndLineText[0x400] = {};
    if (file != nullptr) {
        wsprintfA(fileLineSentence, "File %s, line %u.", file, line);
        wsprintfA(fileAndLineText, "%s (%u)", BBSupportFileNames::FileNamePart(file), line);
    }

    char caption[0x400] = {};
    if (::InterlockedIncrement(&ReentranceCounter()) > 0) {
        /* a report while a report runs: the text goes to the debug output, then int3 (the original's breakpoint) */
        BB_memset(caption, 0, sizeof caption);
        wsprintfA(caption, "Second chance %s: File %s, Line %d\n", LevelPrefixes()[level], file, static_cast<int>(line));
        ::OutputDebugStringA(caption);
        ::InterlockedDecrement(&ReentranceCounter());
        __asm__ __volatile__("int3");
        return -1;
    }

    const char *messageText = (message != nullptr) ? message : EmptyText();
    const char *fileSeparator = (file != nullptr) ? ": " : EmptyText();
    const char *crtPrefix = crtFlag ? DllText(0x180071B0u) : EmptyText();
    char traceLine[0x800];
    BB_snprintf(traceLine, 0x7FF, "%s%s%s%s: %s", crtPrefix, LevelNames()[level], fileSeparator, fileAndLineText, messageText);
    /* the original clears the last byte: _snprintf does not terminate a text that does not fit */
    traceLine[sizeof traceLine - 1] = '\0';
    RebuiltBBSupport::TracePrint(LevelTraceLevels()[level], traceLine);
    RebuiltBBSupport::TracePrint(LevelTraceLevels()[level], fileLineSentence);

    /* the stack dump of the calling thread (0x1800296C) */
    BBSupportStackDump::DumpCurrentThreadStack();
    if (ErrorHandlingMode() == 3) {
        ::InterlockedDecrement(&ReentranceCounter());
        BB_raise(22);
        BB_exit(3);
    }

    BBSupportEnvironment::CopyTextToClipboard(traceLine);
    BB_memset(caption, 0, sizeof caption);
    char moduleName[0x104];
    BB_memset(moduleName, 0, sizeof moduleName);
    BBSupportFileNames::ModuleBaseName(nullptr, moduleName, sizeof moduleName);
    const char *moduleSeparator = (moduleName[0] != '\0') ? DllText(0x1800719Cu) : EmptyText();
    wsprintfA(caption, "%s%s%s", moduleName, moduleSeparator, LevelTitles()[level]);

    const bool retryOffered = ErrorHandlingFlag() != 0;
    const char *choiceText = retryOffered ? DllText(0x18007168u) : DllText(0x18007144u);
    char messageBoxText[0x1000] = {};
    if (!crtFlag) {
        const char *locationSeparator = (file != nullptr) ? DllText(0x18007138u) : EmptyText();
        BB_snprintf(messageBoxText, 0xFFF, "%s: %s%s%s\n\n%s\n", LevelTitles()[level], messageText, locationSeparator,
                    fileAndLineText, choiceText);
    } else {
        BB_snprintf(messageBoxText, 0xFFF, "%s\n%s\n", messageText, choiceText);
    }

    HWND owner = nullptr;
    const HWND activeWindow = ::GetActiveWindow();
    if (activeWindow != nullptr) {
        owner = ::GetLastActivePopup(activeWindow);
        if (BBSupportEnvironment::WindowCoversScreen(activeWindow)) {
            const int minimize = 6;
            ::ShowWindow(activeWindow, minimize);
        }
    }
    const unsigned messageBoxType = 0x12010u + (retryOffered ? 2u : 0u);
    const int response = ::MessageBoxA(owner, messageBoxText, caption, messageBoxType);
    ::InterlockedDecrement(&ReentranceCounter());

    const int idAbort = 3;
    const int idRetry = 4;
    if (!retryOffered || response == idAbort) {
        BB_raise(22);
        BB_exit(3);
    }
    return response == idRetry ? 1 : 0;
}

/* 0x18001637 (cdecl, plain ret): the format into formatted (0xBFF characters) when format is not null, then ReportLine */
int32_t BBSupportReport::ReportFormattedArguments(int32_t level, const char *file, unsigned line, const char *format, va_list arguments)
{
    const char *text = nullptr;
    char formatted[0xC00];
    if (format != nullptr) {
        BB_memset(formatted, 0, sizeof formatted);
        BB_vsnprintf(formatted, 0xBFF, format, arguments);
        text = formatted;
    }
    return ReportLine(level, file, line, text);
}

int32_t BBSupportReport::ReportFormatted(int32_t level, const char *file, unsigned line, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int32_t result = ReportFormattedArguments(level, file, line, format, arguments);
    va_end(arguments);
    return result;
}

/* ---- hook thunks ---- */

int32_t CC_STDCALL S4R_BBSupportReport_ReportLine(int32_t level, const char *file, unsigned line, const char *message)
{
    int32_t result = BBSupportReport::ReportLine(level, file, line, message);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_BBSupportReport_ReportFormatted(int32_t level, const char *file, unsigned line, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int32_t result = BBSupportReport::ReportFormattedArguments(level, file, line, format, arguments);
    va_end(arguments);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace bbsupport */
} /* namespace engine */
