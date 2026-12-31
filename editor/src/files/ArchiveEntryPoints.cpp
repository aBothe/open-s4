/* files/ArchiveEntryPoints.cpp: __fastcall with an unused second argument takes a thiscall's arguments */
#include "files/ArchiveEntryPoints.hpp"

namespace editor {

using io::archive::CLibraryArchive;

void *__fastcall InitialiseArchive(void *, void *, int32_t slotCount)
{
    return CLibraryArchive::Instance().Init(slotCount);
}

int __fastcall MountLibrary(void *, void *, const char *name, uint32_t flags)
{
    return CLibraryArchive::Instance().Mount(name, flags);
}

void __fastcall CloseArchive(void *)
{
    CLibraryArchive::Instance().CloseAll();
}

} // namespace editor
