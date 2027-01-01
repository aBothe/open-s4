/*
 * config/CConfigManager_ParseCommandLineSection.cpp - CConfigManager::SetCommandLine (0x5963E0, virtual slot 2 of 0x604EF0): the
 * command line as a configuration section. The text "[section]", "{", one argument per line, "}" is built (every line ends with
 * CR LF) and parsed with ParseSections (0x596900).
 *
 * Original: 0x5963E0 (thiscall, the manager in ecx; three stack arguments: the section name (const char *), the argument count
 * (int32_t: the loop test is signed) and the argument strings (char **); ret 0xC; bool in al). Its only caller found is
 * S4R_RegisterConfigTables (0x4EBD70, startup.cpp), which passes "COMMANDLINE" and util::SCommandLine::Argc() and Argv().
 * The listing is the reference:
 *   - the text starts as "" (the allocator byte of each string is written 0 by InitEmpty, as for every string here; the byte is
 *     not read by the library)
 *   - the text becomes "[" + section + "]" + CR LF + "{" + CR LF; then, for each argument, its text and CR LF (an empty argument
 *     adds nothing); then "}" + CR LF
 *   - ParseSections gets the text (a text without a buffer is "") and its length; its result is the result
 * The line break is released before the text, on the normal path and in the unwind map (state 1 then state 0).
 */
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"

using config::CConfigManager;
using msvc6::MsvcString;

namespace {

/* std::string::append(const char *, unsigned) (0x5C13BC) */
void AppendText(MsvcString &target, const char *text, unsigned count)
{
    target.Append(text, count);
}

/* std::string::append(const std::string &, 0, npos) (0x5C14AC): the whole line break */
void AppendLineBreak(MsvcString &target, const MsvcString &lineBreak)
{
    target.Append(lineBreak);
}

} /* namespace */

/* 0x5963E0 (thiscall, three stack arguments: the section, the argument count and the arguments; ret 0xC; returns bool in al) */
bool CConfigManager::ParseCommandLineSection(const char *section, int32_t argumentCount, char **arguments)
{
    MsvcString text;
    text.InitEmpty();
    text.Assign("", 0);
    msvc6::UnwindGuard releaseText([&text] { text.Free(); });

    MsvcString lineBreak;
    lineBreak.InitEmpty();
    lineBreak.Assign("\r\n", 2);
    msvc6::UnwindGuard releaseLineBreak([&lineBreak] { lineBreak.Free(); });

    text.Assign("[", 1);
    AppendText(text, section, (unsigned)strlen(section));
    AppendText(text, "]", 1);
    AppendLineBreak(text, lineBreak);
    AppendText(text, "{", 1);
    AppendLineBreak(text, lineBreak);
    for (int32_t index = 0; index < argumentCount; ++index) {
        /* bug of the original kept: a null argument is passed to strlen */
        const char *argument = arguments[index];
        if (argument == nullptr) /* bug of the original fixed: strlen of a null argument */
            continue;
        AppendText(text, argument, (unsigned)strlen(argument));
        AppendLineBreak(text, lineBreak);
    }
    AppendText(text, "}", 1);
    AppendLineBreak(text, lineBreak);

    const char *parsedText = text.CStr();
    const bool parsed = ParseSections(parsedText, (int32_t)strlen(parsedText));

    releaseLineBreak.Dismiss();
    lineBreak.ReleaseShared();
    releaseText.Dismiss();
    text.ReleaseShared();
    return parsed;
}

/* hook thunk of 0x5963E0 (thiscall, ret 0xC; bool in al) */
bool CC_THISCALL S4R_CConfigManager_SetCommandLine(CConfigManager *self, const char *section, int32_t argumentCount, char **arguments)
{
    const bool parsed = self->ParseCommandLineSection(section, argumentCount, arguments);
    S4R_NO_TAIL_JUMP();
    return parsed;
}
