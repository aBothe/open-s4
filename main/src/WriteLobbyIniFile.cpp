/* WriteLobbyIniFile.cpp - 0x582000, the writer of the lobby ini file %SYSTEMROOT%\Settlers4.ini of S4_Main.exe.
 *
 * 0x582000 (cdecl, no arguments; ret 0). Hooked; nothing in S4_Main.exe calls it. Original, in order:
 *   GetEnvironmentVariableA("SYSTEMROOT", systemRoot, 0x104)
 *   io::CFile file (name "test", delimiters " /\n\r\t", isTextMode = 1, msvcFile = 0)
 *   std::string iniPath = systemRoot; iniPath += "\\Settlers4.ini";
 *   GetModuleFileNameA(NULL, systemRoot, 0x104); _splitpath(systemRoot, drive, directory, fileName, extension)
 *   try {
 *     file.Open(iniPath, mode 9)
 *     formatted = sprintf("path=%s%s\nprogram=%s%s\nversion=%d.%d", drive, directory, fileName, extension, version high, version low)
 *       (version = FileVersionMS of the executable)
 *     escaped = formatted with every backslash doubled (no terminator is written: see below)
 *     file.Write(escaped, strlen(escaped), 1); file.Close()
 *   } catch (CBBFileException &) {
 *     MessageBoxA(NULL, "Could not write Lobby ini file. ...", "S4", 0x30)
 *     Trace("Framework.cpp: Unable to write lobby ini file! ")
 *   }
 *   iniPath released; file.Close() again, then the file's delimiters and name are freed (the CFile destructor).
 *
 * Bug of the original kept: the doubling loop stops at the terminator without copying it, and the escaped buffer is not zeroed,
 * so the length of the written text is the stale stack up to a zero byte. The port zeroes the escaped buffer first, so the written
 * text is the escaped formatted text only (a deviation: the stale bytes cannot be reproduced).
 * An exception other than CBBFileException, thrown by the file, leaves the function and runs the same destructors as the
 * original's unwind map (the iniPath release, then the CFile destructor).
 */
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "Win32Imports.h"
#include "io/CFile.hpp"
#include "util/SAppGlobals.hpp"
#include "s4.h"
#include "startup.hpp"

using msvc6::CatchTypeFrame; /* CATCH_TYPE_TRY names it unqualified */
using msvc6::MsvcString;
using io::CFile;

namespace {

/* the file name appended to %SYSTEMROOT% (14 bytes) and the mode bits the original opens it with */
constexpr const char *kIniFileTail = "\\Settlers4.ini";
constexpr int kIniWriteModeBits = 9;
/* the buffer of the environment variable and of the module path (GetModuleFileNameA, 0x104 bytes) */
constexpr unsigned kPathBufferSize = 0x104;
/* the parts of _splitpath: the drive (4 bytes) and the directory, the file name and the extension (0x100 bytes each) */
constexpr unsigned kDriveBufferSize = 4;
constexpr unsigned kPathPartBufferSize = 0x100;
/* the formatted and the escaped text */
constexpr unsigned kTextBufferSize = 0x400;
constexpr const char *kIniFormat = "path=%s%s\nprogram=%s%s\nversion=%d.%d";
/* the environment variable that holds the Windows directory */
constexpr const char *kEnvironmentVariableName = "SYSTEMROOT";
/* the message box of the catch (German text of the original, Latin-1 bytes) and the trace of the failure */
constexpr const char *kCouldNotWriteText =
    "Could not write Lobby ini file.\nInternet play may not be possible!\n\nLobby Ini File konnte nicht geschrieben werden! "
    "Internet Spiel ist m\xF6glicherweise nicht verf\xFC"
    "gbar!";
constexpr const char *kCaptionS4 = "S4";
constexpr uint32_t kWarningBoxFlags = 0x30;
constexpr const char *kUnableToWriteTrace = "Framework.cpp: Unable to write lobby ini file! ";

/* std::string::operator+=(const char *) as the original inlines it: the length check (_Xlen when npos - len <= n), then
 * _Grow(len + n, keep = false), the bytes copied behind the old length, the new length and the terminator set. Nothing is
 * appended when n is 0 or the grow fails. */
void AppendText(MsvcString *text, const char *appended)
{
    const unsigned count     = static_cast<unsigned>(strlen(appended));
    const unsigned newLength = text->len + count;
    if (!(*msvcp_string_npos - text->len > count))
        msvcp_xlen();
    if (count == 0 || !msvcp_string_grow(text, newLength, false))
        return;
    __builtin_memcpy(text->ptr + text->len, appended, count);
    text->len            = newLength;
    text->ptr[newLength] = '\0';
}

/* the try block of the original (state 5 of its unwind map): opens the ini file for writing, writes the formatted text with every
 * backslash doubled, closes the file. false when a CBBFileException was thrown (the original's catch). */
__attribute__((noinline)) bool TryWriteIniFile(CFile *file, const MsvcString *iniPath, const char *drive, const char *directory,
                                               const char *fileName, const char *extension)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFile_Open(file, iniPath, kIniWriteModeBits, FILE_H, 0);

