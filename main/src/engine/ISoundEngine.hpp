/* engine/ISoundEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_ISOUNDENGINE_HPP
#define S4R_ISOUNDENGINE_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "engine/audio/SoundImports.hpp"

/* SoundEngine.dll (Miles based): music streams in playlists, samples from memory, speech files, voice chat */
namespace engine {
class ISoundEngine final {
public:
    /* The object is built by the constructor of SoundEngine.dll; the game then constructs its own class over it, which only
       stores the vptr (no data member here). Slot 0 is the deleting destructor. */
    virtual ~ISoundEngine();
    /* g_pSoundEngine (0xA32A14): the pointer variable of the sound engine object (reference: the game assigns it) */
    static ISoundEngine * &Current() { static ISoundEngine *value{}; return value; } /* 0xA32A14 */
    void VCSetMicVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::VCSetMicVolume))(this, v); }
    void VCSetVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::VCSetVolume))(this, v); }
    bool Init(const char *path, int rate, bool stereo, int bits, int channels, int a)
    {
        return ((bool (CC_STDCALL *)(ISoundEngine *, const char *, int, bool, int, int, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::Init))(
            this, path, rate, stereo, bits, channels, a);
    }
    bool VCStart(IEventEngine *events, int a) { return ((bool (CC_STDCALL *)(ISoundEngine *, IEventEngine *, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::VCStart))(this, events, a); }
    void SetTimerInterval(int ms) { ((void (CC_STDCALL *)(ISoundEngine *, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::SetTimerInterval))(this, ms); }
    void Perform() { ((void (CC_STDCALL *)(ISoundEngine *))engine::audio::SoundImports::Address(engine::audio::SoundExport::Perform))(this); }
    unsigned GetDigitalDriver() { return ((unsigned (CC_STDCALL *)(ISoundEngine *))engine::audio::SoundImports::Address(engine::audio::SoundExport::GetDigitalDriver))(this); }
    void StopPlayback() { ((void (CC_STDCALL *)(ISoundEngine *))engine::audio::SoundImports::Address(engine::audio::SoundExport::StopPlayback))(this); }
    void PausePlayback(bool pause) { ((void (CC_STDCALL *)(ISoundEngine *, bool))engine::audio::SoundImports::Address(engine::audio::SoundExport::PausePlayback))(this, pause); }
    /* loop is a bool in the DLL; the game passes its callers' dword on unchanged */
    unsigned PlaySoundFromMemory(const void *data, const char *ext, unsigned size, int volume, int pan, int a, int loop)
    {
        return ((unsigned (CC_STDCALL *)(ISoundEngine *, const void *, const char *, unsigned, int, int, int, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::PlaySoundFromMemory))(
            this, data, ext, size, volume, pan, a, loop);
    }
    unsigned PlaySoundFile(const char *file, int volume, int a)
    {
        return ((unsigned (CC_STDCALL *)(ISoundEngine *, const char *, int, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::PlaySoundFile))(this, file, volume, a);
    }
    void ChangeStreamVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::ChangeStreamVolume))(this, v); }
    void ChangeSoundVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::ChangeSoundVolume))(this, v); }
    void CreatePlaylists(int n) { ((void (CC_STDCALL *)(ISoundEngine *, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::CreatePlaylists))(this, n); }
    void InitPlaylist(int list, int a) { ((void (CC_STDCALL *)(ISoundEngine *, int, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::InitPlaylist))(this, list, a); }
    bool AddTitleToPlaylist(int list, msvc6::MsvcString *file, int fadeTime)
    {
        return ((bool (CC_STDCALL *)(ISoundEngine *, int, msvc6::MsvcString *, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::AddTitleToPlaylist))(this, list, file, fadeTime);
    }
    unsigned StartPlaylist(int list, int volume) { return ((unsigned (CC_STDCALL *)(ISoundEngine *, int, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::StartPlaylist))(this, list, volume); }
    unsigned ChangePlaylist(int list, int volume) { return ((unsigned (CC_STDCALL *)(ISoundEngine *, int, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::ChangePlaylist))(this, list, volume); }
    void StopStreams() { ((void (CC_STDCALL *)(ISoundEngine *))engine::audio::SoundImports::Address(engine::audio::SoundExport::StopStreams))(this); }
    bool IsRunning(unsigned h) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned))engine::audio::SoundImports::Address(engine::audio::SoundExport::IsRunning))(this, h); }
    void StopSample(unsigned h) { ((void (CC_STDCALL *)(ISoundEngine *, unsigned))engine::audio::SoundImports::Address(engine::audio::SoundExport::StopSample))(this, h); }
    bool Fade(unsigned h, int volume, int ms) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::Fade))(this, h, volume, ms); }
    bool ChangeVolume(unsigned h, int v) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::ChangeVolume))(this, h, v); }
    bool ChangePan(unsigned h, int pan) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int))engine::audio::SoundImports::Address(engine::audio::SoundExport::ChangePan))(this, h, pan); }
    int  GetVolume(unsigned h) { return ((int (CC_STDCALL *)(ISoundEngine *, unsigned))engine::audio::SoundImports::Address(engine::audio::SoundExport::GetVolume))(this, h); }

    /* 0x4EC8E0 (vtable slot 0; thiscall, one stack argument; ret 4): calls the base destructor of SoundEngine.dll
     * (IAT 0x5C1814, ecx = this), then frees the object when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
};
}

void *CC_THISCALL S4R_ISoundEngine_DeletingDestructor(engine::ISoundEngine *self, uint8_t flags); /* 0x4EC8E0 */
#define GetSoundInterfaceVersion  ((unsigned (CC_STDCALL *)(void))engine::audio::SoundImports::Address(engine::audio::SoundExport::GetSoundInterfaceVersion))
#define ISoundEngine_ctor         ((engine::ISoundEngine * (CC_THISCALL *)(void *))engine::audio::SoundImports::Address(engine::audio::SoundExport::Construct))
#define SOUND_INTERFACE_VERSION   0x97
#define ISoundEngine_Perform(e)   ((engine::ISoundEngine *)(e))->Perform()

#endif
