/*
 * EcoLinkedRecord.cpp - EcoLinkedRecord of EconomyAI.dll (see EcoLinkedRecord.hpp). The destructor 0x198140B0 only stores the
 * base vtable.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoLinkedRecord.hpp"

namespace engine::economyai {

/* 0x19814050 (thiscall, ret 0x14; eax = this):
 *   base constructor; [esi] = 0x198162DC;
 *   [esi+0x0C] = arg1; [esi+0x10] = P[+8]; [esi+0x14] = P[+0]; [esi+0x18] = P[+4];
 *   if ([esi+0x10] == 0x2E) [esi+0x2C] = arg4; edi = P[+0x40]; st0 = (double)arg5;
 *   [esi+0x28] = table[arg3].word; [esi+0x34] = arg4; [esi+0x20] = st0; [esi+0x30] = table[arg3].flag; eax = esi
 * The table entry is 8 bytes: the word at +0 and the flag byte at +4 (the listing's "ecx*8" addressing). */
EcoLinkedRecord::EcoLinkedRecord(int32_t firstArgumentValue, const EcoLinkedRecordSource *source, int32_t tableIndex,
                                 int32_t fourthArgumentValue, int32_t fifthArgumentValue)
{
    firstArgument = firstArgumentValue;
    copiedWordAt08 = source->wordAt08;
    copiedWordAt00 = source->wordAt00;
    copiedWordAt04 = source->wordAt04;
    if (copiedWordAt08 == 0x2E)
        conditionalWord = fourthArgumentValue;
    const EcoLinkedRecordTableEntry &entry = source->table[tableIndex];
    tableWord = static_cast<int32_t>(entry.word);
    fourthArgument = fourthArgumentValue;
    doubleValue = static_cast<double>(fifthArgumentValue);
    tableFlag = entry.flag;
}

/* 0x198140C0 (thiscall, ret 0; st0 = result): fld qword [ecx+0x20]; ret */
double EcoLinkedRecord::Score() const
{
    return doubleValue;
}

} /* namespace engine::economyai */
