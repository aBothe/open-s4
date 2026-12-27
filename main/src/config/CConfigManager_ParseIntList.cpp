/*
 * config/CConfigManager_ParseIntList.cpp - CConfigManager::ParseIntList (0x597B80): reads the comma-separated elements of a
 * configuration value into an int array. Called by the line parser 0x5970A0 for the list types of Config\*.cfg.
 *
 * The listing is the reference. Each element is copied into a string of its own (the MSVCP60 substr and assign imports, then
 * the release of the temporary as the original inlines it). An element holding '<' goes to 0x597DC0 (thiscall, the element;
 * ret 4; returns the value); any other element is read by atoi. The first element is stored without a check against *maximum;
 * every later one is checked before its search. The element's string is the empty literal at 0x6829C4 until the first element is
 * copied in.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"

using config::CConfigManager;
using msvc6::MsvcString;

namespace {

constexpr char kComma = ',';
constexpr char kLessThan = '<';

/* std::string::find(character, position, 1): the index of the character, or npos (a signed -1 when it is not there) */
int32_t FindCharacter(const MsvcString *text, char character, uint32_t position)
{
    return static_cast<int32_t>(msvcp_string_find(text, &character, position, 1));
}

/* msvcrt memchr (import 0x5C174C) and atoi (import 0x5C176C), both cdecl */
void *CrtMemchr(const void *block, int value, size_t count)
{
    return ((void *(CC_CDECL *)(const void *, int, size_t))IAT_PTR(0x005C174C))(block, value, count);
}

int CrtAtoi(const char *text)
{
    return ((int(CC_CDECL *)(const char *))IAT_PTR(0x005C176C))(text);
}

} /* namespace */

/* 0x597B80 (thiscall, four stack arguments: the text (const std::string &), the values (int *), the count (int *) and the
   maximum (const int *); ret 0x10). No result: the callers read the count, not eax. */
void CConfigManager::ParseIntList(const MsvcString *text, int32_t *values, int32_t *count, const int32_t *maximum)
{
    /* the element is an empty string first (the literal at 0x6829C4 is ""; _Grow(0, true) and _Eos(0) copy it) */
    MsvcString element;
    element.InitEmpty();
    msvc6::UnwindGuard freeElement([&element] { element.Free(); });
    if (msvcp_string_grow(&element, 0, true))
        msvcp_string_eos(&element, 0);

    int32_t comma = FindCharacter(text, kComma, 0);
    int32_t delimiter = -1; /* the comma that ends the previous element; -1 before the first */
    while (comma >= 0) {
        const uint32_t start = static_cast<uint32_t>(delimiter + 1);
        delimiter = static_cast<int32_t>(start);

        /* element = text.substr(start, comma - start), released as its own temporary */
        MsvcString token;
        msvcp_string_substr(text, &token, start, static_cast<uint32_t>(comma) - start);
        msvc6::UnwindGuard freeToken([&token] { token.Free(); });
        MSVCP60_AssignStr(&element, &token, 0, MSVCP60_npos);
        freeToken.Dismiss();
        token.ReleaseShared();

        const int32_t lessThan = FindCharacter(&element, kLessThan, 0);
        const int32_t value = lessThan >= 0
                                  ? ((int32_t(CC_THISCALL *)(CConfigManager *, const MsvcString *))0x00597DC0)(this, &element)
                                  : CrtAtoi(element.CStr());
        values[*count] = value;
        *count += 1;

        /* the next comma is searched from the element's start; no more text or no comma ends the list */
        if (start >= text->len)
            break;
        uint32_t remaining = text->len - start;
        if (remaining < 1)
            break;
        const char *cursor = text->ptr + start;
        const char *found = nullptr;
        for (;;) {
            found = static_cast<const char *>(CrtMemchr(cursor, kComma, remaining));
            if (found == nullptr || *found == kComma)
                break;
            remaining -= static_cast<uint32_t>(found + 1 - cursor);
            cursor = found + 1;
        }
        if (found == nullptr)
            break;
        delimiter = static_cast<int32_t>(found - text->ptr);
        if (delimiter < 0)
            break;
        if (*count >= *maximum)
            break;
        comma = FindCharacter(text, kComma, static_cast<uint32_t>(delimiter) + 1);
    }

    element.ReleaseShared();
    freeElement.Dismiss();
}

/* hook thunk of 0x597B80 (thiscall, ret 0x10) */
void CC_THISCALL S4R_CConfigManager_ParseIntList(CConfigManager *self, const MsvcString *text, int32_t *values, int32_t *count, const int32_t *maximum)
{
    self->ParseIntList(text, values, count, maximum);
    S4R_NO_TAIL_JUMP();
}
