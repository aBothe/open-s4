/* game/unnamed/RecordTable1128_SweepK4.cpp - the accessors of RecordTable1128_SweepK4.hpp */
#include "game/statistics/CStatistic.hpp"
#include "msvc6.h"
#include "game/unnamed/RecordTable1128_SweepK4.hpp"

namespace {

/* the object is CStatistic: its player records are 0x1128 bytes apart from +4 (the index is not checked) */
inline game::statistics::StatisticPlayerRecord &Record(void *table, uint32_t recordIndex)
{
    return static_cast<game::statistics::CStatistic *>(table)->players[recordIndex];
}

} /* namespace */

/* 0x4B8F60 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtAB4(void *table, uint32_t recordIndex)
{
    return Record(table, recordIndex).kindCountTotal;
}

/* 0x4B9000 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtB64(void *table, uint32_t recordIndex)
{
    return Record(table, recordIndex).slotTotalB;
}

/* 0x4B9180 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAt118(void *table, uint32_t recordIndex)
{
    return Record(table, recordIndex).slotCount[1];
}

/* 0x4B9400 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAt610(void *table, uint32_t recordIndex)
{
    return Record(table, recordIndex).ofKindTotal;
}

/* 0x4B9590 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAt8B0(void *table, uint32_t recordIndex)
{
    return Record(table, recordIndex).kindWord764[83];
}

/* 0x4B9760 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtB80(void *table, uint32_t recordIndex)
{
    return Record(table, recordIndex).tableB68Total;
}

/* 0x4B9800 (thiscall, one argument; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtB9C(void *table, uint32_t recordIndex)
{
    return Record(table, recordIndex).slotTotalC;
}

/* 0x4B9160 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAt4(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return Record(table, recordIndex).pairCounts[dwordNumber];
}

/* 0x4B9730 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtB68(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return Record(table, recordIndex).tableB68[dwordNumber];
}

/* 0x4B9870 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtC20(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return Record(table, recordIndex).kindTable1[dwordNumber];
}

/* 0x4B9910 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtD30(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return Record(table, recordIndex).kindTable2[dwordNumber];
}

/* 0x4B99F0 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtE44(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return Record(table, recordIndex).kindTable3[dwordNumber];
}

/* 0x4B9A90 (thiscall, two arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtF54(void *table, uint32_t recordIndex, uint32_t dwordNumber)
{
    return Record(table, recordIndex).kindTable4[dwordNumber];
}

/* 0x4B95B0 (thiscall, two arguments; ret 8; the byte is zero-extended into eax). The byte number is not scaled. */
uint32_t CC_THISCALL S4R_RecordTable1128_ByteNumberAtBCC(void *table, uint32_t recordIndex, uint32_t byteNumber)
{
    return Record(table, recordIndex).padBC8[byteNumber];
}

/* 0x4BA260 (thiscall, two arguments; ret 8) */
void CC_THISCALL S4R_RecordTable1128_SetDwordAt106C(void *table, uint32_t recordIndex, uint32_t value)
{
    Record(table, recordIndex).word1068 = value;
}
