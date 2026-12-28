/* resources/CTextManager.cpp - CTextManager: the constructor (0x4F4ED0). */
#include "engine/ExeImage.hpp"
#include "engine/ForBuild.hpp"
#include "s4.h"
#include "resources/CTextManager.hpp"
#include "io/CFile.hpp"
#include "io/CFileEx.hpp"
#include "util/GameHeap.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"

using msvc6::CatchTypeFrame; /* the CATCH_TYPE_TRY macro names it unqualified */

namespace resources {

/* the table of the text file: 0xEFC entries of 4 bytes (0x3BF0 bytes; 0xEAA entries on 2.50.1508), zeroed when first allocated */
static uint32_t TableBytes()
{
    return engine::ForBuild<uint32_t>(0x3BF0u, 0x3AA8u);
}

/* the try block of Load (0x4F5250): the file is opened, the table is allocated when it is null, the file's size is taken and a
   buffer of that size is read. Returns false when a CBBFileException was thrown: the original's catch resumes after the try, and
   the buffer, when one was allocated, is then not freed (bug of the original kept). */
static bool __attribute__((noinline)) TryReadTextFile(CTextManager *self, io::CFileEx *file, const char *path, uint8_t **buffer,
                                                      int32_t *readCount, int32_t *size)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFileEx_OpenC(FileEx_Base(file), path, 6, 0, FILEEX_H, 0x5C);
        if (self->table == nullptr) {
            self->table = util::NewBytes<uint32_t>(TableBytes());
            __builtin_memset(self->table, 0, TableBytes());
        }
        *size       = static_cast<int32_t>(S4R_CFileEx_GetSize(file));
        *buffer     = util::NewBytes<uint8_t>(static_cast<size_t>(*size));
        *readCount  = S4R_CFileEx_Read(FileEx_Base(file), *buffer, 1, *size, FILEEX_H, 0x6E);
        CatchType_End(frame);
        return true;
    }
    return false;
}

/* 0x4F5250 (thiscall, two arguments: the file name and the append flag; ret 8; returns al). The file is read whole into a buffer
   and split by ExtractStrings. A short read gives false. The file is closed twice on the normal path (after the read, then in the
   destructor), as the original does. */
bool CTextManager::Load(const char *path, bool append)
{
    io::CFileEx file;
    FileEx_Construct(&file);
    uint8_t *buffer    = nullptr;
    int32_t  readCount = 0;
    int32_t  size      = 0;
    if (!TryReadTextFile(this, &file, path, &buffer, &readCount, &size)) {
        FileEx_Destruct(&file);
        return false;
    }
    S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, 0x92);
    bool result = false;
    if (readCount >= size)
        result = ExtractStrings(buffer, size, append);
    util::Free(buffer);
    FileEx_Destruct(&file);
    return result;
}

/* 0x4F4ED0 (thiscall, ret 4). The language's file "Txt\\S4_Texts.dat<n>" is loaded; for a language other than 1 the files of the
   languages 0 and 1 follow (the arguments of Load as in the listing). The two format strings are read from the game's data
   (0x65DB60: the trace line, 0x65DB80: the 19 bytes of the file name). */
CTextManager *CTextManager::Construct(int language)
{
    typedef int (CC_CDECL *SprintfFn)(char *, const char *, ...);
    typedef void (CC_CDECL *TraceFn)(unsigned, const char *, ...);

    vtbl = reinterpret_cast<const void *>(EXE_ADDRESS(0x005F4DA0));
    char format[19];
    __builtin_memcpy(format, reinterpret_cast<const void *>(EXE_ADDRESS(0x0065DB80)), sizeof format);
    BBSupportTracePrintF(1u,"Init strings for language %i...", language);
    const SprintfFn print = crt_sprintf; /* MSVCRT sprintf (the import slot 0x5C1780) */
    char path[32];
    print(path, format, language);
    table = nullptr;
    if (language == 1) {
        Load(path, 0);
    } else {
        Load(path, 1);
        print(path, format, 0);
        Load(path, 1);
        print(path, format, 1);
        Load(path, 0);
    }
    return this;
}

/* 0x4F5090 (thiscall, three arguments: the data, its length and the append flag; ret 0xC). The data starts with an int version
   (0x15); each record is an int length and that many bytes. The first 0xEFC records fill the table; a table entry that is already
   set stays. A record with a length of zero or less (or a missing one) gets an empty string when append is zero, and stays null
   when it is set. Trace lines (level 3) report a bad argument, a wrong version, a record that runs past the data and a count other
   than 0xEFC; each one makes the result false. The original also writes 0 into its length argument for a bad argument; the caller
   never reads that slot again, so a local does the same here. */
bool CTextManager::ExtractStrings(const uint8_t *data, int32_t length, bool append)
{
    const int32_t kVersion = engine::ForBuild<int32_t>(0x15, 0xF);
    const int32_t kCount = engine::ForBuild<int32_t>(0xEFC, 0xEAA);

    bool ok = true;
    const bool padMissing = !append;
    BBSupportTracePrintF(1u, "%i strings in file version %i expected. Data length is %i bytes.", kCount, kVersion, length);
    if (data == nullptr || length <= 4) {
        BBSupportTracePrintF(3u, "Invalid parameters for ExtractStrings!");
        ok = false;
        length = 0;
    } else {
        const int32_t version = *reinterpret_cast<const int32_t *>(data);
        if (version != kVersion) {
            BBSupportTracePrintF(3u, "Wrong version of text dat file! Version is %i, should be %i!", version, kVersion);
            ok = false;
        }
    }

    char **strings = reinterpret_cast<char **>(table);
    int32_t count = 0;
    int32_t offset = 4;
    while (offset < length) {
        int32_t n = *reinterpret_cast<const int32_t *>(data + offset);
        if (n < 0) {
            n = 0;
        }
        offset += 4;
        const int32_t remaining = length - offset;
        if (remaining < n) {
            BBSupportTracePrintF(3u, "Not enough data in text dat file!");
            n = remaining;
            ok = false;
        }
        if (count < kCount && strings[count] == nullptr && (n > 0 || padMissing)) {
            char *record = static_cast<char *>(msvc6::OperatorNew(static_cast<uint32_t>(n + 1)));
            strings[count] = record;
            if (n > 0) {
                __builtin_memcpy(record, data + offset, static_cast<size_t>(n));
            }
            record[n] = '\0';
        }
        offset += n;
        ++count;
    }

    if (count != kCount) {
        BBSupportTracePrintF(3u, "Number of strings mismatch! Got %i, expected %i!", count, kCount);
        ok = false;
    }
    if (padMissing) {
        for (int32_t i = count; i < kCount; ++i) {
            char *empty = static_cast<char *>(msvc6::OperatorNew(1u));
            strings[i] = empty;
            empty[0] = '\0';
        }
    }
    return ok;
}

}

resources::CTextManager *CC_THISCALL S4R_CTextManager_Construct(resources::CTextManager *self, int language)
{
    resources::CTextManager *const result = self->Construct(language);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CTextManager_ExtractStrings(resources::CTextManager *self, const uint8_t *data, int32_t length, bool append)
{
    const bool result = self->ExtractStrings(data, length, append);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CTextManager_Load(resources::CTextManager *self, const char *path, bool append)
{
    const bool result = self->Load(path, append);
    S4R_NO_TAIL_JUMP();
    return result;
}
