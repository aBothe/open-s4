/*
 * CAIDarkTribeRecords.cpp - the record vector of CAIDarkTribe (`records`, 8-byte elements) and its fill insert at 0x501780.
 *
 * 0x501780 is the msvc6 vector insert of count copies of one 8-byte value at pos (thiscall, three stack arguments: pos, count,
 * value pointer; ret 0xC). It is the same VC6 _Insert_n as the 8-byte insert rebuilt at 0x4B2370 (S4R_Vector8InsertN in
 * CInputProcessor_Slots.cpp): the free-space test, the tail move, and the growth size + max(size, count) were compared
 * with the listing. The thunk here forwards to that rebuilt body.
 */
#include "msvc6.h"
#include "game/ai/darktribe/CAIDarkTribe.hpp"

/* 0x4B2370 (thiscall on the vector, pos, count, value pointer; ret 0xC; eax as the original leaves it): the rebuilt 8-byte insert */
uint32_t CC_THISCALL S4R_Vector8InsertN(uint8_t *vec, uint8_t *pos, uint32_t count, const uint8_t *value);

/* 0x501780 (thiscall on the record vector, pos, count, value pointer; ret 0xC): the hook thunk, forwarding to the rebuilt
 * 8-byte insert. The eax it returns is the rebuilt body's; the only direct caller (0x5001AC, AppendRecord) overwrites eax
 * without reading it. */
uint32_t CC_THISCALL S4R_CAIDarkTribe_RecordsInsertN_501780(uint8_t *vec, uint8_t *pos, uint32_t count, const uint8_t *value)
{
    const uint32_t result = S4R_Vector8InsertN(vec, pos, count, value);
    S4R_NO_TAIL_JUMP();
    return result;
}
