/* files/ArchiveEntryPoints.hpp - the three functions that take S4Editor.exe's archive object (0x4A87B8) as this. The
 * rebuilt file classes use the archive of common\ (CLibraryArchive::Instance()), so these act on that one. */
#ifndef S4E_ARCHIVEENTRYPOINTS_HPP
#define S4E_ARCHIVEENTRYPOINTS_HPP

#include <stdint.h>

#include "io/archive/CLibraryArchive.hpp"

namespace editor {

void *__fastcall InitialiseArchive(void *self, void *unused, int32_t slotCount);
int __fastcall MountLibrary(void *self, void *unused, const char *name, uint32_t flags);
void __fastcall CloseArchive(void *self);

} // namespace editor

#endif
