/*
 * CEvn_Event.hpp - engine::eventengine::CEvn_Event (EventEngine.dll). The event record that RebuiltEventEngine dispatches.
 * Layout from the constructors: vtable (0x184030A8), type +4, wParam +8, lParam +0xC, extra +0x10 (the value *tickCounter
 * at construction), handled byte +0x14, three bytes of padding +0x15..+0x17 (copied by the copy constructor).
 */
#ifndef S4R_EVENTENGINE_CEVN_EVENT_HPP
#define S4R_EVENTENGINE_CEVN_EVENT_HPP

#include <stdint.h>
#include <stddef.h>

namespace engine {
namespace eventengine {

class CEvn_Event {
public:
    void     *vtable;   /* +0x00: 0x184030A8 (CEvn_Event), 0x184030B8 (CEvn_Window), 0x184030D4 (CEvn_Logic) */
    unsigned  type;     /* +0x04: message / menu command */
    unsigned  wParam;   /* +0x08 */
    unsigned  lParam;   /* +0x0C */
    unsigned  extra;    /* +0x10: *tickCounter of the current engine at construction */
    uint8_t   handled;  /* +0x14 */
    uint8_t   pad15[3]; /* +0x15..+0x17: copied by the copy constructor, not named by the constructors */

    /* the extra word of a new event: *tickCounter of the current engine, or 0 */
    static unsigned CurrentExtra();
    /* 0x1840176F (thiscall, ret 0): default constructor */
    void ConstructDefault();
    /* 0x18401943 (thiscall, ret 0x10): type, wParam, lParam, flag (handled) */
    void Construct(unsigned type_, unsigned wParam_, unsigned lParam_, uint8_t flag);
    /* 0x184016F5 (thiscall, ret 4): copies +4..+0x17 from src, vtable 0x184030A8 */
    void CopyFrom(const CEvn_Event *src);
    /* 0x18401738 (thiscall, ret 4): the same copy without the vtable; returns this */
    CEvn_Event *Assign(const CEvn_Event *src);
    /* 0x184016EE (thiscall, plain ret): destructor, sets the vtable to CEvn_Event's */
    void Destruct();
    /* the atexit callback of the static CEvn_Event (0x18401421) */
    static void DestructSendStatic();

    /* the static CEvn_Event used by SendRawEvent (0x18404180) */
    static CEvn_Event &SendStatic();
};

static_assert(offsetof(CEvn_Event, type) == 0x04, "CEvn_Event::type");
static_assert(offsetof(CEvn_Event, wParam) == 0x08, "CEvn_Event::wParam");
static_assert(offsetof(CEvn_Event, lParam) == 0x0C, "CEvn_Event::lParam");
static_assert(offsetof(CEvn_Event, extra) == 0x10, "CEvn_Event::extra");
static_assert(offsetof(CEvn_Event, handled) == 0x14, "CEvn_Event::handled");

} // namespace eventengine
} // namespace engine

#endif
