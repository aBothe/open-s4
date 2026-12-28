/*
 * SoundEngineCore_Devices.cpp - the DirectSound enumeration callback of SoundEngineCore. Names are guesses from the listing. The
 * S4R_ function at the bottom is the hook entry point.
 */
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "SoundEngineCore.hpp"

namespace engine::soundengine {
namespace {

/* the original that stays in the DLL: adds one sound card to the current engine (SEH frame, std::string; thiscall, two arguments:
 * the guid and the description; ret 8) */
constexpr uintptr_t kAddSoundCardAddress = 0x190028CC;

} // namespace

/* 0x1900163D (stdcall, four arguments: guid, description, module, context; ret 0x10; returns 1): for each device the enumeration
 * reports, the current engine (SoundEngineCore::Current) gets the guid and the description when an engine exists. */
int32_t SoundEngineCore::EnumerateSoundCard(void *guid, const char *description)
{
    SoundEngineCore *current = Current();
    if (current != nullptr)
        reinterpret_cast<void(CC_THISCALL *)(void *, void *, const char *)>(kAddSoundCardAddress)(current, guid, description);
    return 1;
}

CC_STDCALL int32_t S4R_SoundEngineCore_EnumerateSoundCard(void *guid, const char *description, const char *module, void *context)
{
    (void)module;
    (void)context;
    return SoundEngineCore::EnumerateSoundCard(guid, description);
}

} // namespace engine::soundengine
