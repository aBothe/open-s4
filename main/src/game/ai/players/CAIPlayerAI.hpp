/* game/ai/CAIPlayerAI.hpp - CAIPlayerAI (vtable 0x5F6924; the RTTI name "CAIPlayerAI" is in the exe): the AI of one player.
   It is made of eight embedded sub-objects (each starts with its own vtable pointer) at +0x68, +0x80, +0xD0, +0x120, +0x170,
   +0x1C0, +0x210 and +0x238; their fields are not known yet and stay in their own classes. Rebuilt: Load (slot 0, 0x50D520)
   and Save (slot 1, 0x50D5E0), both stdcall with the object and the stream (ret 8). Load reads the stream's tags 0xA5910000,
   0xA5910002 and 0xA5910001 around the sub-objects, reads a version (1 or 2) and loads the last three sub-objects only when
   the version is 2 or more. Save writes the same tags, the version 2 and all eight sub-objects. The sub-objects' own
   Load and Save are still the original code. Namespace game::ai. */
#ifndef S4R_CAIPLAYERAI_HPP
#define S4R_CAIPLAYERAI_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::players {
class CAIPlayerAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x50D520 (slot 0), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x50D5E0 (slot 1), ret 8 */
    /* slot 4 (0x50D4C0, stdcall: the object is the first stack argument, ret 4). The base tick of the player: three helpers on
     * this (0x50CF40, 0x50D0D0, 0x50D470), slot 1 of the embedded object at kTickPart with (the game tick, 0x1FF), then slot 1
     * of each pointer of the list (kListCount dwords count, the pointers from kListItems), each called with the element as its
     * stdcall argument. */
    void Tick();
    /* slot 5 (0x50D510, thiscall, ret 0): a no-op. */
    void NoOpSlot5();

    /* the offsets of the tick: the embedded object whose slot 1 is the tick part, and the list of the base tick */
    enum : uint32_t {
        kTickPart = 0x01C,
        kListCount = 0x048,
        kListItems = 0x04C
    };

    /* the offsets of the embedded sub-objects (each one's first dword is its vtable pointer) */
    enum : uint32_t {
        kPartA = 0x068,
        kPartB = 0x080,
        kPartC = 0x0D0,
        kPartD = 0x120,
        kPartE = 0x170,
        kPartF = 0x1C0,
        kPartG = 0x210,
        kPartH = 0x238
    };

    uint32_t vptr;          /* +0x00: the vtable 0x5F6924 (set by the constructor; not read by the rebuilt slots) */
};
}

static_assert(offsetof(game::ai::players::CAIPlayerAI, vptr) == 0x00, "CAIPlayerAI layout");

/* hook entry points (the rebuilt code of CAIPlayerAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAIPlayerAI_Load(game::ai::players::CAIPlayerAI *self, io::stream::CMemStream *stream); /* 0x50D520 (slot 0) */
void CC_STDCALL S4R_CAIPlayerAI_Save(game::ai::players::CAIPlayerAI *self, io::stream::CMemStream *stream); /* 0x50D5E0 (slot 1) */
void CC_STDCALL S4R_CAIPlayerAI_Tick(game::ai::players::CAIPlayerAI *self);                                  /* 0x50D4C0 (slot 4, ret 4) */
void CC_THISCALL S4R_CAIPlayerAI_NoOpSlot5(game::ai::players::CAIPlayerAI *self);                             /* 0x50D510 (slot 5, ret 0) */

#endif
