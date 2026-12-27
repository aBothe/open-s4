/*
 * config/CConfigManager_ReadSectionName.cpp - CConfigManager::ReadSectionName (0x596C20): reads the name of the next section
 * header "[name]" of a configuration text.
 *
 * Original: 0x596C20 (stdcall in effect: the manager in ecx is saved and passed on to the line reader, which ignores it; four
 * stack arguments: the result (std::string *, also returned in eax), the text, the position (int *) and the end (int *); ret 0x10).
 * The listing is the reference; its behaviour:
 *   - while the position is before the end: one line is read (CConfigManager::ReadLine, 0x596E70) and copied into a second
 *     string; when that copy is not empty and it has a '[' whose first ']' comes after it, the result is the text between
 *     them and the loop ends. The ']' is searched from the start of the line, so a ']' before the '[' is not a match.
 *   - a line without such a pair is dropped; when the text ends first, the result is "".
 * The position is left after the line that was read last. The copy is released on every path.
 */
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"

using config::CConfigManager;
using msvc6::MsvcString;

namespace {

constexpr char kOpenBracketCharacter = '[';
constexpr char kCloseBracketCharacter = ']';
constexpr int32_t kNotFoundIndex = -1;

/* index of the first occurrence of the character, or -1 (the original's find of a one-character string, and memchr) */
int32_t IndexOfCharacter(const MsvcString *text, char character)
{
    const char *characters = text->CStr();
    for (uint32_t index = 0; index < text->len; ++index) {
        if (characters[index] == character)
            return static_cast<int32_t>(index);
    }
    return kNotFoundIndex;
}

} /* namespace */

/* 0x596C20 (stdcall, four stack arguments; ret 0x10; returns the result in eax) */
MsvcString *CC_STDCALL CConfigManager::ReadSectionName(MsvcString *result, const char *text, int32_t *position, const int32_t *end)
{
    MsvcString lineCopy;
    lineCopy.InitEmpty();
    msvc6::UnwindGuard releaseLineCopy([&lineCopy] { lineCopy.Free(); });

    bool found = false;
    while (*position < *end) {
        MsvcString line;
        line.InitEmpty();
        msvc6::UnwindGuard releaseLine([&line] { line.Free(); });
        CConfigManager::ReadLine(&line, text, position, end);
        lineCopy.Assign(line);
        releaseLine.Dismiss();
        line.Free();

        if (lineCopy.len != 0) {
            const int32_t openIndex = IndexOfCharacter(&lineCopy, kOpenBracketCharacter);
            const int32_t closeIndex = IndexOfCharacter(&lineCopy, kCloseBracketCharacter);
            if (openIndex >= 0 && closeIndex >= 0 && openIndex < closeIndex) {
                const unsigned nameStart = static_cast<unsigned>(openIndex + 1);
                const unsigned nameLength = static_cast<unsigned>(closeIndex - openIndex - 1);
                result->InitEmpty();
                result->Assign(lineCopy.CStr() + nameStart, nameLength);
                found = true;
                break;
            }
        }
    }

    if (!found)
        result->InitEmpty();

    releaseLineCopy.Dismiss();
    lineCopy.ReleaseShared();
    return result;
}

/* hook thunk of 0x596C20 (stdcall, ret 0x10; returns the result in eax) */
MsvcString *CC_STDCALL S4R_CConfigManager_ReadSectionName(MsvcString *result, const char *text, int32_t *position, const int32_t *end)
{
    MsvcString *returned = CConfigManager::ReadSectionName(result, text, position, end);
    S4R_NO_TAIL_JUMP();
    return returned;
}
