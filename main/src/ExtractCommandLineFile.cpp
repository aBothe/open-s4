/* ExtractCommandLineFile.cpp - 0x581C90, the command-line handler EXTRACT:"file" of S4_Main.exe.
 *
 * 0x581C90 (cdecl, no arguments; ret 0; returns al: 1 unless the argument count is 0 or the first argument has no EXTRACT:"
 * text). Original, in order:
 *   if (Argc == 0) return 0;
 *   name[0x80] zeroed; strncpy(name, Argv[0], 0x7F); _strupr(name);
 *   if (strstr(name, "EXTRACT:\"") == 0) return 0;      (the match position is not used: bug of the original kept)
 *   the name is cut: the strlen-9 bytes after the 9-byte prefix move to the front, and the byte at strlen-10 (the closing
 *   quote) becomes the terminator;
 *   CFileEx file (FileEx_Construct: the CFile part "test" and " /\n\r\t", the virtual base IFileEx);
 *   try {  file.Open(name, mode 6); size = file.GetSize(); if (size != 0) { buffer = new(size + 8), zeroed; file.Read(buffer, 1, size) } }
 *   catch (CBBFileException &) { success = false; }
 *   file.Close(0x92);
 *   if (success && buffer) { file.Open("Extract", mode 8); file.Write(buffer, 1, size); file.Close(0x92);
 *                            MessageBox "File successfully extracted!"; delete buffer; }
 *   else MessageBox "Error while reading file!";
 *   ~CFileEx (Close, then the CFile part); return 1.
 * The read buffer is not freed when the read throws (bug of the original kept). An exception from the second open, write or close
 * leaves the function and runs ~CFileEx (the unwind action of the original).
 */
#include "msvc6.h"
#include "msvc6_crt.h"
#include "UnwindGuard.hpp"
#include "Win32Imports.h"
#include "io/CFile.hpp"
#include "io/CFileEx.hpp"
#include "util/GameHeap.hpp"
#include "util/SCommandLine.hpp"
#include "startup.hpp"

using msvc6::CatchTypeFrame; /* CATCH_TYPE_TRY names it unqualified */
using io::CFileEx;
using util::SCommandLine;

namespace {

/* the text the original searches for (upper case: the argument is upper-cased first) and the cut that follows it */
constexpr const char *kExtractPrefix = "EXTRACT:\"";
constexpr int kExtractPrefixLength = 9;
/* the closing quote is the last byte of the text: its index is the length minus this */
constexpr int kClosingQuoteFromEnd = 10;
/* the argument buffer of the original's frame (zeroed, copied with at most 0x7F bytes) */
constexpr unsigned kArgumentBufferSize = 0x80;
constexpr unsigned kArgumentCopyLimit = 0x7F;
/* extra bytes the original allocates behind the file contents */
constexpr uint32_t kReadBlockSlack = 8;
/* the CFileEx open modes of the original (read the file, then write the extracted copy) */
constexpr int kReadOpenMode = 6;
constexpr int kWriteOpenMode = 8;
/* the name of the extracted copy, written in the working directory */
constexpr const char *kExtractedFileName = "Extract";
/* the source line numbers of the original's calls (BaseLib FileEx.h) */
constexpr int kOpenLine = 0x5C;
constexpr int kReadLine = 0x6E;
constexpr int kWriteLine = 0x78;
constexpr int kCloseLine = 0x92;

/* the argument text: the name between the quotes. The bytes after the prefix move to the front (strlen - 9 bytes, the terminator
 * stays), then the byte at strlen - 10 becomes the terminator. A text of the prefix alone gives the index -1: the byte before the
 * buffer is written (bug of the original kept). */
void CutExtractPrefix(char *text)
{
    const int length = static_cast<int>(strlen(text));
    for (int index = 0; index < length - kExtractPrefixLength; ++index)
        text[index] = text[index + kExtractPrefixLength];
    text[static_cast<int>(strlen(text)) - kClosingQuoteFromEnd] = '\0';
}

/* the try block of the original (state 4 of its unwind map): opens the named file for reading and reads its bytes into a new
 * block. The block is stored in *buffer before the read, so it is kept when the read throws. false when a CBBFileException was
 * thrown (the original's catch: the success flag is cleared). */
__attribute__((noinline)) bool TryReadNamedFile(CFileEx *file, const char *name, char **buffer, uint32_t *size)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFileEx_OpenC(FileEx_Base(file), name, kReadOpenMode, false, FILEEX_H, kOpenLine);
        *size = static_cast<uint32_t>(S4R_CFileEx_GetSize(file));
        if (*size != 0) {
            char *block = util::NewBytes<char>(*size + kReadBlockSlack);
            __builtin_memset(block, 0, *size + kReadBlockSlack);
            *buffer = block;
            S4R_CFileEx_Read(FileEx_Base(file), block, 1, static_cast<int>(*size), FILEEX_H, kReadLine);
        }
        CatchType_End(frame);
        return true;
    }
    return false;
}

} /* namespace */

/* 0x581C90 (cdecl, no arguments; ret 0; returns al). Hooked; nothing in S4_Main.exe calls it. */
bool CC_CDECL S4R_ExtractCommandLineFile(void)
{
    if (SCommandLine::Argc() == 0)
        return false;

    char argument[kArgumentBufferSize];
    __builtin_memset(argument, 0, sizeof argument);
    crt_strncpy(argument, SCommandLine::Argv()[0], kArgumentCopyLimit);
    crt_strupr(argument);
    if (crt_strstr(argument, kExtractPrefix) == nullptr)
        return false;
    CutExtractPrefix(argument);

    CFileEx file;
    FileEx_Construct(&file);
    msvc6::UnwindGuard fileOnThrow([&file] { FileEx_Destruct(&file); });

    char *readBuffer = nullptr;
    uint32_t size    = 0;
    bool success     = TryReadNamedFile(&file, argument, &readBuffer, &size);
    S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, kCloseLine);

    if (success && readBuffer != nullptr) {
        S4R_CFileEx_OpenC(FileEx_Base(&file), kExtractedFileName, kWriteOpenMode, false, FILEEX_H, kOpenLine);
        S4R_CFileEx_Write(FileEx_Base(&file), readBuffer, 1, size, FILEEX_H, kWriteLine);
        S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, kCloseLine);
        winapi::user32::MessageBoxA(nullptr, "File successfully extracted!", "", 0);
        util::Free(readBuffer);
    } else {
        winapi::user32::MessageBoxA(nullptr, "Error while reading file!", "", 0);
    }

    FileEx_Destruct(&file);
    fileOnThrow.Dismiss();
    return true;
}
