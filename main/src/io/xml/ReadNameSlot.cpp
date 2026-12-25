/**
 * @file ReadNameSlot.cpp
 * @brief ReadNameSlot: the name slot of the declaration readers (see ReadNameSlot.hpp)
 */

#include "io/xml/ReadNameSlot.hpp"
#include "io/xml/NameToken.hpp"

namespace io {
namespace xml {

namespace {

/* 0x5AFEF6 (operator delete, cdecl, one argument: the block) */
using DeleteBlockFn = void(CC_CDECL *)(void *);
} // namespace

void ReadNameSlot::ReleaseBlock(void *block)
{
    reinterpret_cast<DeleteBlockFn>(0x005AFEF6u)(block);
}

/* 0x58AE20 (ReadName, the rebuilt NameToken::ReadName) */
bool CallReadName(TextLineReader *reader, ReadNameSlot *out)
{
    return S4R_NameToken_ReadName(reader, out);
}

/* 0x58AEE0 (ReadNmtoken, the rebuilt NameToken::ReadNmtoken) */
bool CallReadNmtoken(TextLineReader *reader, ReadNameSlot *out)
{
    return S4R_NameToken_ReadNmtoken(reader, out);
}

} // namespace xml
} // namespace io
