/*
 * engine/CEvn_Event.hpp - the event record that the event engine dispatches (RTTI CEvn_Event, EventEngine.dll).
 * Layout: vptr +0, type +4, wParam +8, lParam +0xC, extra +0x10 (*tickCounter of the current engine at construction), the
 * handled byte +0x14 and three bytes +0x15..+0x17 that only the copy moves. 0x18 bytes. Virtual slots, in the original
 * order: 0 Load, 1 Save (both empty here; CEvn_Logic overrides them), 2 the deleting destructor.
 */
#ifndef S4R_CEVN_EVENT_HPP
#define S4R_CEVN_EVENT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "io/ISaveChunkObject.hpp"

namespace engine {

struct CEvn_Event : io::ISaveChunkObject {
    /* tag: only the vptr is set, the fields are not written (for raw buffers that are filled field by field) */
    struct Unfilled {};

    unsigned type;     /* +0x04: message / menu command */
    unsigned wParam;   /* +0x08 */
    unsigned lParam;   /* +0x0C */
    unsigned extra;    /* +0x10: *tickCounter of the current engine at construction */
    uint8_t  handled;  /* +0x14 */
    uint8_t  pad15[3]; /* +0x15..+0x17: not written by the constructors, moved by the copy */

    explicit CEvn_Event(Unfilled) {}
    /* 0x1840176F: the default constructor, everything zero */
    CEvn_Event();
    /* 0x18401943 (and the inline constructor as VC6 expanded it in the game) */
    CEvn_Event(unsigned type, unsigned wParam, unsigned lParam, uint8_t handled = 0);

    /* the extra word of a new event: *tickCounter of the current engine, or 0 */
    static unsigned CurrentExtra();

    void CC_STDCALL Load(io::stream::CMemStream &stream) override; /* slot 0, 0x18401004: empty */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override; /* slot 1, 0x18401007: empty */
    /* slot 2, 0x184017BA: frees the object when bit 0 of flags is set; returns this. There are no arrays of CEvn_Event
     * in the game, so the array form of the original (bit 1) is not rebuilt. */
    virtual void *VectorDeletingDestructor(uint8_t flags);
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CEvn_Event, type) == 0x04, "CEvn_Event::type");
static_assert(offsetof(CEvn_Event, wParam) == 0x08, "CEvn_Event::wParam");
static_assert(offsetof(CEvn_Event, lParam) == 0x0C, "CEvn_Event::lParam");
static_assert(offsetof(CEvn_Event, extra) == 0x10, "CEvn_Event::extra");
static_assert(offsetof(CEvn_Event, handled) == 0x14, "CEvn_Event::handled");
#pragma clang diagnostic pop
static_assert(sizeof(CEvn_Event) == 0x18, "CEvn_Event size");

} // namespace engine

#endif
