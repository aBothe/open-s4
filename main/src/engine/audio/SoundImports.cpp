/*
 * SoundImports.cpp - SoundImports and the functions behind the game's import slots (0x5C17FC .. 0x5C1868). The methods of
 * ISoundEngine are stdcall with `this` on the stack, the constructor and destructor thiscall. The game allocates the
 * 4-byte object, sets its own vtable and only ever passes the pointer back: the state is in MiniaudioSoundEngine.
 * Voice chat is not provided: VCStart reports failure, which the game only logs.
 */
#include "s4.h"
#include "msvc6.h"
#include "MiniaudioSoundEngine.hpp"
#include "SoundImports.hpp"
#include "engine/videoengine/RebuiltVideoEngine.hpp"
#include "engine/NoExeMode.hpp"

namespace engine {
namespace audio {
namespace {

MiniaudioSoundEngine &Sound() { return MiniaudioSoundEngine::Instance(); }

unsigned CC_STDCALL GetSoundInterfaceVersion() { return 0x97; }
void *CC_THISCALL Construct(void *self) { return self; }
void CC_THISCALL Destruct(void *) { Sound().Shutdown(); }

/* rate, stereo and bits configured Miles' mixer; miniaudio mixes in the device's own format */
bool CC_STDCALL Init(void *, char *, int, bool, int, int sampleSlots, int streamSlots)
{
    return Sound().Init(sampleSlots, streamSlots);
}

bool CC_STDCALL VCStart(void *, void *, int)
{
    S4R_Log("voice chat is not provided");
    return false;
}
void CC_STDCALL VCSetVolume(void *, int) {}
void CC_STDCALL VCSetMicVolume(void *, int) {}

/* there is no Miles driver; non-zero tells the video engine that there is sound. The caller is the video state, right
   before it starts VideoEngine */
unsigned CC_STDCALL GetDigitalDriver(void *)
{
    if (!Sound().IsOpen())
        return 0;
    videoengine::RebuiltVideoEngine::UseDirectSound();
    return 1;
}

void CC_STDCALL SetTimerInterval(void *, int milliseconds) { Sound().SetTimerInterval(milliseconds); }
void CC_STDCALL Perform(void *) { Sound().Perform(); }
void CC_STDCALL StopPlayback(void *) { Sound().StopAll(); }
void CC_STDCALL PausePlayback(void *, bool pause) { Sound().Pause(pause); }

unsigned CC_STDCALL PlaySoundFromMemory(void *, unsigned *data, char *, unsigned size, int volume, int pan, int ratePercent,
                                        bool loop)
{
    return Sound().PlaySound(data, size, volume, pan, ratePercent, loop);
}

unsigned CC_STDCALL PlaySoundFile(void *, const char *file, int volume, int pan) { return Sound().PlayFile(file, volume, pan); }
void CC_STDCALL ChangeStreamVolume(void *, int volume) { Sound().ChangeStreamVolume(volume); }
void CC_STDCALL ChangeSoundVolume(void *, int volume) { Sound().ChangeSoundVolume(volume); }
void CC_STDCALL CreatePlaylists(void *, int count) { Sound().CreatePlaylists(count); }
void CC_STDCALL InitPlaylist(void *, int list, int) { Sound().InitPlaylist(list); }

bool CC_STDCALL AddTitleToPlaylist(void *, int list, const msvc6::MsvcString *file, int fadeTime)
{
    return Sound().AddTitle(list, file->CStr(), fadeTime);
}

unsigned CC_STDCALL StartPlaylist(void *, int list, int volume) { return Sound().StartPlaylist(list, volume); }
unsigned CC_STDCALL ChangePlaylist(void *, int list, int volume) { return Sound().ChangePlaylist(list, volume); }
void CC_STDCALL StopStreams(void *) { Sound().StopStreams(); }
bool CC_STDCALL IsRunning(void *, unsigned id) { return Sound().IsRunning(id); }
void CC_STDCALL StopSample(void *, unsigned id) { Sound().StopSample(id); }
bool CC_STDCALL Fade(void *, unsigned id, int volume, int milliseconds) { return Sound().Fade(id, volume, milliseconds); }
bool CC_STDCALL ChangeVolume(void *, unsigned id, int volume) { return Sound().ChangeVolume(id, volume); }
bool CC_STDCALL ChangePan(void *, unsigned id, int pan) { return Sound().ChangePan(id, pan); }
int CC_STDCALL GetVolume(void *, unsigned id) { return Sound().GetVolume(id); }

const uintptr_t kFirstSlot = 0x005C17FCu;
constexpr unsigned kSlotCount = static_cast<unsigned>(SoundExport::Count);

/* the decorated names of the exports, in SoundExport order */
const char *const kExportNames[] = {
    "?VCSetMicVolume@ISoundEngine@@QAGXH@Z",
    "?SetTimerInterval@ISoundEngine@@QAGXH@Z",
    "?VCStart@ISoundEngine@@QAG_NPAVIEventEngine@@H@Z",
    "?VCSetVolume@ISoundEngine@@QAGXH@Z",
    "?GetDigitalDriver@ISoundEngine@@QAGIXZ",
    "?GetSoundInterfaceVersion@@YGIXZ",
    "??1ISoundEngine@@UAE@XZ",
    "?StopPlayback@ISoundEngine@@QAGXXZ",
    "?PlaySoundFromMemory@ISoundEngine@@QAGIPAIPADIHHH_N@Z",
    "?Init@ISoundEngine@@QAG_NPADH_NHHH@Z",
    "??0ISoundEngine@@QAE@XZ",
    "?AddTitleToPlaylist@ISoundEngine@@QAG_NHPAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H@Z",
    "?InitPlaylist@ISoundEngine@@QAGXHH@Z",
    "?CreatePlaylists@ISoundEngine@@QAGXH@Z",
    "?StartPlaylist@ISoundEngine@@QAGIHH@Z",
    "?StopStreams@ISoundEngine@@QAGXXZ",
    "?IsRunning@ISoundEngine@@QAG_NI@Z",
    "?StopSample@ISoundEngine@@QAGXI@Z",
    "?ChangePlaylist@ISoundEngine@@QAGIHH@Z",
    "?Fade@ISoundEngine@@QAG_NIHH@Z",
    "?PausePlayback@ISoundEngine@@QAGX_N@Z",
    "?ChangeVolume@ISoundEngine@@QAG_NIH@Z",
    "?ChangePan@ISoundEngine@@QAG_NIH@Z",
    "?GetVolume@ISoundEngine@@QAGHI@Z",
    "?PlaySoundFile@ISoundEngine@@QAGIPBDHH@Z",
    "?ChangeStreamVolume@ISoundEngine@@QAGXH@Z",
    "?Perform@ISoundEngine@@QAGXXZ",
    "?ChangeSoundVolume@ISoundEngine@@QAGXH@Z",
};
static_assert(sizeof kExportNames / sizeof kExportNames[0] == kSlotCount, "one name per export");

} // namespace

void *SoundImports::s_addresses[static_cast<unsigned>(SoundExport::Count)];

void SoundImports::InstallIfRequested(void *module)
{
    if (const HMODULE original = GetModuleHandleA("SoundEngine.dll")) {
        for (unsigned i = 0; i < kSlotCount; i++) {
            s_addresses[i] = reinterpret_cast<void *>(GetProcAddress(original, kExportNames[i]));
            if (s_addresses[i] == nullptr)
                S4R_Log("sound: SoundEngine.dll has no %s", kExportNames[i]);
        }
        return;
    }
    /* in the order of the exe's import table */
    const void *const imports[] = {
        (const void *)VCSetMicVolume,     (const void *)SetTimerInterval,   (const void *)VCStart,
        (const void *)VCSetVolume,        (const void *)GetDigitalDriver,   (const void *)GetSoundInterfaceVersion,
        (const void *)Destruct,           (const void *)StopPlayback,       (const void *)PlaySoundFromMemory,
        (const void *)Init,               (const void *)Construct,          (const void *)AddTitleToPlaylist,
        (const void *)InitPlaylist,       (const void *)CreatePlaylists,    (const void *)StartPlaylist,
        (const void *)StopStreams,        (const void *)IsRunning,          (const void *)StopSample,
        (const void *)ChangePlaylist,     (const void *)Fade,               (const void *)PausePlayback,
        (const void *)ChangeVolume,       (const void *)ChangePan,          (const void *)GetVolume,
        (const void *)PlaySoundFile,      (const void *)ChangeStreamVolume, (const void *)Perform,
        (const void *)ChangeSoundVolume,
    };
    static_assert(sizeof imports / sizeof imports[0] == kSlotCount, "one function per import slot");
    for (unsigned i = 0; i < kSlotCount; i++)
        s_addresses[i] = const_cast<void *>(imports[i]);

    /* the exe's slots are read by its code only; the rebuild calls through s_addresses */
    if (NoExeMode::Active()) {
        MiniaudioSoundEngine::Prepare(module);
        S4R_Log("sound through miniaudio in place of SoundEngine.dll");
        return;
    }

    void **slots = reinterpret_cast<void **>(kFirstSlot);
    DWORD old = 0;
    if (!VirtualProtect(slots, kSlotCount * sizeof *slots, PAGE_READWRITE, &old)) {
        S4R_Log("sound: cannot write the import slots");
        return;
    }
    MiniaudioSoundEngine::Prepare(module);
    for (unsigned i = 0; i < kSlotCount; i++)
        slots[i] = const_cast<void *>(imports[i]);
    VirtualProtect(slots, kSlotCount * sizeof *slots, old, &old);
    S4R_Log("sound through miniaudio in place of SoundEngine.dll");
}

} // namespace audio
} // namespace engine
