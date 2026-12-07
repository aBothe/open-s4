/* resources/CSoundManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSOUNDMANAGER_HPP
#define S4R_CSOUNDMANAGER_HPP

#include "msvc6.h"
#include "io/CFileEx.hpp"

/* CSoundManager.cpp: CSoundManager (SoundManager.cpp of the original), the object at g_pMusic: music playlists,
   sound effects from snd\0.snd, speech files and the ambient sounds of the map; all through ISoundEngine */
namespace resources {
struct SoundSample {    /* an entry of snd\0.snd: type 1 = WAV data */
    int      type;
    unsigned size;
    uint8_t  data[1];
};
}
namespace resources {
class CSoundManager {   /* 0x1D8 bytes */
public:
    CSoundManager();                                               /* 0x4f3380 */
    ~CSoundManager();                                              /* 0x4f3410 */
    bool     OpenSoundFiles();                                     /* 0x4f4690 */
    int      CalcVolume(int a, int b, int c);                      /* 0x4f35b0 */
    void     CalcPosition(int x, int y, int *volume, int *pan);    /* 0x4f4b20 */
    unsigned PlaySoundFX(unsigned id, int volume, int pan, int a, int loop); /* 0x4f3680 */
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
    unsigned ChangePlaylist(int list);                             /* 0x4f44f0 */
    void     Update();                                             /* 0x4f4c60: ambient sounds, once per game tick */
    bool     LoadDirPlaylist(const char *dir);                     /* 0x4f38d0 */
    bool     LoadPlaylists(int race, const char *dir);             /* 0x4f3c10 */
    bool     LoadRacePlaylists(int race, const char *dir);         /* 0x4f3c80 */

    int           m_pan;            /* +0x00: pan of GUI sounds (0x40 = centre) */
    int           m_musicLevel;     /* +0x04: music volume as given to the engine, 0..127 */
    int           m_soundLevel;     /* +0x08: sound volume as given to the engine, 0..127 */
    int           m_race;           /* +0x0C: playlists loaded for: race 0..5, -1 a folder, -2 none */
    int           m_musicVolume;    /* +0x10: 0..100 */
    int           m_soundVolume;    /* +0x14: 0..100 */
    int           m_masterVolume;   /* +0x18: 100 */
    SoundSample **m_samples;        /* +0x1C: per sample, inside m_sndData */
    int          *m_sampleVolumes;  /* +0x20: [SOUND_VOLUMES], indexed by sample but read by sound id */
    unsigned      m_sampleCount;    /* +0x24 */
    float         m_levels[101];    /* +0x28: i / 100, not read by the sound manager */
    MsvcString    m_str;            /* +0x1BC: never assigned */
    uint32_t     *m_silData;        /* +0x1CC: snd\0.sil: 0x14-byte header, then the offset of each sample */
    CFileEx      *m_sndFile;        /* +0x1D0: snd\0.snd, kept open */
    uint8_t      *m_sndData;        /* +0x1D4: its data */
};
}
static_assert(sizeof(CSoundManager) == 0x1D8, "CSoundManager");
CSoundManager *CC_THISCALL S4R_CSoundManager_ctor(CSoundManager *self);
void     CC_THISCALL S4R_CSoundManager_dtor(CSoundManager *self);
bool     CC_THISCALL S4R_CSoundManager_OpenSoundFiles(CSoundManager *self);
int      CC_THISCALL S4R_CSoundManager_CalcVolume(CSoundManager *self, int a, int b, int c);
void     CC_THISCALL S4R_CSoundManager_CalcPosition(CSoundManager *self, int x, int y, int *volume, int *pan);
unsigned CC_THISCALL S4R_CSoundManager_PlaySoundFX(CSoundManager *self, unsigned id, int volume, int pan, int a, int loop);
unsigned CC_THISCALL S4R_CSoundManager_PlaySoundFXAt(CSoundManager *self, unsigned id, int x, int y, int loop);
unsigned CC_THISCALL S4R_CSoundManager_PlayGuiSound(CSoundManager *self, unsigned id);
unsigned CC_THISCALL S4R_CSoundManager_PlaySpeech(CSoundManager *self, const char *file, int volume, int a);
void     CC_THISCALL S4R_CSoundManager_SetMusicVolume(CSoundManager *self, int v);
void     CC_THISCALL S4R_CSoundManager_SetSoundVolume(CSoundManager *self, int v);
unsigned CC_THISCALL S4R_CSoundManager_PlayMusic(CSoundManager *self, int race, int start, const char *dir);
unsigned CC_THISCALL S4R_CSoundManager_PlayMusicDir(CSoundManager *self, const char *dir);
void     CC_THISCALL S4R_CSoundManager_StopMusic(CSoundManager *self);
void     CC_THISCALL S4R_CSoundManager_StopSounds(CSoundManager *self);
void     CC_THISCALL S4R_CSoundManager_StopSample(CSoundManager *self, unsigned h);
bool     CC_THISCALL S4R_CSoundManager_IsRunning(CSoundManager *self, unsigned h);
unsigned CC_THISCALL S4R_CSoundManager_ChangePlaylist(CSoundManager *self, int list);
void     CC_THISCALL S4R_CSoundManager_Update(CSoundManager *self);
bool     CC_THISCALL S4R_CSoundManager_LoadDirPlaylist(CSoundManager *self, const char *dir);
bool     CC_THISCALL S4R_CSoundManager_LoadPlaylists(CSoundManager *self, int race, const char *dir);
bool     CC_THISCALL S4R_CSoundManager_LoadRacePlaylists(CSoundManager *self, int race, const char *dir);

#endif
