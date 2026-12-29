/* engine/ISoundEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_ISOUNDENGINE_HPP
#define S4R_ISOUNDENGINE_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"

/* SoundEngine.dll (Miles based): music streams in playlists, samples from memory, speech files, voice chat */
namespace engine {
class ISoundEngine final {
public:
    /* The object is built by the constructor of SoundEngine.dll; the game then constructs its own class over it, which only
       stores the vptr (no data member here). Slot 0 is the deleting destructor. */
    virtual ~ISoundEngine();
    /* g_pSoundEngine (0xA32A14): the pointer variable of the sound engine object (reference: the game assigns it) */
    static ISoundEngine * &Current() { static ISoundEngine *value{}; return value; } /* 0xA32A14 */
    void VCSetMicVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C17FCu))(this, v); }
    void VCSetVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C1808u))(this, v); }
    bool Init(const char *path, int rate, bool stereo, int bits, int channels, int a)
    {
        return ((bool (CC_STDCALL *)(ISoundEngine *, const char *, int, bool, int, int, int))IAT_PTR(0x005C1820u))(
            this, path, rate, stereo, bits, channels, a);
    }
    bool VCStart(IEventEngine *events, int a) { return ((bool (CC_STDCALL *)(ISoundEngine *, IEventEngine *, int))IAT_PTR(0x005C1804u))(this, events, a); }
    void SetTimerInterval(int ms) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C1800u))(this, ms); }
    void Perform() { ((void (CC_STDCALL *)(ISoundEngine *))IAT_PTR(0x005C1864u))(this); }
    unsigned GetDigitalDriver() { return ((unsigned (CC_STDCALL *)(ISoundEngine *))IAT_PTR(0x005C180Cu))(this); }
    void StopPlayback() { ((void (CC_STDCALL *)(ISoundEngine *))IAT_PTR(0x005C1818u))(this); }
    void PausePlayback(bool pause) { ((void (CC_STDCALL *)(ISoundEngine *, bool))IAT_PTR(0x005C184Cu))(this, pause); }
    /* loop is a bool in the DLL; the game passes its callers' dword on unchanged */
    unsigned PlaySoundFromMemory(const void *data, const char *ext, unsigned size, int volume, int pan, int a, int loop)
    {
        return ((unsigned (CC_STDCALL *)(ISoundEngine *, const void *, const char *, unsigned, int, int, int, int))IAT_PTR(0x005C181Cu))(
            this, data, ext, size, volume, pan, a, loop);
    }
    unsigned PlaySoundFile(const char *file, int volume, int a)
    {
        return ((unsigned (CC_STDCALL *)(ISoundEngine *, const char *, int, int))IAT_PTR(0x005C185Cu))(this, file, volume, a);
    }
    void ChangeStreamVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C1860u))(this, v); }
    void ChangeSoundVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C1868u))(this, v); }
    void CreatePlaylists(int n) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C1830u))(this, n); }
    void InitPlaylist(int list, int a) { ((void (CC_STDCALL *)(ISoundEngine *, int, int))IAT_PTR(0x005C182Cu))(this, list, a); }
    bool AddTitleToPlaylist(int list, msvc6::MsvcString *file, int fadeTime)
    {
        return ((bool (CC_STDCALL *)(ISoundEngine *, int, msvc6::MsvcString *, int))IAT_PTR(0x005C1828u))(this, list, file, fadeTime);
    }
    unsigned StartPlaylist(int list, int volume) { return ((unsigned (CC_STDCALL *)(ISoundEngine *, int, int))IAT_PTR(0x005C1834u))(this, list, volume); }
    unsigned ChangePlaylist(int list, int volume) { return ((unsigned (CC_STDCALL *)(ISoundEngine *, int, int))IAT_PTR(0x005C1844u))(this, list, volume); }
    void StopStreams() { ((void (CC_STDCALL *)(ISoundEngine *))IAT_PTR(0x005C1838u))(this); }
    bool IsRunning(unsigned h) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned))IAT_PTR(0x005C183Cu))(this, h); }
    void StopSample(unsigned h) { ((void (CC_STDCALL *)(ISoundEngine *, unsigned))IAT_PTR(0x005C1840u))(this, h); }
    bool Fade(unsigned h, int volume, int ms) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int, int))IAT_PTR(0x005C1848u))(this, h, volume, ms); }
    bool ChangeVolume(unsigned h, int v) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int))IAT_PTR(0x005C1850u))(this, h, v); }
    bool ChangePan(unsigned h, int pan) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int))IAT_PTR(0x005C1854u))(this, h, pan); }
    int  GetVolume(unsigned h) { return ((int (CC_STDCALL *)(ISoundEngine *, unsigned))IAT_PTR(0x005C1858u))(this, h); }

    /* 0x4EC8E0 (vtable slot 0; thiscall, one stack argument; ret 4): calls the base destructor of SoundEngine.dll
     * (IAT 0x5C1814, ecx = this), then frees the object when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
};
}

void *CC_THISCALL S4R_ISoundEngine_DeletingDestructor(engine::ISoundEngine *self, uint8_t flags); /* 0x4EC8E0 */
#define GetSoundInterfaceVersion  ((unsigned (CC_STDCALL *)(void))IAT_PTR(0x005C1810u))
#define ISoundEngine_ctor         ((engine::ISoundEngine * (CC_THISCALL *)(void *))IAT_PTR(0x005C1824u))
#define SOUND_INTERFACE_VERSION   0x97
#define ISoundEngine_Perform(e)   ((engine::ISoundEngine *)(e))->Perform()

#endif
