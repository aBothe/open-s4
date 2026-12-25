/**
 * @file ReadNameSlot.cpp
 * @brief ReadNameSlot: the name slot of the declaration readers (see ReadNameSlot.hpp)
 */

#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

namespace {

/* 0x5AFEF6 (operator delete, cdecl, one argument: the block) */
using DeleteBlockFn = void(CC_CDECL *)(void *);
/* 0x58AE20 (ReadName; thiscall, the reader in ecx, one argument: the slot; ret 4; bool in al) */
using ReadNameFn = bool(CC_THISCALL *)(TextLineReader *, ReadNameSlot *);
/* 0x58AEE0 (ReadNmtoken; same convention as ReadName) */
using ReadNmtokenFn = bool(CC_THISCALL *)(TextLineReader *, ReadNameSlot *);

} // namespace

void ReadNameSlot::ReleaseBlock(void *block)
{
    reinterpret_cast<DeleteBlockFn>(0x005AFEF6u)(block);
}

bool CallReadName(TextLineReader *reader, ReadNameSlot *out)
{
    return reinterpret_cast<ReadNameFn>(0x0058AE20u)(reader, out);
}

bool CallReadNmtoken(TextLineReader *reader, ReadNameSlot *out)
{
    return reinterpret_cast<ReadNmtokenFn>(0x0058AEE0u)(reader, out);
}

} // namespace xml
} // namespace io
