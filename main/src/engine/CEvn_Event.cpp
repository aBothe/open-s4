/* engine/CEvn_Event.cpp - see CEvn_Event.hpp */
#include "msvc6.h"
#include "engine/CEvn_Event.hpp"
#include "engine/IEventEngine.hpp"
#include "msvc6_runtime.hpp"

namespace engine {

unsigned CEvn_Event::CurrentExtra()
{
    const IEventEngine *const events = IEventEngine::Current();
    return events != nullptr && events->tickCounter != nullptr ? *events->tickCounter : 0u;
}

CEvn_Event::CEvn_Event() : type(0), wParam(0), lParam(0), extra(CurrentExtra()), handled(0) {}

CEvn_Event::CEvn_Event(unsigned type_, unsigned wParam_, unsigned lParam_, uint8_t handled_)
    : type(type_), wParam(wParam_), lParam(lParam_), extra(CurrentExtra()), handled(handled_)
{
}

void CC_STDCALL CEvn_Event::Load(io::stream::CMemStream &) {}

void CC_STDCALL CEvn_Event::Save(io::stream::CMemStream &) {}

void *CEvn_Event::VectorDeletingDestructor(uint8_t flags)
{
    if (flags & 1)
        msvc6::OperatorDelete(this);
    return this;
}

} // namespace engine
