#include <windows.h>

#include "s4.h"
#include "VideoSound.hpp"

namespace engine {
namespace openal {
namespace {

using SetSoundSystem = int(__stdcall *)(void *open, unsigned parameter);

SetSoundSystem g_setSoundSystem;
void *g_openDirectSound;

/* the Miles provider and driver that VideoEngine passes are dropped */
int __stdcall UseDirectSound(void *, unsigned) { return g_setSoundSystem(g_openDirectSound, 0); }

/* the import slot of the given function, or null */
void **ImportSlot(HMODULE module, const void *function)
{
    unsigned char *image = reinterpret_cast<unsigned char *>(module);
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS32 *>(image + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY &directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    for (auto *descriptor = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR *>(image + directory.VirtualAddress);
         directory.VirtualAddress && descriptor->Name != 0; descriptor++) {
        for (auto **slot = reinterpret_cast<void **>(image + descriptor->FirstThunk); *slot != nullptr; slot++)
            if (*slot == function)
                return slot;
    }
    return nullptr;
}

} // namespace

void VideoSound::Redirect()
{
    HMODULE video = GetModuleHandleA("VideoEngine.dll");
    HMODULE bink = GetModuleHandleA("binkw32.dll");
    if (g_setSoundSystem || !video || !bink)
        return;
    g_setSoundSystem = reinterpret_cast<SetSoundSystem>(
        reinterpret_cast<void *>(GetProcAddress(bink, "_BinkSetSoundSystem@8")));
    g_openDirectSound = reinterpret_cast<void *>(GetProcAddress(bink, "_BinkOpenDirectSound@4"));
    void **slot = g_setSoundSystem && g_openDirectSound
                      ? ImportSlot(video, reinterpret_cast<const void *>(g_setSoundSystem))
                      : nullptr;
    DWORD old = 0;
    if (!slot || !VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old)) {
        S4R_Log("videos: BinkSetSoundSystem not redirected");
        return;
    }
    *slot = reinterpret_cast<void *>(UseDirectSound);
    VirtualProtect(slot, sizeof *slot, old, &old);
    S4R_Log("videos: sound through DirectSound");
}

} // namespace openal
} // namespace engine
