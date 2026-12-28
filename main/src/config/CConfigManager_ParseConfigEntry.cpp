/*
 * config/CConfigManager_ParseConfigEntry.cpp - CConfigManager::ParseConfigEntry (0x597600): splits one configuration line
 * "name[index] = value" (or "name = value") into its parts and tells the kind of the value. Called by the line parser 0x5970A0.
 *
 * The listing is the reference. The three arguments are std::string objects of the caller, changed in place:
 *   line     the rest of the line after the '=' (kind 2 also trims it, and it keeps the value of a bracketed name)
 *   key      the name: the text before the '=', cut at its first blank or tab, and before '[' when there is one
 *   operand  the text inside the brackets (kind 2), or the trimmed value (kinds 1, 3 and 4)
 * The kind (the result): 0 no '=' in the line, 2 a bracketed name, 3 a value with a '.', 4 a value in double quotes,
 * 1 any other value. The unwind actions of the original destroy the temporaries; the normal path releases them as the listing does.
 *
 * Bug of the original kept: the trailing blanks of the operand are not trimmed, because the scan starts at the terminator
 * (text[length] is '\0', not a blank); the operand keeps them.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"

using config::CConfigManager;
using msvc6::MsvcString;

namespace {

constexpr char kEqualsSign[] = "=";
constexpr char kBlank[] = " ";
constexpr char kOpenBracket[] = "[";
constexpr char kCloseBracket[] = "]";
constexpr char kTabCharacter = '\t';
constexpr char kSpaceCharacter = ' ';
constexpr char kQuoteCharacter = '"';
constexpr char kDotCharacter = '.';
constexpr uint8_t kSharedCountLimit = 0xFE; /* a buffer whose count is this or more is copied, not shared */

/* std::string::find(literal, position, length): the index, or npos as a signed -1 */
int32_t FindText(const MsvcString *text, const char *literal, uint32_t length, uint32_t position)
{
    return static_cast<int32_t>(msvcp_string_find(text, literal, position, length));
}

int32_t FindCharacter(const MsvcString *text, char character, uint32_t position)
{
    return FindText(text, &character, 1, position);
}

/* the first index that is neither a blank nor a tab; 0 when there is none (the leading blanks are skipped) */
uint32_t FirstNonBlankIndex(const MsvcString *text)
{
    const char *characters = text->CStr();
    for (uint32_t index = 0; index < text->len; ++index) {
        if (characters[index] != kSpaceCharacter && characters[index] != kTabCharacter)
            return index;
    }
    return 0;
}

/* the end of the text without its trailing blanks, read from the terminator backwards: text[len] is '\0', so this is len
 * (the listing's scan; kept) */
uint32_t TrailingEndIndex(const MsvcString *text)
{
    const char *characters = text->CStr();
    uint32_t index = text->len;
    while (index > 0) {
        const char character = characters[index];
        if (character != kSpaceCharacter && character != kTabCharacter)
            return index;
        --index;
    }
    return 0;
}

/* the first quote (or dot) at or after the start of the text, found with memchr (import 0x5C174C) as the listing searches it */
const char *FindCharacterMemchr(const MsvcString *text, char character)
{
    const char *cursor = text->CStr();
    uint32_t remaining = text->len;
    if (remaining < 1)
        return nullptr;
    const char *found = static_cast<const char *>(
        ((void *(CC_CDECL *)(const void *, int, size_t))IAT_PTR(EXE_ADDRESS(0x005C174C)))(cursor, character, remaining));
    while (found != nullptr && *found != character) {
        remaining -= static_cast<uint32_t>(found + 1 - cursor);
        cursor = found + 1;
        found = static_cast<const char *>(
            ((void *(CC_CDECL *)(const void *, int, size_t))IAT_PTR(EXE_ADDRESS(0x005C174C)))(cursor, character, remaining));
    }
    return found;
}

/* target = source.substr(offset, count), then target.assign(temporary, 0, npos). The temporary is released after the assign:
 * with the MSVCP destructor when freeTemporary is set (the listing's _Tidy(true)), else by the inline release. */
void AssignSubstring(MsvcString *target, const MsvcString *source, uint32_t offset, uint32_t count, bool freeTemporary)
{
    MsvcString temporary;
    msvcp_string_substr(source, &temporary, offset, count);
    msvc6::UnwindGuard releaseTemporary([&temporary] { temporary.Free(); });
    MSVCP60_AssignStr(target, &temporary, 0, MSVCP60_npos);
    releaseTemporary.Dismiss();
    if (freeTemporary)
        temporary.Free();
    else
        temporary.ReleaseShared();
}

} /* namespace */