        char formatted[kTextBufferSize];
        const uint32_t version = util::SAppGlobals::FileVersionMS();
        crt_sprintf(formatted, kIniFormat, drive, directory, fileName, extension, static_cast<int>(version >> 16),
                    static_cast<int>(version & 0xFFFFu));

        char escaped[kTextBufferSize];
        __builtin_memset(escaped, 0, sizeof escaped);
        unsigned source      = 0;
        unsigned destination = 0;
        while (formatted[source] != '\0') {
            const char character = formatted[source++];
            escaped[destination++] = character;
            if (character == '\\')
                escaped[destination++] = character;
        }

        S4R_CFile_Write(file, escaped, strlen(escaped), 1, FILE_H, 0);
        S4R_CFile_Close(file, FILE_H, 0);
        CatchType_End(frame);
        return true;
    }
    return false;
}

} /* namespace */

/* 0x582000 (cdecl, no arguments; ret 0). */
void CC_CDECL S4R_WriteLobbyIniFile(void)
{
    char systemRoot[kPathBufferSize];
    winapi::kernel32::GetEnvironmentVariableA(kEnvironmentVariableName, systemRoot, kPathBufferSize);

    CFile file{};
    file.vptr    = VTBL_IFile_base;
    file.name.Init("test");
    file.delimiters.Init(" /\n\r\t");
    file.isTextMode = 1;
    file.msvcFile = 0;
    /* the io::CFile part is destroyed when an exception leaves the function (state 3 of the original's unwind map) */
    msvc6::UnwindGuard fileOnThrow([&file] { S4R_CFile_dtor(&file); });

    MsvcString iniPath{}; /* the original zeroes the three words inline (no _Tidy), then assigns the directory */
    iniPath.Assign(systemRoot);
    msvc6::UnwindGuard iniPathOnThrow([&iniPath] { iniPath.Free(); });
    AppendText(&iniPath, kIniFileTail);

    winapi::kernel32::GetModuleFileNameA(nullptr, systemRoot, kPathBufferSize);
    char drive[kDriveBufferSize];
    char directory[kPathPartBufferSize];
    char fileName[kPathPartBufferSize];
    char extension[kPathPartBufferSize];
    crt_splitpath(systemRoot, drive, directory, fileName, extension);

    if (!TryWriteIniFile(&file, &iniPath, drive, directory, fileName, extension)) {
        winapi::user32::MessageBoxA(nullptr, kCouldNotWriteText, kCaptionS4, kWarningBoxFlags);
        S4R_Trace(kUnableToWriteTrace);
    }

    iniPath.ReleaseShared();
    iniPathOnThrow.Dismiss();
    S4R_CFile_dtor(&file);
    fileOnThrow.Dismiss();
}
