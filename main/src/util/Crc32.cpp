/* util/Crc32.cpp - the hook entry of the checksum 0x4E99D0 (util::Crc32::Checksum16). */
#include "util/Crc32.hpp"

unsigned CC_CDECL S4R_Crc16Swapped(const void *data, int length)
{
    unsigned r = util::Crc32::Checksum16(data, length);
    S4R_NO_TAIL_JUMP();
    return r;
}
