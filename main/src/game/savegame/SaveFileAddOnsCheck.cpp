/*
 * SaveFileAddOnsCheck.cpp - 0x4E6750: the add-on check of a save file given by its name ("Save\" + name)
 *
 * Callers: 0x575BEC, 0x5777C9, 0x57BEC8 (the name is a C string, the second argument is the header object of the caller).
 * The original's first argument byte (ebp+0xB, the top byte of the name pointer) is stored only into the padding byte of the
 * two std::string temporaries (the allocator byte), which the library never reads: it is not reproduced.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_msvcp.h"
#include "UnwindGuard.hpp"
#include "io/CMapFile.hpp"
#include "game/map/CMapHeader.hpp"
#include "game/savegame/SaveFileAddOnsCheck.hpp"

using msvc6::CatchAllFrame;
using msvc6::MsvcString;
using msvc6::StringOps;

/* 0x4E6750 (the owner is a guess; a static member, no this) */
bool game::map::CMapHeader::CheckSaveFileAddOns(const char *name, void *header)
{
    if (!name)
        return false;

    /* fileName = "Save" + "\" + name (the original builds it with append(str, 0, npos) of two temporaries) */
    MsvcString fileName;
    fileName.InitEmpty();
    msvc6::UnwindGuard freeFileName([&] { fileName.ReleaseShared(); });
    fileName.Assign("Save");
    {
        MsvcString separator;
        separator.InitEmpty();
        separator.Assign("\\");
        msvcp_string_append_substr(&fileName, &separator, 0, StringOps<char>::Npos());
        separator.Free();
    }
    {
        MsvcString leaf;
        leaf.InitEmpty();
        msvc6::UnwindGuard freeLeaf([&] { leaf.ReleaseShared(); });
        leaf.Assign(name);
        msvcp_string_append_substr(&fileName, &leaf, 0, StringOps<char>::Npos());
    }

    /* the map file object of the original (0x480 bytes): constructed with flag 0, opened with mode 1, no check */
    alignas(8) uint8_t storage[sizeof(io::CMapFile)];
    io::CMapFile *const file = reinterpret_cast<io::CMapFile *>(storage);
    S4R_CMapFile_ctor(file, 0);

    /* catch (...) of the original: the object is closed in both cases and the result is false after an exception */
    volatile bool ok = false;
    volatile CatchAllFrame frame;
    if (CATCH_ALL_TRY(frame)) {
        S4R_CMapFile_Open(file, &fileName, 1, 0);
        ok = S4R_MapAddOnsAvailable(file, header);
        CatchAll_End(frame);
    }
    S4R_CMapFile_Close(file);
    S4R_CMapFile_dtor(file);
    return ok;
}

/* the hook entry: the member above */
bool CC_CDECL S4R_CheckSaveFileAddOns(const char *name, void *header)
{
    return game::map::CMapHeader::CheckSaveFileAddOns(name, header);
}
