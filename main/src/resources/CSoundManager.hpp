/* resources/CSoundManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSOUNDMANAGER_HPP
#define S4R_CSOUNDMANAGER_HPP

#include "msvc6.h"
#include "io/CFileEx.hpp"

/* CSoundManager.cpp: CSoundManager (SoundManager.cpp of the original), the object at resources::CSoundManager::Current(): music playlists,
   sound effects from snd\0.snd, speech files and the ambient sounds of the map; all through ISoundEngine */
namespace resources {
struct SoundSample {    /* an entry of snd\0.snd: type 1 = WAV data */
    int      type;
    unsigned size;
    uint8_t  data[1];
};
}
namespace resources {
struct SoundFxEntry;    /* defined in CSoundManager.cpp */
struct AmbientSlot;     /* defined in CSoundManager.cpp */
class CSoundManager {   /* 0x1D8 bytes */
public:
    /* g_pMusic (0xA32A20): the pointer variable of the sound manager (reference: the game assigns it) */
    static CSoundManager *&Current() { return GAME_VAR(CSoundManager *, EXE_ADDRESS(0x00A32A20)); }
    /* the samples expected in snd\0.sil: the two parts add up to 300 + 1 (checked by OpenSoundFiles) */
    static const int &ExpectedSamples1() { static const int value = 300; return value; }
    static const int &ExpectedSamples2() { static const int value = 1; return value; }
    /* the playlist handle StartPlaylist returned (-1 at start) */
    static unsigned &MusicHandle() { return GAME_VAR(unsigned, EXE_ADDRESS(0x0065D830)); }
    /* the names of the six playlists: SETTLE, FIGHT, SEA, DARK, STARTMENU, CREDITS */
    static const char *const *PlaylistNames() { return reinterpret_cast<const char *const *>(EXE_ADDRESS(0x0065D7A0)); }
    /* {name, id} pairs per sound id: "SOUND_NO_SOUND", ... (SoundName reads the name at [id * 2]) */
    static const char *const *SoundNames() { return reinterpret_cast<const char *const *>(EXE_ADDRESS(0x005F23B4)); }
    /* the sound ids (0x6D of them): samples first .. first + count - 1 of snd\0.snd */
    static const SoundFxEntry *SoundFx() { return reinterpret_cast<const SoundFxEntry *>(EXE_ADDRESS(0x005F47A0)); }
    /* the six ambient sounds of Update: a bit of the map sector's ambient flags (low byte of the dword), the sound id, the slot */
    static const uint32_t *AmbientMask() { return reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0065D7B8)); }
    static const unsigned *AmbientSound() { return reinterpret_cast<const unsigned *>(EXE_ADDRESS(0x0065D7D0)); }
    static AmbientSlot *AmbientSlots() { return reinterpret_cast<AmbientSlot *>(EXE_ADDRESS(0x0065D7E8)); }
    /* the six sounds of GUI events, see S4R_GuiSound */
    static const unsigned *GuiSounds() { return reinterpret_cast<const unsigned *>(EXE_ADDRESS(0x00661980)); }
    CSoundManager();                                             /* 0x4f3380 */
    ~CSoundManager();                                              /* 0x4f3410 */
    bool     OpenSoundFiles();                                     /* 0x4f4690 */
    int      CalcVolume(int a, int b, int c);                      /* 0x4f35b0 */
    void     CalcPosition(int x, int y, int *volume, int *pan);    /* 0x4f4b20 */
    unsigned PlaySoundFX(unsigned id, int volume, int pan, int a, int loop); /* 0x4f3680 */
    unsigned PlayLoopingGuiSound(unsigned id);                     /* 0x4f3660 (CSoundManager_Sweep9.cpp) */
    unsigned PlaySoundFXAt(unsigned id, int x, int y, int loop);   /* 0x4f35f0 */
    unsigned PlayGuiSound(unsigned id);                            /* 0x4f3640 */
    unsigned PlaySpeech(const char *file, int volume, int a);      /* 0x4f37a0 */
    void     SetMusicVolume(int v);                                /* 0x4f37d0 */
    void     SetSoundVolume(int v);                                /* 0x4f3840 */
    unsigned PlayMusic(int race, int start, const char *dir);      /* 0x4f43d0 */
    unsigned PlayMusicDir(const char *dir);                        /* 0x4f38b0 */
    void     StopMusic();                                          /* 0x4f4450 */
    void     StopSounds();                                         /* 0x4f4470 */
    void     StopSample(unsigned h);                               /* 0x4f44d0 */
    bool     IsRunning(unsigned h);                                /* 0x4f4b00 */
    static bool FadeSound(unsigned h, int volume, int ms);         /* 0x4f4660 (CSoundManager_Sweep9.cpp) */
    static void PausePlayback(bool pause);                         /* 0x4f4ae0 (CSoundManager_Sweep9.cpp) */
    unsigned ChangePlaylist(int list);                             /* 0x4f44f0 */
    void     Update();                                             /* 0x4f4c60: ambient sounds, once per game tick */
    bool     LoadDirPlaylist(const char *dir);                     /* 0x4f38d0 */
    bool     LoadPlaylists(int race, const char *dir);             /* 0x4f3c10 */
    bool     LoadRacePlaylists(int race, const char *dir);         /* 0x4f3c80 */
    unsigned CrossFade(unsigned first, unsigned soundId, int targetVolume, int fadeTime);      /* 0x4f4520 (CSoundManager_Fade.cpp) */
    unsigned FadeInSound(unsigned soundId, int startVolume, int targetVolume, int fadeTime);   /* 0x4f45c0 (CSoundManager_Fade.cpp) */

    int           m_pan;            /* +0x00: pan of GUI sounds (0x40 = centre) */
    int           m_musicLevel;     /* +0x04: music volume as given to the engine, 0..127 */
    int           m_soundLevel;     /* +0x08: sound volume as given to the engine, 0..127 */
    int           m_race;           /* +0x0C: playlists loaded for: race 0..5, -1 a folder, -2 none */
    int           m_musicVolume;    /* +0x10: 0..100 */
    int           m_soundVolume;    /* +0x14: 0..100 */
    int           m_masterVolume;   /* +0x18: 100 */
    resources::SoundSample **m_samples;        /* +0x1C: per sample, inside m_sndData */
    int          *m_sampleVolumes;  /* +0x20: [SOUND_VOLUMES], indexed by sample but read by sound id */
    unsigned      m_sampleCount;    /* +0x24 */
    float         m_levels[101];    /* +0x28: i / 100, not read by the sound manager */
    msvc6::MsvcString    m_str;            /* +0x1BC: never assigned */
    uint32_t     *m_silData;        /* +0x1CC: snd\0.sil: 0x14-byte header, then the offset of each sample */
    io::CFileEx      *m_sndFile;        /* +0x1D0: snd\0.snd, kept open */
    uint8_t      *m_sndData;        /* +0x1D4: its data */
};
}
static_assert(sizeof(resources::CSoundManager) == 0x1D8, "resources::CSoundManager");
resources::CSoundManager *CC_THISCALL S4R_CSoundManager_ctor(resources::CSoundManager *self);
void     CC_THISCALL S4R_CSoundManager_dtor(resources::CSoundManager *self);
bool     CC_THISCALL S4R_CSoundManager_OpenSoundFiles(resources::CSoundManager *self);
int      CC_THISCALL S4R_CSoundManager_CalcVolume(resources::CSoundManager *self, int a, int b, int c);
void     CC_THISCALL S4R_CSoundManager_CalcPosition(resources::CSoundManager *self, int x, int y, int *volume, int *pan);
unsigned CC_THISCALL S4R_CSoundManager_PlaySoundFX(resources::CSoundManager *self, unsigned id, int volume, int pan, int a, int loop);
unsigned CC_THISCALL S4R_CSoundManager_PlaySoundFXAt(resources::CSoundManager *self, unsigned id, int x, int y, int loop);
unsigned CC_THISCALL S4R_CSoundManager_PlayGuiSound(resources::CSoundManager *self, unsigned id);
unsigned CC_THISCALL S4R_CSoundManager_PlaySpeech(resources::CSoundManager *self, const char *file, int volume, int a);
void     CC_THISCALL S4R_CSoundManager_SetMusicVolume(resources::CSoundManager *self, int v);
void     CC_THISCALL S4R_CSoundManager_SetSoundVolume(resources::CSoundManager *self, int v);
unsigned CC_THISCALL S4R_CSoundManager_PlayMusic(resources::CSoundManager *self, int race, int start, const char *dir);
unsigned CC_THISCALL S4R_CSoundManager_PlayMusicDir(resources::CSoundManager *self, const char *dir);
void     CC_THISCALL S4R_CSoundManager_StopMusic(resources::CSoundManager *self);
void     CC_THISCALL S4R_CSoundManager_StopSounds(resources::CSoundManager *self);
void     CC_THISCALL S4R_CSoundManager_StopSample(resources::CSoundManager *self, unsigned h);
bool     CC_THISCALL S4R_CSoundManager_IsRunning(resources::CSoundManager *self, unsigned h);
unsigned CC_THISCALL S4R_CSoundManager_ChangePlaylist(resources::CSoundManager *self, int list);
void     CC_THISCALL S4R_CSoundManager_Update(resources::CSoundManager *self);
bool     CC_THISCALL S4R_CSoundManager_LoadDirPlaylist(resources::CSoundManager *self, const char *dir);
bool     CC_THISCALL S4R_CSoundManager_LoadPlaylists(resources::CSoundManager *self, int race, const char *dir);
bool     CC_THISCALL S4R_CSoundManager_LoadRacePlaylists(resources::CSoundManager *self, int race, const char *dir);
unsigned CC_THISCALL S4R_CSoundManager_CrossFade(resources::CSoundManager *self, unsigned first, unsigned soundId, int targetVolume, int fadeTime); /* 0x4F4520 */
unsigned CC_THISCALL S4R_CSoundManager_FadeInSound(resources::CSoundManager *self, unsigned soundId, int startVolume, int targetVolume, int fadeTime); /* 0x4F45C0 */
const char *CC_CDECL S4R_CSoundManager_SoundName(unsigned id); /* 0x4F31E0 (cdecl; one stack argument; plain ret) */
unsigned CC_THISCALL S4R_CSoundManager_PlayLoopingGuiSound_4F3660(resources::CSoundManager *self, unsigned id); /* 0x4F3660 (ret 4) */
bool CC_STDCALL S4R_CSoundManager_FadeSound_4F4660(unsigned handle, int volume, int ms); /* 0x4F4660 (ret 0xC) */
void CC_STDCALL S4R_CSoundManager_PausePlayback_4F4AE0(bool pause); /* 0x4F4AE0 (ret 4) */

#endif
