/* game/info/CPlayerInfo.hpp - CPlayerInfo (RTTI, vtable 0x5E8D0C): one player's record. The nine records are a vector of
   0x30-byte objects built at start-up by the CRT's array constructor (the static initializer at 0x4F0E60, ctor 0x4F0E80,
   dtor 0x4F0F20) from 0x7D19B0; the CPlayerManager (global at 0x7D19AC, vtable 0x5E8D00) loads and saves records 1 to count
   (its Load 0x4F1430 and Save 0x4F14B0 call 0x4F1160 and 0x4F1190 for each). Record 0 is not loaded by the manager.
   The other agents' code reads the same records as bytes from 0x7D19B4 + 0x30 * p (race, colour, name) and from
   0x7D19B8 + 0x30 * p (the game's PlayerInfo: colour, type, active flag): the offsets below are the same bytes.

   Vtable: slots 0 and 1 are Load and Save (stdcall, two arguments: the record and the stream; ret 8). Each reads or writes
   two dwords through the stream's virtual slots: slot 0 (read) and slot 4 (write) of the stream, count 4 each.
   The dword after slot 1 (0x5E8D14) is the RTTI object locator of the next class's vtable (0x60A358), not a slot.
   Namespace game::info. */
#ifndef S4R_CPLAYERINFO_HPP
#define S4R_CPLAYERINFO_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace game::info {

#define VTBL_CPlayerInfo  ((const void *)EXE_ADDRESS(0x005E8D0C))

struct CPlayerInfo {
    const void            *vtable;      /* +0x00: VTBL_CPlayerInfo (the constructor stores it) */
    int32_t                race;        /* +0x04: the race; saved by Load and Save (the other code's "+0 race") */
    uint32_t               homeCellX;   /* +0x08: cleared by the constructor's reset (0x4F10A0); not saved. The camera window (dialog 0x02) starts at it and the go-home command (0x13) sends it: the name is a guess from those two uses */
    uint32_t               homeCellY;   /* +0x0C: cleared by the reset; not saved; the y of homeCellX */
    uint32_t               netAddress;  /* +0x10: cleared by the reset; not saved; the network address CGameHost sends to and compares
                                           a sender with */
    uint32_t               colour;      /* +0x14: saved; the player's colour (the game's PlayerInfo calls it the message colour,
                                           the render code the owner id) */
    msvc6::MsvcWString     name;        /* +0x18: the player's name (std::wstring: allocator byte +0x18, ptr +0x1C, len +0x20,
                                           res +0x24; the reset assigns L"") */
    int32_t                type;        /* +0x28: 2 or 3 = computer (the game's PlayerInfo +0x20); set by the game, not by Load */
    uint8_t                active;      /* +0x2C: the game's PlayerInfo +0x24 */
    uint8_t                pad2D[3];    /* +0x2D: the record is 0x30 bytes */

    /* the record of player p: the vector of the nine records at 0x7D19B0 (record p at 0x7D19B0 + 0x30 * p) */
    static CPlayerInfo &Record(int player) { return reinterpret_cast<CPlayerInfo *>(EXE_ADDRESS(0x007D19B0))[player]; }

    /* 0x4F1160 (stdcall, the record and the stream as two arguments; ret 8): slot 0. Reads race (+4) and colour (+0x14),
       four bytes each, with the stream's read (its vtable slot 0). */
    void Load(void *stream);

    /* 0x4F1190 (stdcall, the record and the stream as two arguments; ret 8): slot 1. Writes race and colour with the
       stream's write (its vtable slot 4). */
    void Save(void *stream);

    /* 0x4F0E80 (thiscall, no arguments; ret 0; returns this): the constructor (EH frame). The vtable is stored, the name is made
       empty (the allocator byte is zeroed: the original copies an uninitialised stack byte there), then Reset runs; if Reset
       throws, the name is freed (the original's unwind action is the wstring destructor). */
    CPlayerInfo *Construct();

    /* 0x4F10A0 (thiscall, no arguments; ret 0): clears race, +0x08, +0x0C, +0x10 and colour to zero, then assigns the
       empty string to the name (the MSVCP60 assign with a zero length, through the IAT). Called by the constructor. */
    void Reset();

    /* 0x4F0F20 (thiscall, no arguments; ret 0): the destructor body (vtable untouched). Releases the name (the wstring's
       buffer, through its reference count) and clears it. The array of nine records has it as its element destructor. */
    void Destroy();

    /* 0x56ACF0 (thiscall, one argument: the out string; ret 4; returns the out string in eax): out becomes a copy of the name
       (CPlayerInfo_CopyNameTo.cpp). */
    msvc6::MsvcWString *CopyNameTo(msvc6::MsvcWString *out) const;
};

static_assert(sizeof(CPlayerInfo) == 0x30, "CPlayerInfo is 0x30 bytes");
static_assert(offsetof(CPlayerInfo, vtable) == 0x00, "CPlayerInfo::vtable");
static_assert(offsetof(CPlayerInfo, race) == 0x04, "CPlayerInfo::race");
static_assert(offsetof(CPlayerInfo, colour) == 0x14, "CPlayerInfo::colour");
static_assert(offsetof(CPlayerInfo, name) == 0x18, "CPlayerInfo::name");
static_assert(offsetof(CPlayerInfo, type) == 0x28, "CPlayerInfo::type");
static_assert(offsetof(CPlayerInfo, active) == 0x2C, "CPlayerInfo::active");

} /* namespace game::info */

/* hook entry points (CPlayerInfo.cpp) */
void CC_STDCALL S4R_CPlayerInfo_Load(game::info::CPlayerInfo *self, void *stream); /* 0x4F1160 (slot 0, ret 8) */
void CC_STDCALL S4R_CPlayerInfo_Save(game::info::CPlayerInfo *self, void *stream); /* 0x4F1190 (slot 1, ret 8) */
void CC_THISCALL S4R_CPlayerInfo_Reset(game::info::CPlayerInfo *self); /* 0x4F10A0 (thiscall, ret 0) */
game::info::CPlayerInfo *CC_THISCALL S4R_CPlayerInfo_Construct(game::info::CPlayerInfo *self); /* 0x4F0E80 (thiscall, ret 0; returns self) */
void CC_THISCALL S4R_CPlayerInfo_Destroy(game::info::CPlayerInfo *self); /* 0x4F0F20 (thiscall, ret 0) */
msvc6::MsvcWString *CC_THISCALL S4R_CPlayerInfo_CopyNameTo(game::info::CPlayerInfo *self, msvc6::MsvcWString *out); /* 0x56ACF0 (thiscall, ret 4; returns out) */

#endif
