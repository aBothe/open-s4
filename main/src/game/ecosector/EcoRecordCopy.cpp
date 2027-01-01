/**
 * @file EcoRecordCopy.cpp
 * @brief the copy and fill helpers of the eco sector's 8-byte pairs and 12-byte records (EcoRecordCopy.hpp)
 * @details Verified in the disassembly of S4_Main.exe: the stack arguments are read in place (no ecx use) for the stdcall
 *          helpers, so they take no this. A null destination skips the writes but the cursors still advance, as the original.
 */
#include "msvc6.h"
#include "game/ecosector/EcoRecordCopy.hpp"

namespace game::ecosector {

namespace {

inline uint32_t *Words(uint32_t address)
{
    return reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(address));
}

} /* namespace */

/* 0x49E8D0 and 0x49E9D0: the loop reads the first dword then writes it, then the second (src is advanced by 8, dst too) */
uint32_t EcoRecordCopy::CopyPairRange(uint32_t first, uint32_t last, uint32_t dst)
{
    uint32_t src = first;
    uint32_t out = dst;
    while (src != last) {
        if (out != 0) {
            uint32_t a = *Words(src);
            *Words(out) = a;
            uint32_t b = *Words(src + 4);
            *Words(out + 4) = b;
        }
        src += 8;
        out += 8;
    }
    return out;
}

/* 0x49E910 and 0x49EA10: count is tested unsigned first (a count of 0 returns 0, the original returns the count register);
   the source pair is read again for every copy (the cursor of the source does not move). */
uint32_t EcoRecordCopy::FillPairs(uint32_t dst, uint32_t count, uint32_t src)
{
    if (count == 0)
        return 0;
    uint32_t out = dst;
    for (uint32_t i = 0; i < count; ++i) {
        if (out != 0) {
            uint32_t a = *Words(src);
            *Words(out) = a;
            uint32_t b = *Words(src + 4);
            *Words(out + 4) = b;
        }
        out += 8;
    }
    return out;
}

/* 0x49E940: the three dwords of each record are read and written in order, as the original does */
uint32_t EcoRecordCopy::CopyTripleRange(uint32_t first, uint32_t last, uint32_t dst)
{
    uint32_t src = first;
    uint32_t out = dst;
    while (src != last) {
        if (out != 0) {
            uint32_t a = *Words(src);
            *Words(out) = a;
            uint32_t b = *Words(src + 4);
            *Words(out + 4) = b;
            uint32_t c = *Words(src + 8);
            *Words(out + 8) = c;
        }
        src += 12;
        out += 12;
    }
    return out;
}

/* 0x49E990: as FillPairs, with 12-byte records (the record at src is read again for every copy) */
uint32_t EcoRecordCopy::FillTriples(uint32_t dst, uint32_t count, uint32_t src)
{
    if (count == 0)
        return 0;
    uint32_t out = dst;
    for (uint32_t i = 0; i < count; ++i) {
        if (out != 0) {
            uint32_t a = *Words(src);
            *Words(out) = a;
            uint32_t b = *Words(src + 4);
            *Words(out + 4) = b;
            uint32_t c = *Words(src + 8);
            *Words(out + 8) = c;
        }
        out += 12;
    }
    return out;
}

/* 0x49FC30 and 0x49FC70: eax is dst at the ret in every case */
uint32_t EcoRecordCopy::CopyPair(uint32_t dst, uint32_t src)
{
    if (dst != 0) {
        uint32_t a = *Words(src);
        *Words(dst) = a;
        uint32_t b = *Words(src + 4);
        *Words(dst + 4) = b;
    }
    return dst;
}

/* 0x49FC50: eax is dst at the ret */
uint32_t EcoRecordCopy::CopyTriple(uint32_t dst, uint32_t src)
{
    if (dst != 0) {
        uint32_t a = *Words(src);
        *Words(dst) = a;
        uint32_t b = *Words(src + 4);
        *Words(dst + 4) = b;
        uint32_t c = *Words(src + 8);
        *Words(dst + 8) = c;
    }
    return dst;
}

} /* namespace game::ecosector */

uint32_t CC_STDCALL S4R_EcoRecordCopy_CopyPairRange(uint32_t first, uint32_t last, uint32_t dst)
{
    uint32_t r = game::ecosector::EcoRecordCopy::CopyPairRange(first, last, dst);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0xC here */
    return r;
}

uint32_t CC_STDCALL S4R_EcoRecordCopy_FillPairs(uint32_t dst, uint32_t count, uint32_t src)
{
    uint32_t r = game::ecosector::EcoRecordCopy::FillPairs(dst, count, src);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_EcoRecordCopy_CopyTripleRange(uint32_t first, uint32_t last, uint32_t dst)
{
    uint32_t r = game::ecosector::EcoRecordCopy::CopyTripleRange(first, last, dst);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_EcoRecordCopy_FillTriples(uint32_t dst, uint32_t count, uint32_t src)
{
    uint32_t r = game::ecosector::EcoRecordCopy::FillTriples(dst, count, src);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_CDECL S4R_EcoRecordCopy_CopyPair(uint32_t dst, uint32_t src)
{
    uint32_t r = game::ecosector::EcoRecordCopy::CopyPair(dst, src);
    S4R_NO_TAIL_JUMP();   /* keeps the plain ret here */
    return r;
}

uint32_t CC_CDECL S4R_EcoRecordCopy_CopyTriple(uint32_t dst, uint32_t src)
{
    uint32_t r = game::ecosector::EcoRecordCopy::CopyTriple(dst, src);
    S4R_NO_TAIL_JUMP();
    return r;
}
