/*
 * engine/CEvn_Logic.hpp - a game command event (RTTI CEvn_Logic): a CEvn_Event with three more fields. 0x20 bytes. The
 * objects are saved (the logic event ring) and sent over the network as they are (0x20 bytes, the vptr included; the
 * receiver does not use it). logic18 is the address of a block of logic1c bytes that follows the event in save games and
 * packets.
 */
#ifndef S4R_CEVN_LOGIC_HPP
#define S4R_CEVN_LOGIC_HPP

#include "engine/CEvn_Event.hpp"

namespace engine {

struct CEvn_Logic : CEvn_Event {
    unsigned logic18; /* +0x18 */
    uint16_t logic1c; /* +0x1C */
    uint8_t  player;  /* +0x1E: sender, the local player number for commands sent to the session */
    uint8_t  pad1f;   /* +0x1F: moved by the copy */

    explicit CEvn_Logic(Unfilled tag) : CEvn_Event(tag) {}
    /* 0x18401B3F: the default constructor, everything zero (the padding bytes too: the original leaves them) */
    CEvn_Logic();
    explicit CEvn_Logic(unsigned type, unsigned wParam = 0, uint8_t player = 0);

    /* 0x18401DD1 (slot 0): reads extra, player, lParam, type, wParam; then, when logic1c (the value the object already
     * has, it is not saved) is not zero, a new block of logic1c bytes */
    void CC_STDCALL Load(io::stream::CMemStream &stream) override;
    /* 0x18401D70 (slot 1): the same fields, then the block when logic1c is not zero */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override;
    /* 0x402FE0 (slot 2; thiscall, one stack argument; ret 4): the scalar deleting destructor when flags bit 1 is clear (free
     * when bit 0 is set; returns this). With bit 1 (array) the element count is the cookie at this-4; the CRT iterator
     * destroys the elements, the block at this-4 is freed when bit 0 is set, and the result is this-4. */
    void *VectorDeletingDestructor(uint8_t flags) override;

    /* 0x4E73E0 (thiscall, no argument; ret 0): the element constructor of the CRingBuffer<CEvn_Logic> entries */
    static void ConstructDefault(CEvn_Logic *self);
    /* 0x57C0B0 (cdecl, two stack arguments: dst, src; plain ret; returns dst): copy-constructs src into dst. A null dst
     * returns at once; a null src faults, as the original does. */
    static void *CopyTo(void *dst, const void *src);
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CEvn_Logic, logic18) == 0x18, "CEvn_Logic::logic18");
static_assert(offsetof(CEvn_Logic, logic1c) == 0x1C, "CEvn_Logic::logic1c");
static_assert(offsetof(CEvn_Logic, player) == 0x1E, "CEvn_Logic::player");
static_assert(offsetof(CEvn_Logic, pad1f) == 0x1F, "CEvn_Logic::pad1f");
#pragma clang diagnostic pop
static_assert(sizeof(CEvn_Logic) == 0x20, "CEvn_Logic size");

} // namespace engine

void *CC_THISCALL S4R_CEvn_Logic_VectorDeletingDestructor(engine::CEvn_Logic *self, uint8_t flags); /* 0x402FE0 */
void *CC_CDECL S4R_CEvn_Logic_CopyTo(void *dst, const void *src); /* 0x57C0B0 (cdecl, ret 0; returns dst) */
void CC_THISCALL S4R_CEvn_Logic_ConstructDefault(engine::CEvn_Logic *self); /* 0x4E73E0 (thiscall, no argument; ret 0) */
/* the element destructor for the CRT vector iterators: nothing to release */
void CC_THISCALL S4R_CEvn_Logic_DestructElement(void *self);

#endif
