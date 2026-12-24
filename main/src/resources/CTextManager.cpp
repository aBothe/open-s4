/* resources/CTextManager.cpp - CTextManager: the constructor (0x4F4ED0). */
#include "s4.h"
#include "resources/CTextManager.hpp"
#include "BBSupportImports.h"

namespace resources {

/* 0x4F4ED0 (thiscall, ret 4). The language's file "Txt\\S4_Texts.dat<n>" is loaded; for a language other than 1 the files of the
   languages 0 and 1 follow (the arguments of Load as in the listing). The two format strings are read from the game's data
   (0x65DB60: the trace line, 0x65DB80: the 19 bytes of the file name). */
CTextManager *CTextManager::Construct(int language)
{
    typedef int (CC_CDECL *SprintfFn)(char *, const char *, ...);
    typedef void (CC_CDECL *TraceFn)(unsigned, const char *, ...);

    vtbl = reinterpret_cast<const void *>(0x005F4DA0);
    char format[19];
    __builtin_memcpy(format, reinterpret_cast<const void *>(0x0065DB80), sizeof format);
    BBSupportTracePrintF(1u,reinterpret_cast<const char *>(0x0065DB60), language);
    const SprintfFn print = GAME_VAR(SprintfFn, 0x005C1780); /* MSVCRT sprintf */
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
    constexpr int32_t kVersion = 0x15;
    constexpr int32_t kCount = 0xEFC;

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
