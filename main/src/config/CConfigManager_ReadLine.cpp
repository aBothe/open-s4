/*
 * config/CConfigManager_ReadLine.cpp - CConfigManager::ReadLine (0x596E70): reads the next line of a configuration text.
 *
 * Original: 0x596E70 (stdcall, four stack arguments: the result (std::string *, also returned in eax), the text, the position
 * (int *) and the end of the text (int *); ret 0x10). The ecx of the caller (the manager) is not read. The listing is the
 * reference; its behaviour:
 *   - the character at the position is read first, before any check of the end: a ';' there makes the whole line a comment
 *     (the position runs up to the CR, and the result is "")
 *   - otherwise the blanks and tabs before the first other character are dropped; the line runs to the CR (or to the end),
 *     and everything from the first other character up to the CR is kept, blanks included; a line with only blanks is ""
 *   - the position ends after the CR and its LF (two bytes past the CR, also at the end of the text)
 * The original builds the result one character at a time in a temporary and copies it into the result at the end; the
 * copy of the same characters is made here in one step.
 */
#include "msvc6.h"
#include "msvc6_string.h"
#include "config/CConfigManager.hpp"

using config::CConfigManager;
using msvc6::MsvcString;

namespace {

constexpr char kSemicolonCharacter = ';';
constexpr char kCarriageReturnCharacter = '\r';
constexpr char kSpaceCharacter = ' ';
constexpr char kTabCharacter = '\t';
/* the CR LF that ends a line: the position moves past both bytes */
constexpr int32_t kLineEndLength = 2;

} /* namespace */

/* 0x596E70 (stdcall, four stack arguments; ret 0x10; returns the result) */
MsvcString *CC_STDCALL CConfigManager::ReadLine(MsvcString *result, const char *text, int32_t *position, const int32_t *end)
{
    const bool isComment = text[*position] == kSemicolonCharacter;
    int32_t index = *position;
    int32_t wordStart = -1;

    if (isComment) {
        while (index < *end && text[index] != kCarriageReturnCharacter)
            ++index;
    } else {
        while (index < *end && text[index] != kCarriageReturnCharacter) {
            const char character = text[index];
            if (wordStart < 0 && character != kSpaceCharacter && character != kTabCharacter)
                wordStart = index;
            ++index;
        }
    }

    *position = index + kLineEndLength;
    if (wordStart < 0) {
        result->InitEmpty();
    } else {
        /* the original zeroes the fields of the result before the assign (the result is not yet built) */
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        result->Assign(text + wordStart, static_cast<unsigned>(index - wordStart));
    }
    return result;
}

/* hook thunk of 0x596E70 (stdcall, ret 0x10; returns the result in eax) */
MsvcString *CC_STDCALL S4R_CConfigManager_ReadLine(MsvcString *result, const char *text, int32_t *position, const int32_t *end)
{
    MsvcString *returned = CConfigManager::ReadLine(result, text, position, end);
    S4R_NO_TAIL_JUMP();
    return returned;
}
