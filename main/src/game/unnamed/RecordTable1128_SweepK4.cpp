/* game/unnamed/RecordTable1128_SweepK4.cpp - the accessors of RecordTable1128_SweepK4.hpp */
#include "msvc6.h"
#include "game/unnamed/RecordTable1128_SweepK4.hpp"

namespace {

constexpr uint32_t kRecordStride = 0x1128u; /* 549 * 8 in the original's lea arithmetic */

/* record recordIndex of the table; the 32-bit multiplication wraps as the original's */
inline uint8_t *RecordAt(void *table, uint32_t recordIndex)
{
    return reinterpret_cast<uint8_t *>(table) + static_cast<uint32_t>(recordIndex * kRecordStride);
}

inline uint32_t ReadDword(uint8_t *address)
{
    return *reinterpret_cast<uint32_t *>(address);
}

/* the dword number dwordNumber of a record, starting at fieldOffset (4 * dwordNumber, as the original's [reg * 4 + off]) */
inline uint32_t ReadDwordNumber(void *table, uint32_t recordIndex, uint32_t fieldOffset, uint32_t dwordNumber)
{
    return ReadDword(RecordAt(table, recordIndex) + fieldOffset + 4u * dwordNumber);
}

} /* namespace */

/* 0x4B8F60 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtAB4(void *table, uint32_t recordIndex)
{
    return ReadDword(RecordAt(table, recordIndex) + 0xAB4u);
}

/* 0x4B9000 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtB64(void *table, uint32_t recordIndex)
{
    return ReadDword(RecordAt(table, recordIndex) + 0xB64u);
}

/* 0x4B9180 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAt118(void *table, uint32_t recordIndex)
{
    return ReadDword(RecordAt(table, recordIndex) + 0x118u);
}

/* 0x4B9400 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAt610(void *table, uint32_t recordIndex)
{
    return ReadDword(RecordAt(table, recordIndex) + 0x610u);
}

/* 0x4B9590 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAt8B0(void *table, uint32_t recordIndex)
{
    return ReadDword(RecordAt(table, recordIndex) + 0x8B0u);
}

/* 0x4B9760 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtB80(void *table, uint32_t recordIndex)
{
    return ReadDword(RecordAt(table, recordIndex) + 0xB80u);
}

/* 0x4B9800 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtB9C(void *table, uint32_t recordIndex)
{
    return ReadDword(RecordAt(table, recordIndex) + 0xB9Cu);
}

/* 0x4B9160 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAt4(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return ReadDwordNumber(table, recordIndex, 4u, dwordNumber);
}

/* 0x4B9730 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtB68(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return ReadDwordNumber(table, recordIndex, 0xB68u, dwordNumber);
}

/* 0x4B9870 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtC20(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return ReadDwordNumber(table, recordIndex, 0xC20u, dwordNumber);
}

/* 0x4B9910 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtD30(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return ReadDwordNumber(table, recordIndex, 0xD30u, dwordNumber);
}

/* 0x4B99F0 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtE44(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return ReadDwordNumber(table, recordIndex, 0xE44u, dwordNumber);
}

/* 0x4B9A90 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtF54(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return ReadDwordNumber(table, recordIndex, 0xF54u, dwordNumber);
}

/* 0x4B95B0 (thiscall, two arguments; ret 8; the byte is zero-extended into eax). The byte number is not scaled. */
uint32_t CC_THISCALL S4R_RecordTable1128_ByteNumberAtBCC(void *table, uint32_t recordIndex, uint32_t byteNumber)
{
    return *(RecordAt(table, recordIndex) + 0xBCCu + byteNumber);
}

/* 0x4BA260 (thiscall, two arguments; ret 8) */
void CC_THISCALL S4R_RecordTable1128_SetDwordAt106C(void *table, uint32_t recordIndex, uint32_t value)
{
    *reinterpret_cast<uint32_t *>(RecordAt(table, recordIndex) + 0x106Cu) = value;
}
