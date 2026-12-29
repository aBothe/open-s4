/* io/stream/StreamPosition.hpp - std::fpos of the savegame streams (MSVCP60): an offset, a C file position and the
   conversion state. 0x18 bytes, passed by value to istream::seekg; declared with dwords so that it stays 4-aligned. */
#ifndef S4R_STREAMPOSITION_HPP
#define S4R_STREAMPOSITION_HPP

#include "msvc6.h"
#include "msvc6_msvcp.h"

namespace io::stream {

struct StreamPosition {
    long     offset;         /* +0x00 */
    uint32_t pad04;
    uint32_t filePosLow;     /* +0x08: the fpos_t */
    uint32_t filePosHigh;    /* +0x0C */
    int      conversionState; /* +0x10 */
    uint32_t pad14;

    /* std::mbstate_t _Stz of the exe's fpos template (a static of S4_Main) */
    static int &ZeroState() { static int value{}; return value; } /* 0xA34100 */

    /* 0x410800 (the fpos(streamoff) constructor, inlined at most sites): the file position is std::_Fpz, the state _Stz read
       under a _Lockit */
    static StreamPosition At(long off)
    {
        StreamPosition position;
        position.offset = off;
        position.pad04 = 0;
        const int64_t zero = *msvcp_fpz;
        position.filePosLow = static_cast<uint32_t>(zero);
        position.filePosHigh = static_cast<uint32_t>(static_cast<uint64_t>(zero) >> 32);
        uint8_t lock[4];
        msvcp_lockit_ctor(lock);
        position.conversionState = ZeroState();
        msvcp_lockit_dtor(lock);
        position.pad14 = 0;
        return position;
    }

    /* the fpos to streamoff conversion: the offset plus the low dword of the file position */
    long Offset() const { return offset + static_cast<long>(filePosLow); }
};

static_assert(sizeof(StreamPosition) == 0x18, "std::fpos is 0x18 bytes");

}

#endif
