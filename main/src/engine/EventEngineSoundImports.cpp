/* engine/EventEngineSoundImports.cpp - see EventEngineSoundImports.hpp */
#include "s4.h"
#include "engine/EventEngineSoundImports.hpp"
#include "engine/DllHooks.hpp"
#include "engine/IEventEngine.hpp"

namespace engine {
namespace {

/* the calling conventions of the exports of EventEngine.dll */
bool CC_STDCALL SendAMessage(IEventEngine *events, CEvn_Event &event) { return events->SendAMessage(event); }
bool CC_STDCALL RegisterHandle(IEventEngine *events, void *handle) { return events->RegisterHandle(handle); }
bool CC_STDCALL UnRegisterHandle(IEventEngine *events, void *handle) { return events->UnRegisterHandle(handle); }
void CC_THISCALL DestructLogicEvent(void *) {}

/* the vptr of a class: read from an object of it */
template <typename Event> void *VtableOf()
{
    alignas(4) static unsigned char storage[sizeof(Event)];
    ::new (static_cast<void *>(storage)) Event(CEvn_Event::Unfilled{});
    return *reinterpret_cast<void **>(storage);
}

/* the exports of the DLL that SoundEngine.dll imports, by their offset in EventEngine.dll */
void *Replacement(uintptr_t original, const void *context)
{
    switch (original - reinterpret_cast<uintptr_t>(context)) {
    case 0x30A8: return VtableOf<CEvn_Event>();
    case 0x30D4: return VtableOf<CEvn_Logic>();
    case 0x1265: return reinterpret_cast<void *>(&SendAMessage);
    case 0x1AD1: return reinterpret_cast<void *>(&DestructLogicEvent);
    case 0x14E8: return reinterpret_cast<void *>(&RegisterHandle);
    case 0x1559: return reinterpret_cast<void *>(&UnRegisterHandle);
    default: return nullptr;
    }
}

} // namespace

void RedirectSoundEngineEventImports()
{
    const void *const original = GetModuleHandleA("EventEngine.dll");
    if (original == nullptr || GetModuleHandleA("SoundEngine.dll") == nullptr)
        return;
    unsigned total = 0;
    const unsigned changed = RedirectImports("SoundEngine.dll", "EventEngine.dll", Replacement, original, nullptr, &total);
    S4R_Log("SoundEngine.dll: %u of %u EventEngine imports redirected", changed, total);
}

} // namespace engine
