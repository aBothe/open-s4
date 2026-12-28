/**
 * @file ReadWholeFile.cpp
 * @brief io (free function, BaseLib's Xml\reader.cpp)
 * @details
 *   0x58A8C0 (cdecl, two arguments: the file name, the out size; ret 0; returns the buffer). Reads a whole file through
 *   io::CFileEx and returns it in a new block (operator new 0x5B0242 of size + 1 bytes, its last byte 0). The callers are the
 *   XML and data loaders of game/info, game/roles and game/simulation, which parse the block and free it.
 *   Boundary: the CFileEx members (Construct, GetSize, Read, Close), FileEx_Destruct and operator new are called as they are.
 *   The unwind of the original: a throw after the open destroys the file, not the block (the block is not freed).
 *   Differences: the destructor's Close and CFile Close take the strings of FileEx_Destruct (BaseLib's full paths), not the
 *   short "Include\\File.h" literals of the original's inlined destructor; these strings only reach a trace. The listing is
 *   the authority for the rest.
 */

/*
 * ReadWholeFile.cpp - S4R_ReadWholeFile (0x58A8C0): the file's content in a new block, through the rebuilt CFileEx
 */
#include "io/ReadWholeFile.hpp"

#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "io/CFileEx.hpp"

namespace {

/* the source file of the original's Read (the literal at 0x6669F0) and of its explicit Close (0x6667D0) */
const char *const kReaderSourceFile  = "D:\\Src\\SourceSafe\\Settlers4Project\\BaseLib\\Source\\Xml\\reader.cpp";
const char *const kFileExSourceFile = "Include\\FileEx.h";
/* the open mode of the original (text, read) and the line numbers of its Read and Close */
const int kOpenMode       = 6;
const int kReadLine       = 0x3D;
const int kCloseLine      = 0x92;

} /* namespace */

/* 0x58A8C0 (cdecl, two arguments: the file name, the out size; ret 0; returns the buffer). The file is opened on a stack
   CFileEx (the constructor 0x589B20 with mode 6, not mapped, most-derived flag 1). The state of the original: the object
   is destroyed by the unwind action of the frame once the constructor has returned; the block is not freed on a throw. */
uint8_t *CC_CDECL S4R_ReadWholeFile(const char *fileName, uint32_t *outSize)
{
    io::CFileEx file;
    file.Construct(fileName, kOpenMode, false, 1);
    msvc6::UnwindGuard fileOnThrow([&file] { FileEx_Destruct(&file); });

    *outSize                 = static_cast<uint32_t>(S4R_CFileEx_GetSize(&file));
    uint8_t *const buffer    = static_cast<uint8_t *>(msvc6::OperatorNew(*outSize + 1));
    S4R_CFileEx_Read(FileEx_Base(&file), buffer, 1, static_cast<int>(*outSize), kReaderSourceFile, kReadLine);
    buffer[*outSize] = 0;
    S4R_CFileEx_Close(FileEx_Base(&file), kFileExSourceFile, kCloseLine);

    fileOnThrow.Dismiss();
    FileEx_Destruct(&file);
    return buffer;
}
