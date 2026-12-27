/*
 * game/states/lobby/CStateLobbyGameSettings_Logos.cpp - CStateLobbyGameSettings::CollectLogoFiles (0x4CD740): fills the
 * 1000 strings of m_texts with the files "Logo\*.PNG" that the RTComp probe accepts, and reports whether eight were found.
 *
 * Called by the original constructor 0x4CD0A0 (at 0x4CD213), which tests the returned al. Rebuilt: the whole function.
 * The probe is vtable slot 4 of the RTComp object (the global at 0x7B93E8); its job is not confirmed, the three outputs are
 * named after the values the original compares them with (20, 20 and 24).
 *
 * Listing notes: the three std::string locals are the directory "Logo\\" (dir), the search pattern (path) and the entry name
 * (fileName). The loop body releases fileName with the inline release of the listing (msvc6::MsvcString::ReleaseShared),
 * which keeps the same reference rule as the original. The unwind guards call the library destructor (msvcp_string_dtor) for
 * the exception path, as the original's unwind map does: state 0 destroys dir, state 1 path, state 2 fileName (the funclets
 * at 0x5B7DF0, 0x5B7DFC and 0x5B7E08, frame base EBP = the entry ESP).
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_msvcp.h"
#include "msvc6_crt.h"
#include "UnwindGuard.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/savegame/MsvcFindData.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"

using ::game::states::lobby::CStateLobbyGameSettings;
using msvc6::MsvcString;

namespace {

constexpr char kLogoDirectory[] = "Logo\\";   /* 0x6526D4 */
constexpr char kSearchAll[] = "*";            /* 0x6526D0 */
constexpr char kPngExtension[] = ".PNG";      /* 0x5D9454 */
constexpr int32_t kLogoEdge = 0x14;           /* the probe's first two outputs (20) */
constexpr int32_t kLogoDepth = 0x18;          /* the probe's third output (24); the meaning is a guess */
constexpr int32_t kMinimumLogoCount = 8;      /* the result: the constructor needs eight logos */

/* vtable slot 4 of RTComp's object: stdcall with the object as the first argument (the callee pops five words); returns
   the accept flag in al (the original tests it with and 0xFF, so any nonzero value accepts). The three outputs are the
   width, the height and the depth (a guess from the compared values). */
using LogoProbeFn = uint8_t(CC_STDCALL *)(void *, const char *, int32_t *, int32_t *, int32_t *);

unsigned TextLength(const char *text)
{
    unsigned length = 0;
    while (text[length] != '\0')
        length++;
    return length;
}

/* text.assign(literal) on a string that is already empty: _Grow(n, true), copy, _Eos(n); the copy is skipped when the grow fails */
void AssignLiteral(MsvcString &text, const char *literal)
{
    const unsigned length = TextLength(literal);
    if (msvcp_string_grow(&text, length, true)) {
        __builtin_memcpy(text.ptr, literal, length);
        msvcp_string_eos(&text, length);
    }
}

} /* namespace */

/* 0x4CD740 (thiscall, no argument; ret 0; returns al: the count is at least eight) */
bool CStateLobbyGameSettings::CollectLogoFiles()
{
    m_41c8 = 0;

    MsvcString directory;
    directory.InitEmpty();
    msvc6::UnwindGuard freeDirectory([&directory] { msvcp_string_dtor(&directory); });
    AssignLiteral(directory, kLogoDirectory);

    MsvcString path;
    path.InitEmpty();
    msvc6::UnwindGuard freePath([&path] { msvcp_string_dtor(&path); });
    MSVCP60_AssignStr(&path, &directory, 0, MSVCP60_npos);
    msvcp_string_append(&path, kSearchAll, TextLength(kSearchAll));
    msvcp_string_append(&path, kPngExtension, TextLength(kPngExtension));

    msvc6::MsvcFindData findData;
    int32_t width = 0;
    int32_t height = 0;
    int32_t depth = 0;
    const intptr_t handle = crt_findfirst(path.CStr(), &findData);
    if (handle != -1) {
        do {
            /* fileName = directory + the entry name */
            MsvcString fileName;
            fileName.InitEmpty();
            msvc6::UnwindGuard freeFileName([&fileName] { msvcp_string_dtor(&fileName); });
            MSVCP60_AssignStr(&fileName, &directory, 0, MSVCP60_npos);
            const unsigned nameLength = TextLength(findData.name);
            if (MSVCP60_npos - fileName.len <= nameLength)
                msvcp_xlen(); /* std::length_error: the append does not fit */
            if (nameLength > 0) {
                const unsigned newLength = fileName.len + nameLength;
                if (msvcp_string_grow(&fileName, newLength, false)) {
                    __builtin_memcpy(fileName.ptr + fileName.len, findData.name, nameLength);
                    msvcp_string_eos(&fileName, newLength);
                }
            }

            /* the probe reads the file; only a file of the expected size and depth becomes an entry */
            void *rtCompiler = reinterpret_cast<void *>(::game::CGameStateHandler::StateModuleAux());
            const uint8_t accepted = reinterpret_cast<LogoProbeFn>(VFUNC(rtCompiler, 4))(rtCompiler, fileName.CStr(), &width, &height, &depth);
            if (accepted != 0 && width == kLogoEdge && height == kLogoEdge && depth == kLogoDepth) {
                MSVCP60_AssignStr(&m_texts[m_41c8], &fileName, 0, MSVCP60_npos);
                m_41c8++;
            }

            fileName.ReleaseShared();
            freeFileName.Dismiss();
            if (crt_findnext(handle, &findData) == -1)
                break;
        } while (m_41c8 < static_cast<int32_t>(sizeof(m_texts) / sizeof(m_texts[0])));
        crt_findclose(handle);
    }

    const bool hasEnoughLogos = m_41c8 >= kMinimumLogoCount;

    path.ReleaseShared();
    freePath.Dismiss();
    directory.ReleaseShared();
    freeDirectory.Dismiss();
    return hasEnoughLogos;
}

/* hook thunk of 0x4CD740 (thiscall, no argument; ret 0; the result is returned in al) */
bool CC_THISCALL S4R_CStateLobbyGameSettings_CollectLogoFiles(CStateLobbyGameSettings *self)
{
    const bool hasEnoughLogos = self->CollectLogoFiles();
    S4R_NO_TAIL_JUMP();
    return hasEnoughLogos;
}
