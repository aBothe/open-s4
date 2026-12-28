/* engine/ISoundEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_ISOUNDENGINE_HPP
#define S4R_ISOUNDENGINE_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"

/* SoundEngine.dll (Miles based): music streams in playlists, samples from memory, speech files, voice chat */
namespace engine {
class ISoundEngine {
public:
    /* g_pSoundEngine (0xA32A14): the pointer variable of the sound engine object (reference: the game assigns it) */
    static ISoundEngine *&Current() { return GAME_VAR(ISoundEngine *, EXE_ADDRESS(0x00A32A14)); }
    void VCSetMicVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C17FC)))(this, v); }
    void VCSetVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1808)))(this, v); }
    bool Init(const char *path, int rate, bool stereo, int bits, int channels, int a)
    {
        return ((bool (CC_STDCALL *)(ISoundEngine *, const char *, int, bool, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C1820)))(
            this, path, rate, stereo, bits, channels, a);
    }
    bool VCStart(IEventEngine *events, int a) { return ((bool (CC_STDCALL *)(ISoundEngine *, IEventEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1804)))(this, events, a); }
    void SetTimerInterval(int ms) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1800)))(this, ms); }
    void Perform() { ((void (CC_STDCALL *)(ISoundEngine *))IAT_PTR(EXE_ADDRESS(0x005C1864)))(this); }
    unsigned GetDigitalDriver() { return ((unsigned (CC_STDCALL *)(ISoundEngine *))IAT_PTR(EXE_ADDRESS(0x005C180C)))(this); }
    void StopPlayback() { ((void (CC_STDCALL *)(ISoundEngine *))IAT_PTR(EXE_ADDRESS(0x005C1818)))(this); }
    void PausePlayback(bool pause) { ((void (CC_STDCALL *)(ISoundEngine *, bool))IAT_PTR(EXE_ADDRESS(0x005C184C)))(this, pause); }
    /* loop is a bool in the DLL; the game passes its callers' dword on unchanged */
    unsigned PlaySoundFromMemory(const void *data, const char *ext, unsigned size, int volume, int pan, int a, int loop)
    {
        return ((unsigned (CC_STDCALL *)(ISoundEngine *, const void *, const char *, unsigned, int, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C181C)))(
            this, data, ext, size, volume, pan, a, loop);
    }
    unsigned PlaySoundFile(const char *file, int volume, int a)
    {
        return ((unsigned (CC_STDCALL *)(ISoundEngine *, const char *, int, int))IAT_PTR(EXE_ADDRESS(0x005C185C)))(this, file, volume, a);
    }
    void ChangeStreamVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1860)))(this, v); }
    void ChangeSoundVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1868)))(this, v); }
    void CreatePlaylists(int n) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C1830)))(this, n); }
    void InitPlaylist(int list, int a) { ((void (CC_STDCALL *)(ISoundEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C182C)))(this, list, a); }
    bool AddTitleToPlaylist(int list, msvc6::MsvcString *file, int fadeTime)
    {
        return ((bool (CC_STDCALL *)(ISoundEngine *, int, msvc6::MsvcString *, int))IAT_PTR(EXE_ADDRESS(0x005C1828)))(this, list, file, fadeTime);
    }
    unsigned StartPlaylist(int list, int volume) { return ((unsigned (CC_STDCALL *)(ISoundEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1834)))(this, list, volume); }
    unsigned ChangePlaylist(int list, int volume) { return ((unsigned (CC_STDCALL *)(ISoundEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1844)))(this, list, volume); }
    void StopStreams() { ((void (CC_STDCALL *)(ISoundEngine *))IAT_PTR(EXE_ADDRESS(0x005C1838)))(this); }
    bool IsRunning(unsigned h) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned))IAT_PTR(EXE_ADDRESS(0x005C183C)))(this, h); }
    void StopSample(unsigned h) { ((void (CC_STDCALL *)(ISoundEngine *, unsigned))IAT_PTR(EXE_ADDRESS(0x005C1840)))(this, h); }
    bool Fade(unsigned h, int volume, int ms) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int, int))IAT_PTR(EXE_ADDRESS(0x005C1848)))(this, h, volume, ms); }
    bool ChangeVolume(unsigned h, int v) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int))IAT_PTR(EXE_ADDRESS(0x005C1850)))(this, h, v); }
    bool ChangePan(unsigned h, int pan) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int))IAT_PTR(EXE_ADDRESS(0x005C1854)))(this, h, pan); }
    int  GetVolume(unsigned h) { return ((int (CC_STDCALL *)(ISoundEngine *, unsigned))IAT_PTR(EXE_ADDRESS(0x005C1858)))(this, h); }

    /* 0x4EC8E0 (vtable slot 0 of 0x5E879C; thiscall, one stack argument; ret 4): calls the base destructor of SoundEngine.dll
     * (IAT 0x5C1814, ecx = this), then frees the object when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
};
}

void *CC_THISCALL S4R_ISoundEngine_DeletingDestructor(engine::ISoundEngine *self, uint8_t flags); /* 0x4EC8E0 */
#define GetSoundInterfaceVersion  ((unsigned (CC_STDCALL *)(void))IAT_PTR(EXE_ADDRESS(0x005C1810)))
#define ISoundEngine_ctor         ((engine::ISoundEngine * (CC_THISCALL *)(void *))IAT_PTR(EXE_ADDRESS(0x005C1824)))
#define VTBL_SoundEngine          ((const void *)EXE_ADDRESS(0x005E879C)) /* S4_Main's vtable of ISoundEngine (deleting destructor 0x4EC8E0) */
#define SOUND_INTERFACE_VERSION   0x97
#define ISoundEngine_Perform(e)   ((engine::ISoundEngine *)(e))->Perform()

#endif
