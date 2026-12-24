/*
 * CEvn_Event.cpp - the event record of EventEngine.dll (engine::eventengine::CEvn_Event): constructors, copy, destructor.
 * Vtable 0x184030A8. The hook thunks are in EventEngineHooks.cpp.
 */
#include <string.h>
#include "engine/eventengine/CEvn_Event.hpp"
#include "engine/eventengine/RebuiltEventEngine.hpp"

#define EVN_VT_EVENT 0x184030A8u /* CEvn_Event vtable */

namespace engine {
namespace eventengine {

unsigned CEvn_Event::CurrentExtra()
{
    RebuiltEventEngine *engine_ = RebuiltEventEngine::Current();
    if (engine_ && engine_->tickCounter)
        return *engine_->tickCounter;
    return 0;
}

CEvn_Event &CEvn_Event::SendStatic()
{
    return GAME_VAR(CEvn_Event, 0x18404180);
}

/* 0x18401421 (the atexit stub of the static): mov [0x18404180], vtable 0x184030A8 */
void CEvn_Event::DestructSendStatic()
{
    SendStatic().Destruct();
}

/* 0x1840176F */
void CEvn_Event::ConstructDefault()
{
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_EVENT));
    type    = 0;
    wParam  = 0;
    lParam  = 0;
    handled = 0;
    extra   = CurrentExtra();
}

/* 0x18401943 */
void CEvn_Event::Construct(unsigned type_, unsigned wParam_, unsigned lParam_, uint8_t flag)
{
    type    = type_;
    wParam  = wParam_;
    lParam  = lParam_;
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_EVENT));
    handled = flag;
    extra   = CurrentExtra();
}

/* 0x184016F5: the original copies 0x14 bytes from src+4 (type .. the three bytes after handled), then sets the vtable */
void CEvn_Event::CopyFrom(const CEvn_Event *src)
{
    __builtin_memcpy(&type, &src->type, 0x14);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_EVENT));
}

/* 0x18401738: the same copy as CopyFrom, without the vtable store */
CEvn_Event *CEvn_Event::Assign(const CEvn_Event *src)
{
    __builtin_memcpy(&type, &src->type, 0x14);
    return this;
}

/* 0x184016EE */
void CEvn_Event::Destruct()
{
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_EVENT));
}

} // namespace eventengine
} // namespace engine
