/* game/info/CTransportpriorityInfo.hpp - the info record CTransportpriorityInfo (RTTI; vtable 0x005D7480, object 0x007944C8, record size 0x88).
   Slot 0 of the vtable is the shared Reset (CInfoRecord, 0x4A95A0); slot 1 is the size function 0x004A9240,
   rebuilt in CTransportpriorityInfo.cpp as S4R_CTransportpriorityInfo_GetSize. The constructor 0x004A9220 is rebuilt as CTransportpriorityInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9210. Fields: the constructor clears +0x04 (dword), +0x08 (byte) and +0x0C (dword) after the vtable store; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 3 data references (FUN_004a1b00, FUN_004ab630); the constructor store at 0x004A9222.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CTRANSPORTPRIORITYINFO_HPP
#define S4R_CTRANSPORTPRIORITYINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CTransportpriorityInfo : public CInfoRecord {
public:
    /* The game's vtable of the class (slot 0: the shared Reset, slot 1: the size function); the constructor stores
       its address at +0x00. Not a vtable of ours. */
    static constexpr uint32_t kVTable = 0x005D7480;
    /* The record size: slot 1 of the class returns it (S4R_CTransportpriorityInfo_GetSize). */
    static constexpr uint32_t kSize = 0x88;

    /* The object of the original: the global at 0x007944C8. */
    static CTransportpriorityInfo &Instance() { return GAME_VAR(CTransportpriorityInfo, 0x007944C8); }

    /* 0x004A9220 (no arguments; ret): the constructor, vtable store, then +0x04 dword, +0x08 byte and +0x0C dword cleared (no +0x09..+0x0B writes). Named method, not a C++ constructor: the object
       is at a fixed address. */
    void Construct();

    /* +0x04: the dword the constructor clears first (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: a byte the constructor clears (meaning not known). */
    uint8_t byte08;
    /* +0x09..+0x0B: not written by the constructor (padding of the layout, not decoded). */
    uint8_t reserved09[3];
    /* +0x0C: a dword the constructor clears (meaning not known). */
    uint32_t dword0C;
    /* +0x10: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 0x10];
};

static_assert(sizeof(CTransportpriorityInfo) == CTransportpriorityInfo::kSize, "CTransportpriorityInfo is 0x88 bytes");
static_assert(offsetof(CTransportpriorityInfo, firstDword) == 0x04, "CTransportpriorityInfo: +0x04");
static_assert(offsetof(CTransportpriorityInfo, byte08) == 0x08, "CTransportpriorityInfo: +0x08");
static_assert(offsetof(CTransportpriorityInfo, dword0C) == 0x0C, "CTransportpriorityInfo: +0x0C");
static_assert(offsetof(CTransportpriorityInfo, reserved) == 0x10, "CTransportpriorityInfo: rest of the record");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004A9220, no arguments) and the slot-1 size function (0x004A9240). */
void CC_CDECL S4R_CTransportpriorityInfo_Construct();
uint32_t CC_THISCALL S4R_CTransportpriorityInfo_GetSize(game::info::CTransportpriorityInfo *self);

#endif
