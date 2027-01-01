/* EditorApplicationStringTable.cpp - LoadEditorStringTable (0x4050E0) */
#include "application/EditorApplicationFunctions.hpp"

#include <string.h>

#include "application/EditorApplicationGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "util/BoundedText.hpp"

namespace editor::application {

namespace {

/* the distance of the string globals of the table below: 31 bytes each */
constexpr size_t kStringGlobalBytes = 0x1F;

/* 0x408660: LoadStringA of up to three resource ids into their buffers (0x46B014, 0x46B840, 0x46C040); id 0 is skipped.
 * Only the first id is used here, so the other two are 0. cdecl. */
void LoadStringIntoBuffer(uint32_t id)
{
    mainwindow::LoadTextBuffers(id, 0, 0);
}

/* strcpy of the loaded buffer (the original copies strlen + 1 bytes) */
void CopyLoadedStringTo(uintptr_t destination)
{
    util::CopyText(StringGlobal(destination), LoadedStringBuffer(), kStringGlobalBytes);
}

/* strcpy of a string global to another global */
void CopyStringGlobalTo(uintptr_t source, uintptr_t destination)
{
    util::CopyText(StringGlobal(destination), StringGlobal(source), kStringGlobalBytes);
}

} // namespace

/* 0x4050E0 (cdecl, no arguments; ret; returns eax = 0)
 * Loads the editor's UI strings by resource id into the global strings. The order of the loads and copies is the
 * original's: a copy from 0x463788 may read a string that the copy before it wrote. Ids 0x2C - 0x34, 0x1DF - 0x1E2 and
 * 0x36 - 0x39 are used; the names of the globals are unknown. */
int32_t LoadEditorStringTable()
{
    LoadStringIntoBuffer(0x2C);
    CopyLoadedStringTo(0x463790);

    LoadStringIntoBuffer(0x2D);
    CopyLoadedStringTo(0x4637AF);

    LoadStringIntoBuffer(0x2E);
    CopyLoadedStringTo(0x4637CE);
    CopyStringGlobalTo(0x463788, 0x4637ED);

    LoadStringIntoBuffer(0x2F);
    CopyLoadedStringTo(0x46380C);

    LoadStringIntoBuffer(0x30);
    CopyLoadedStringTo(0x46382B);
    CopyStringGlobalTo(0x463788, 0x46384A);

    LoadStringIntoBuffer(0x31);
    CopyLoadedStringTo(0x463869);

    LoadStringIntoBuffer(0x32);
    CopyLoadedStringTo(0x463888);

    LoadStringIntoBuffer(0x33);
    CopyLoadedStringTo(0x4638A7);

    LoadStringIntoBuffer(0x34);
    CopyLoadedStringTo(0x4638C6);

    LoadStringIntoBuffer(0x1DF);
    CopyLoadedStringTo(0x4638E5);

    LoadStringIntoBuffer(0x1E0);
    CopyLoadedStringTo(0x463904);

    LoadStringIntoBuffer(0x1E1);
    CopyLoadedStringTo(0x463923);

    LoadStringIntoBuffer(0x1E2);
    CopyLoadedStringTo(0x463942);
    CopyStringGlobalTo(0x463788, 0x463961);

    LoadStringIntoBuffer(0x36);
    CopyLoadedStringTo(0x463980);

    LoadStringIntoBuffer(0x37);
    CopyLoadedStringTo(0x46399F);

    LoadStringIntoBuffer(0x38);
    CopyLoadedStringTo(0x4639BE);

    LoadStringIntoBuffer(0x39);
    CopyLoadedStringTo(0x4639DD);

    return 0;
}

} // namespace editor::application
