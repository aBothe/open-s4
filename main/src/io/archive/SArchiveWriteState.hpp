/* io/archive/SArchiveWriteState.hpp - the record state the file writer 0x59CCF0 fills in (0x24 bytes at least; the
 * caller keeps the copy in its frame). The field names are guesses from the accesses of the writer; the offsets
 * are checked by the static_asserts in CLibraryArchive_Write.cpp. */
#ifndef S4R_SARCHIVEWRITESTATE_HPP
#define S4R_SARCHIVEWRITESTATE_HPP

#include "msvc6.h"

namespace io {
namespace archive {

struct SArchiveWriteState {
    uint32_t written;      /* +0x00: the packed size of the file (packed), or the bytes written so far (copied) */
    uint32_t unknown04;    /* +0x04: not accessed by the writer */
    uint32_t total;        /* +0x08: the stored bytes of all the records written through this state */
    uint32_t unknown0C;    /* +0x0C: not accessed by the writer */
    uint32_t count;        /* +0x10: the number of records written (incremented on each success) */
    uint32_t unknown14;    /* +0x14: not accessed by the writer */
    uint32_t flags;        /* +0x18: bit 0 = packed (0x59CE80), bit 1 = encrypted with the archive key (packed only) */
    uint32_t lastWritten;  /* +0x1C: the packed size of the file (packed), or the bytes written so far (copied) */
    uint32_t checksum;     /* +0x20: the record checksum (packed); zeroed when a copy ends */
};

}
}

#endif
