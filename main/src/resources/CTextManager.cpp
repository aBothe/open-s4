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

}

resources::CTextManager *CC_THISCALL S4R_CTextManager_Construct(resources::CTextManager *self, int language)
{
    resources::CTextManager *const result = self->Construct(language);
    S4R_NO_TAIL_JUMP();
    return result;
}
