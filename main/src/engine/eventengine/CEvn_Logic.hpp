/*
 * CEvn_Logic.hpp - engine::eventengine::CEvn_Logic (EventEngine.dll): a CEvn_Event with three more fields for game commands.
 * Vtable 0x184030D4. Layout: +0x18 logic18 (a pointer-sized value; Save writes the block it points at), +0x1C logic1c (a word: the
 * length of that block; its high byte is +0x1D), +0x1E player (the sender byte), +0x1F pad1f (copied by the copy constructor).
 */
#ifndef S4R_EVENTENGINE_CEVN_LOGIC_HPP
#define S4R_EVENTENGINE_CEVN_LOGIC_HPP

#include <stdint.h>
#include <stddef.h>
#include "engine/eventengine/CEvn_Event.hpp"

namespace engine {
namespace eventengine {

class CEvn_Logic : public CEvn_Event {
public:
    unsigned  logic18; /* +0x18 */
    uint16_t  logic1c; /* +0x1C */
    uint8_t   player;  /* +0x1E: sender, the local player number for commands sent to the session */
    uint8_t   pad1f;   /* +0x1F: copied by the copy constructor and operator= (the object ends here: 0x20 bytes) */

    /* 0x18401B3F (thiscall, plain ret): default constructor */
    void ConstructDefault();
    /* 0x18401B81 (thiscall, ret 0x18): type, wParam, lParam, player, logic18, logic1c */
    void Construct(unsigned type_, unsigned wParam_, unsigned lParam_, uint8_t player_, unsigned logic18_, uint16_t logic1c_);
    /* 0x18401A3F (thiscall, ret 4): copy constructor (+4..+0x17, +0x18, +0x1C, +0x1E, +0x1F), vtable 0x184030D4 */
    void CopyFrom(const CEvn_Logic *src);
    /* 0x18401AA2 (thiscall, ret 4): operator= (CEvn_Event::Assign, then the logic fields); returns this */
    CEvn_Logic *Assign(const CEvn_Logic *src);
    /* 0x18401AD1 (thiscall, plain ret): destructor, sets the vtable to CEvn_Event's */
    void Destruct();
    /* 0x18401D70 (stdcall, ret 8; export Save@CEvn_Logic@@UAGXAAVIS4Chunk@@@Z) */
    void Save(void *chunk);
    /* 0x18401DD1 (stdcall, ret 8; export Load@CEvn_Logic@@UAGXAAVIS4Chunk@@@Z) */
    void Load(void *chunk);
    /* the atexit callback of the static CEvn_Logic (0x184012F6) */
    static void DestructSendStatic();

    /* the static CEvn_Logic used by SendRawLogicEvent (0x18404198) */
    static CEvn_Logic &SendStatic();
};

static_assert(offsetof(CEvn_Logic, logic18) == 0x18, "CEvn_Logic::logic18");
static_assert(offsetof(CEvn_Logic, logic1c) == 0x1C, "CEvn_Logic::logic1c");
static_assert(offsetof(CEvn_Logic, player) == 0x1E, "CEvn_Logic::player");
static_assert(offsetof(CEvn_Logic, pad1f) == 0x1F, "CEvn_Logic::pad1f");
static_assert(sizeof(CEvn_Logic) == 0x20, "CEvn_Logic size: the static at 0x18404198 ends before the guard at 0x184041B8");

} // namespace eventengine
} // namespace engine

#endif
