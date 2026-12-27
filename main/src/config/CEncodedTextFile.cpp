/* config/CEncodedTextFile.cpp - CEncodedTextFile (CEncodedTextFile.hpp) */
#include "config/CEncodedTextFile.hpp"
#include "msvc6_runtime.hpp"
#include "UnwindGuard.hpp"
#include "io/CFileEx.hpp"
#include "util/GameHeap.hpp"

/* 0x5A2D50 (thiscall, one argument: the path; ret 4; returns this).
   The original's frame holds the file object (io::CFileEx, built by FileEx_Construct; its name and delimiters strings are
   the two MsvcString temporaries of the listing, FileEx_Destruct frees them). The unwind states of the original: the path
   is released when a later step throws, the file is destroyed (FileEx_Destruct) from the open to the read. */
config::CEncodedTextFile *config::CEncodedTextFile::Construct(const char *pathText)
{
    static const char *const kSourceFile = "D:\\Src\\SourceSafe\\Settlers4Project\\BaseLib\\Source\\ConfigManager\\ConfigFile.cpp";

    /* the allocator byte takes the low byte of the path pointer: the original copies the first byte of its argument into it;
       MSVCP60 never reads an empty allocator */
    path.allocator = static_cast<uint8_t>(reinterpret_cast<uint32_t>(pathText));
    path.ptr       = nullptr;
    path.len       = 0;
    path.res       = 0;
    const unsigned pathLength = msvc6::StringOps<char>::Length(pathText);
    if (msvcp_string_grow(&path, pathLength, true)) {
        __builtin_memcpy(path.ptr, pathText, pathLength);
        path.len         = pathLength;
        path.ptr[pathLength] = 0;
    }
    text = nullptr;

    msvc6::UnwindGuard pathOnThrow([this] { path.Free(); });
    io::CFileEx file;
    FileEx_Construct(&file);
    msvc6::UnwindGuard fileOnThrow([&file] { FileEx_Destruct(&file); });

    S4R_CFileEx_OpenC(FileEx_Base(&file), pathText, 6, false, kSourceFile, 20);
    length = static_cast<int>(S4R_CFileEx_GetSize(&file));
    text   = util::NewBytes<char>(static_cast<uint32_t>(length) + 1);
    text[length] = 0;
    S4R_CFileEx_Read(FileEx_Base(&file), text, 1, length, kSourceFile, 0x20);
    S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, 0x92);

    fileOnThrow.Dismiss();
    FileEx_Destruct(&file);
    pathOnThrow.Dismiss();
    return this;
}

void config::CEncodedTextFile::Destruct()
{
    if (text != nullptr)
        msvc6::OperatorDelete(text);
    path.ReleaseShared();
}

config::CEncodedTextFile *CC_THISCALL S4R_CEncodedTextFile_Construct(config::CEncodedTextFile *self, const char *pathText)
{
    config::CEncodedTextFile *constructed = self->Construct(pathText);
    S4R_NO_TAIL_JUMP();
    return constructed;
}

void CC_THISCALL S4R_CEncodedTextFile_Destruct(config::CEncodedTextFile *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}
