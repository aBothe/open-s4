/*
 * config/CConfigManager_ParseSectionLines.cpp - CConfigManager::ParseSectionLines (0x5970A0): reads the key lines of one section
 * of a configuration text, up to the next header or the closing brace.
 *
 * Original: 0x5970A0 (thiscall, four stack arguments: the section (ConfigSection *), the text (const char *), the position (int *)
 * and the end (const int *); ret 0x10; no result: its callers, ParseSections 0x596900 and LoadFileSections 0x596A70, ignore eax).
 * The listing is the reference. Its shape:
 *   A. while the position is below the end: the next line is read (ReadLine 0x596E70). An empty line (a comment or blanks) goes on.
 *      A line that starts with '}' or '[' is given back: the position is set to where that line began, and the function returns,
 *      so the caller reads the header or the brace. A line that starts with '{' opens a block (B). Any other line is skipped.
 *   B. the block: while the position is below the end: the next line is read; an empty line goes on; a line that starts with '}'
 *      closes the block and the function returns (that line is consumed). Any other line is parsed by ParseConfigEntry (0x597600)
 *      and stored by its kind: 1 an int (atoi of the operand, or the lookup of the operand when it has '<', 0x597DC0), 2 an int
 *      array, 3 a float (atof), 4 a string. Kind 0 (no '=') is ignored.
 *   Kind 2: the operand is the count in the brackets (atoi). A count of 0 or less stores nothing; more than 0xFF is 0xFF. The values
 *      are read from the line (ParseIntList 0x597B80), then from the following lines while fewer than the count are read and the
 *      text has more. The array is stored with the count as its length (StoreIntArray 0x595810). Bug of the original kept: the
 *      listing does not clear the array, so the values past the ones read are whatever the stack holds, and they are stored too.
 *   Release of the strings (bug-for-bug with the listing): a header or brace that ends the section (A) or the block (B) releases
 *   the three locals with _Tidy (Free). The end of the text releases them with the inlined ReleaseShared. The temporary of the
 *   kind 2 loop is released with ReleaseShared as well; the temporaries of the A and B loops with _Tidy.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"

using config::CConfigManager;
using config::ConfigSection;
using msvc6::MsvcString;

namespace {

constexpr char kOpeningBrace = '{';
constexpr char kClosingBrace = '}';
constexpr char kHeaderOpen = '[';
constexpr char kLessThan = '<';
/* the count of an int array is clamped to this many elements (the array has room for no more) */
constexpr int32_t kMaximumIntListElements = 0xFF;

/* the MSVCRT atoi (import 0x5C176C), cdecl */
int CrtAtoi(const char *text)
{
    return ((int(CC_CDECL *)(const char *))IAT_PTR(EXE_ADDRESS(0x005C176C)))(text);
}

/* std::string::find(character, 0) == 0: the first character of the text is the character */
bool StartsWithCharacter(const MsvcString *text, char character)
{
    return static_cast<int32_t>(msvcp_string_find(text, &character, 0, 1)) == 0;
}

/* std::string::find(character, 0) found the character somewhere in the text */
bool ContainsCharacter(const MsvcString *text, char character)
{
    return static_cast<int32_t>(msvcp_string_find(text, &character, 0, 1)) >= 0;
}

/* the temporary of ReadNextLine: the A and B loops release it with _Tidy (Free), the kind 2 loop with the inlined ReleaseShared */
void ReleaseTemporary(MsvcString *temporary, bool sharedRelease)
{
    if (sharedRelease)
        temporary->ReleaseShared();
    else
        temporary->Free();
}

/* line = the next line of the text: ReadLine into a temporary, copied into the line, then the temporary is released */
void ReadNextLine(MsvcString *line, const char *text, int32_t *position, const int32_t *end, bool sharedRelease)
{
    MsvcString temporary;
    temporary.InitEmpty();
    msvc6::UnwindGuard releaseTemporary([&temporary, sharedRelease] { ReleaseTemporary(&temporary, sharedRelease); });
    CConfigManager::ReadLine(&temporary, text, position, end);
    line->Assign(temporary);
    releaseTemporary.Dismiss();
    ReleaseTemporary(&temporary, sharedRelease);
}

/* kind 1 of ParseConfigEntry: an int value. An operand with '<' is looked up (LookupDelimitedValue changes the operand), any other
 * operand is read by atoi */
