/*
 * config/CConfigManager_ParseSections.cpp - CConfigManager::ParseSections (0x596900): reads every section of a configuration
 * text, the "[name]" headers and the key lines after each one.
 *
 * Original: 0x596900 (thiscall, the manager in ecx; two stack arguments: the text (const char *) and its end (int32_t, passed to
 * the callees by address); ret 8; bool in al). Called by the text loader 0x5963E0. The listing is the reference:
 *   - a null text gives false
 *   - the position starts at 0; while it is below the end: the next header name is read (ReadSectionName, 0x596C20) into a
 *     temporary and copied into the section name (which starts as ""); the temporary is released
 *   - a non-empty name is found or created in the section list (FindSection, 0x598180, create); when that gives a section,
 *     the lines up to the next header are parsed into it (ParseSectionLines, 0x5970A0)
 *   - the section name is released at the end, and the result is true
 */
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"

using config::CConfigManager;
using config::ConfigSection;
using msvc6::MsvcString;

/* 0x596900 (thiscall, two stack arguments: the text and the end; ret 8; returns bool in al) */
bool CConfigManager::ParseSections(const char *text, int32_t end)
{
    if (text == nullptr)
        return false;

    int32_t position = 0;
    MsvcString sectionName;
    sectionName.InitEmpty();
    msvc6::UnwindGuard releaseSectionName([&sectionName] { sectionName.Free(); });

    while (position < end) {
        MsvcString headerName;
        headerName.InitEmpty();
        msvc6::UnwindGuard releaseHeaderName([&headerName] { headerName.Free(); });
        ReadSectionName(&headerName, text, &position, &end);
        sectionName.Assign(headerName);
        releaseHeaderName.Dismiss();
        headerName.ReleaseShared();

        if (sectionName.len != 0) {
            ConfigSection *section = FindSection(&sectionName, true);
            if (section != nullptr)
                ParseSectionLines(section, text, &position, &end);
        }
    }

    releaseSectionName.Dismiss();
    sectionName.ReleaseShared();
    return true;
}

/* hook thunk of 0x596900 (thiscall, ret 8; bool in al) */
bool CC_THISCALL S4R_CConfigManager_ParseSections(CConfigManager *self, const char *text, int32_t end)
{
    const bool parsed = self->ParseSections(text, end);
    S4R_NO_TAIL_JUMP();
    return parsed;
}