/* 0x597600 (stdcall, three stack arguments: the line, the key, the operand (std::string &); ret 0xC; returns the kind in eax).
   The original ignores ecx, so the call is stdcall. */
int32_t CC_STDCALL CConfigManager::ParseConfigEntry(MsvcString *line, MsvcString *key, MsvcString *operand)
{
    const int32_t equalsIndex = FindText(line, kEqualsSign, 1, 0);
    if (equalsIndex < 0)
        return 0;
    AssignSubstring(key, line, 0, static_cast<uint32_t>(equalsIndex), true);

    /* the name ends at its first blank or tab (the positive positions only: a blank or a tab at 0 keeps the name) */
    const int32_t blankIndex = FindText(key, kBlank, 1, 0);
    const int32_t tabIndex = FindCharacter(key, kTabCharacter, 0);
    const int32_t nameEnd = blankIndex > 0 ? ((tabIndex > 0 && blankIndex >= tabIndex) ? tabIndex : blankIndex) : tabIndex;
    if (nameEnd > 0)
        AssignSubstring(key, key, 0, static_cast<uint32_t>(nameEnd), true);

    const int32_t bracketIndex = FindText(key, kOpenBracket, 1, 0);
    uint32_t kind = 0;
    if (bracketIndex > 0) {
        /* name[index] = value: the index goes to operand, the name before '[' stays in key, the value is the rest of the line */
        const int32_t closeBracketIndex = FindText(key, kCloseBracket, 1, 0);
        AssignSubstring(operand, key, static_cast<uint32_t>(bracketIndex) + 1,
                        static_cast<uint32_t>(closeBracketIndex) - static_cast<uint32_t>(bracketIndex) - 1, true);
        AssignSubstring(key, key, 0, static_cast<uint32_t>(bracketIndex), true);
        AssignSubstring(line, line, static_cast<uint32_t>(equalsIndex) + 1,
                        line->len - static_cast<uint32_t>(equalsIndex) - 1, true);
        const uint32_t start = FirstNonBlankIndex(line);
        AssignSubstring(line, line, start, line->len - start, true);
        kind = 2;
    } else {
        /* name = value: the value (the rest of the line) goes to operand and is trimmed there */
        AssignSubstring(operand, line, static_cast<uint32_t>(equalsIndex) + 1, line->len, true);
        const uint32_t start = FirstNonBlankIndex(operand);
        const uint32_t end = TrailingEndIndex(operand);
        AssignSubstring(operand, operand, start, end, false);

        const char *quote = FindCharacterMemchr(operand, kQuoteCharacter);
        if (quote != nullptr) {
            /* a quoted value: the text between the quotes replaces the operand when it is not empty */
            MsvcString unquoted;
            msvcp_string_substr(operand, &unquoted, 1, operand->len - 2);
            const uint32_t count = unquoted.len;
            if (count > 0 && *(reinterpret_cast<uint8_t *>(unquoted.ptr) - 1) < kSharedCountLimit) {
                /* share the buffer: the operand takes it over, and the count of the buffer goes up */
                operand->Free();
                operand->ptr = unquoted.ptr;
                operand->len = unquoted.len;
                operand->res = unquoted.res;
                ++*(reinterpret_cast<uint8_t *>(unquoted.ptr) - 1);
            } else {
                if (msvcp_string_grow(operand, count, true)) {
                    const char *source = unquoted.CStr();
                    for (uint32_t index = 0; index < count; ++index)
                        operand->ptr[index] = source[index];
                    operand->len = count;
                    operand->ptr[count] = '\0';
                }
            }
            unquoted.ReleaseShared();
            kind = 4;
        } else {
            const char *dot = FindCharacterMemchr(operand, kDotCharacter);
            kind = dot != nullptr ? 3 : 1;
        }
    }
    return static_cast<int32_t>(kind);
}

/* hook thunk of 0x597600 (stdcall, ret 0xC; returns the kind in eax) */
int32_t CC_STDCALL S4R_CConfigManager_ParseConfigEntry(MsvcString *line, MsvcString *key, MsvcString *operand)
{
    const int32_t kind = CConfigManager::ParseConfigEntry(line, key, operand);
    S4R_NO_TAIL_JUMP();
    return kind;
}
