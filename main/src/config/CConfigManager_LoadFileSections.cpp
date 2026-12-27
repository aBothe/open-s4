/*
 * config/CConfigManager_LoadFileSections.cpp - CConfigManager::LoadFileSections (0x596A70): the core of the configuration file
 * load. Reads the sections of an encoded text file into the manager, optionally only the one section that is asked for.
 *
 * Original: 0x596A70 (thiscall, the manager in ecx; two stack arguments: the file (CEncodedTextFile *) and the section name
 * (const char *, null for every section); ret 8; bool in al). Called by LoadFileImpl (0x5966F0, the slot-16 body). The listing
 * is the reference:
 *   - a file without text gives false
 *   - the length of the file is the end; while the position is below it: the next header name is read (ReadSectionName,
 *     0x596C20) and copied into the section name (which starts as "")
 *   - a non-empty name is taken when no section is asked for, or when it is equal to the asked section (_stricmp); the section
 *     is then found or created (FindSection, 0x598180, create) and its lines are parsed (ParseSectionLines, 0x5970A0)
 *   - the header name is released after each copy; the section name is released at the end, and the result is true
 * The file's text and length are read through the getters 0x5A3010 and 0x5A3020 (plain loads of the object's fields).
 */
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "config/CEncodedTextFile.hpp"
#include "config/CConfigManager.hpp"

using config::CConfigManager;
using config::CEncodedTextFile;
using config::ConfigSection;
using msvc6::MsvcString;

/* 0x596A70 (thiscall, two stack arguments: the file and the section; ret 8; returns bool in al) */
bool CConfigManager::LoadFileSections(CEncodedTextFile *file, const char *section)
{
    const char *text = file->text;
    if (text == nullptr)
        return false;

    int32_t length = file->length;
    int32_t position = 0;
    MsvcString sectionName;
    sectionName.InitEmpty();
    msvc6::UnwindGuard releaseSectionName([&sectionName] { sectionName.Free(); });

    while (position < length) {
        MsvcString headerName;
        headerName.InitEmpty();
        msvc6::UnwindGuard releaseHeaderName([&headerName] { headerName.Free(); });
        ReadSectionName(&headerName, text, &position, &length);
        sectionName.Assign(headerName);
        releaseHeaderName.Dismiss();
        headerName.ReleaseShared();

        const bool wanted = section == nullptr || crt_stricmp(sectionName.CStr(), section) == 0;
        if (sectionName.len != 0 && wanted) {
            ConfigSection *entry = FindSection(&sectionName, true);
            if (entry != nullptr)
                ParseSectionLines(entry, text, &position, &length);
        }
    }

    releaseSectionName.Dismiss();
    sectionName.ReleaseShared();
    return true;
}

/* hook thunk of 0x596A70 (thiscall, ret 8; bool in al) */
bool CC_THISCALL S4R_CConfigManager_LoadFileSections(CConfigManager *self, CEncodedTextFile *file, const char *section)
{
    const bool loaded = self->LoadFileSections(file, section);
    S4R_NO_TAIL_JUMP();
    return loaded;
}
