/* util/Crc32.cpp - the hook entry of the checksum 0x4E99D0 (util::Crc32::Checksum16). */
#include "util/Crc32.hpp"

namespace util {

/* 0x406A30 (cdecl, ret; 0x407FB0 is the same code) */
void Crc32::InitTable()
{
    uint8_t &flag = *reinterpret_cast<uint8_t *>(0x00A34104);
    if ((flag & 1) == 0) {
        flag |= 1;
        uint32_t *table = reinterpret_cast<uint32_t *>(0x00A34120);
        for (uint32_t index = 0; index < 256; ++index) {
            /* the 8 bits of index, reversed, in the high byte */
            uint32_t value = 0;
            for (int k = 0; k < 8; ++k) {
                if ((index >> k) & 1)
                    value |= 1u << (7 - k);
            }
            value <<= 8;
            /* eight steps of the polynomial 0x8005 (only bit 15 is tested, so the upper bits do not matter) */
            for (int k = 0; k < 8; ++k)
                value = (value & 0x8000) ? ((value << 1) ^ 0x8005) : (value << 1);
            /* the 16 bits reversed */
            uint32_t reversed = 0;
            for (int k = 0; k < 16; ++k) {
                if ((value >> k) & 1)
                    reversed |= 1u << (15 - k);
            }
            table[index] = reversed & 0xffff;
        }
    }
    /* the CRT registration of the no-op 0x406B00 (the result is not used) */
    ((int32_t(CC_CDECL *)(void *))0x005B0204)(reinterpret_cast<void *>(0x00406B00));
}

}

unsigned CC_CDECL S4R_Crc16Swapped(const void *data, int length)
{
    unsigned r = util::Crc32::Checksum16(data, length);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_CDECL S4R_Crc32_InitTable()
{
    util::Crc32::InitTable();
    S4R_NO_TAIL_JUMP();
}