void StoreIntValue(CConfigManager &manager, ConfigSection *section, MsvcString *key, MsvcString *operand)
{
    const int32_t value = ContainsCharacter(operand, kLessThan) ? manager.LookupDelimitedValue(operand) : CrtAtoi(operand->CStr());
    section->StoreInt(key, value);
}

/* kind 2 of ParseConfigEntry: an int array of the count in the operand. The values come from the line and from the following lines
 * while fewer than the count are read and the text has more; empty lines are passed over */
void StoreIntList(CConfigManager &manager, ConfigSection *section, const char *text, int32_t *position, const int32_t *end,
                  MsvcString *line, MsvcString *key, MsvcString *operand)
{
    int32_t maximum = CrtAtoi(operand->CStr());
    if (maximum <= 0)
        return;
    if (maximum > kMaximumIntListElements)
        maximum = kMaximumIntListElements;

    int32_t values[kMaximumIntListElements];
    int32_t count = 0;
    manager.ParseIntList(line, values, &count, &maximum);
    while (count < maximum && *position < *end) {
        ReadNextLine(line, text, position, end, true);
        if (line->len > 0)
            manager.ParseIntList(line, values, &count, &maximum);
    }
    section->StoreIntArray(key, values, static_cast<uint32_t>(maximum));
}

/* the lines of a block (the listing's B loop): key = value lines up to a line that starts with '}' or the end of the text.
 * Returns true when a '}' closed the block */
bool ParseBlockLines(CConfigManager &manager, ConfigSection *section, const char *text, int32_t *position, const int32_t *end,
                     MsvcString *line, MsvcString *key, MsvcString *operand)
{
    while (*position < *end) {
        ReadNextLine(line, text, position, end, false);
        if (line->len == 0)
            continue;
        if (StartsWithCharacter(line, kClosingBrace))
            return true;

        const int32_t kind = CConfigManager::ParseConfigEntry(line, key, operand);
        switch (kind) {
        case 1:
            StoreIntValue(manager, section, key, operand);
            break;
        case 2:
            StoreIntList(manager, section, text, position, end, line, key, operand);
            break;
        case 3:
            section->StoreFloat(key, static_cast<float>(crt_atof(operand->CStr())));
            break;
        case 4:
            section->StoreString(key, operand);
            break;
        default:
            break;
        }
    }
    return false;
}

} /* namespace */

/* 0x5970A0 (thiscall, four stack arguments: the section, the text, the position (int *) and the end (int *); ret 0x10) */
void CConfigManager::ParseSectionLines(ConfigSection *section, const char *text, int32_t *position, const int32_t *end)
{
    MsvcString line;
    line.InitEmpty();
    msvc6::UnwindGuard releaseLine([&line] { line.Free(); });
    MsvcString key;
    key.InitEmpty();
    msvc6::UnwindGuard releaseKey([&key] { key.Free(); });
    MsvcString operand;
    operand.InitEmpty();
    msvc6::UnwindGuard releaseOperand([&operand] { operand.Free(); });

    /* true when a header, a brace that closes the section or the block ended the loop (the listing releases with _Tidy then) */
    bool endedByBrace = false;
    while (*position < *end) {
        const int32_t linePosition = *position;
        ReadNextLine(&line, text, position, end, false);
        if (line.len == 0)
            continue;
        if (StartsWithCharacter(&line, kClosingBrace) || StartsWithCharacter(&line, kHeaderOpen)) {
            /* the header or the brace is read again by the caller */
            *position = linePosition;
            endedByBrace = true;
            break;
        }
        if (StartsWithCharacter(&line, kOpeningBrace)) {
            endedByBrace = ParseBlockLines(*this, section, text, position, end, &line, &key, &operand);
            break;
        }
    }

    releaseOperand.Dismiss();
    releaseKey.Dismiss();
    releaseLine.Dismiss();
    if (endedByBrace) {
        operand.Free();
        key.Free();
        line.Free();
    } else {
        operand.ReleaseShared();
        key.ReleaseShared();
        line.ReleaseShared();
    }
}

/* hook thunk of 0x5970A0 (thiscall, ret 0x10) */
void CC_THISCALL S4R_CConfigManager_ParseSectionLines(CConfigManager *self, ConfigSection *section, const char *text, int32_t *position,
                                                      const int32_t *end)
{
    self->ParseSectionLines(section, text, position, end);
    S4R_NO_TAIL_JUMP();
}
