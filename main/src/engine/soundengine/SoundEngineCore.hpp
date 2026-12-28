/*
 * SoundEngineCore.hpp - the engine object behind RebuiltSoundEngine in SoundEngine.dll (image base 0x19000000). The object is
 * 0x44 bytes, built by 0x1900165A (vtable 0x190051B8) and kept in the global at 0x19007264 (Current()).
 *
 * Names are guesses from the uses in the listing (see SoundEngineCore.cpp); the layout is checked by the static_asserts.
 * Ported with their SEH frames or std::string: CreateQueue (0x19002459), CopyCardName (0x190029CB). Not ported: 0x190028CC, 0x1900163D.
 */
#ifndef S4R_SOUNDENGINE_SOUNDENGINECORE_HPP
#define S4R_SOUNDENGINE_SOUNDENGINECORE_HPP

#include <stddef.h>
#include <stdint.h>
#include "SoundSlot.hpp"
#include "FadeRecord.hpp"
#include "SoundCardInfo.hpp"
#include "SoundPlaylist.hpp"
#include "msvc6.h"
#include "msvc6_string.h"

namespace engine::soundengine {

class SoundEngineCore {
public:
    /* the WAVEFORMAT block OpenDriver builds on the stack for AIL_waveOutOpen (16 bytes, PCM) */
    struct PcmWaveFormat {
        uint16_t formatTag;      /* +0x0: 1 (PCM) */
        uint16_t channels;       /* +0x2 */
        uint32_t samplesPerSec;  /* +0x4 */
        uint32_t avgBytesPerSec; /* +0x8 */
        uint16_t blockAlign;     /* +0xC */
        uint16_t bitsPerSample;  /* +0xE: 8 or 16 */
    };
    static_assert(sizeof(PcmWaveFormat) == 0x10, "PcmWaveFormat is 16 bytes");

    /* the vtable the constructor stores (0x190051B8) */
    static constexpr uintptr_t kVTable = 0x190051B8;

    /* 0x19007264: the engine object used by every export and callback (a pointer variable). */
    static SoundEngineCore *&Current() { return *reinterpret_cast<SoundEngineCore **>(0x19007264); }

    /* the fields, by offset */
    void *vtable;               /* +0x00 */
    int32_t streamSlotCount;    /* +0x04: entries of streams (from Init's last argument) */
    int32_t sampleSlotCount;    /* +0x08: entries of samples (from Init's fifth argument) */
    int32_t format;             /* +0x0C: bit 0 = 16-bit, bit 1 = stereo (0..3) */
    int32_t sampleRate;         /* +0x10: 44100 by default */
    int32_t timerInterval;      /* +0x14: ms per tick for fades (SetTimerInterval) */
    int32_t soundCardCount;     /* +0x18: counted by the DirectSound enumeration */
    int32_t selectedSoundCard;  /* +0x1C: index into soundCards, -1 = default device (SetSoundCard) */
    int32_t nextHandleId;       /* +0x20: the next play id (starts at 1) */
    void *digitalDriver;        /* +0x24: HDIGDRIVER from AIL_waveOutOpen */
    SoundSlot *samples;         /* +0x28: sampleSlotCount entries */
    SoundSlot *streams;         /* +0x2C: streamSlotCount entries */
    FadeRecord **fades;         /* +0x30: streamSlotCount + sampleSlotCount pointers */
    SoundCardInfo *soundCards;  /* +0x34 */
    SoundPlaylist *queue;       /* +0x38: queueCount playlist entries, 0x30 bytes each */
    int32_t queueCount;         /* +0x3C: number of queue entries */
    int32_t queueCursor;        /* +0x40: the queue entry playing now */

    /* ported functions (the listing address is in each comment in SoundEngineCore.cpp) */
    SoundEngineCore *Construct();
    int32_t EnumerateSoundCards();
    void SetSoundCard(int32_t card);
    bool OpenDriver();
    void AllocateTables();
    void FreeTables();
    int32_t FindFreeStream();
    int32_t FindFinishedSample();
    bool Init(const char *redistDir, int32_t rate, bool stereo, int32_t bits, int32_t sampleSlots, int32_t streamSlots);
    uint32_t PlaySoundFile(const char *file, int32_t volume, int32_t pan);
    uint32_t PlaySoundFromMemory(void *buffer, const char *name, uint32_t size, int32_t volume, int32_t pan,
                                 int32_t speed, bool eos);
    uint32_t PlayStream(const char *file, int32_t volume, int32_t pan, bool withEndCallback, int32_t queueSlot);
    void StopAllSamples();
    void StopAllStreams();
    void StopSample(int32_t id);
    /* 0x190027D7 (thiscall, one argument: the handle, ret 4): every sample slot with this handle gets id 0 (free). */
    void ClearSampleHandle(uint32_t handle);
    /* 0x190016D2 (thiscall, no argument, ret 0): the destructor body (SoundEngineCore_Lifetime.cpp). */
    void Destruct();
    /* 0x190016B6 (thiscall, one argument: flags, ret 4; returns this): the scalar deleting destructor. */
    SoundEngineCore *DeletingDestruct(uint8_t flags);
    /* 0x1900163D (stdcall, four arguments, ret 0x10; returns 1): the DirectSound enumeration callback (SoundEngineCore_Devices.cpp). */
    static int32_t EnumerateSoundCard(void *guid, const char *description);
    /* 0x19002A17 (thiscall, no argument, ret 0): forwards to the queue's stream rewind (SoundEngineCore_Queue.cpp). */
    void RewindQueueStream();
    void StopAll();
    void Shutdown();
    int32_t GetCpuUsage();
    bool ChangeVolume(int32_t id, int32_t volume);
    bool ChangePan(int32_t id, int32_t pan);
    int32_t GetVolume(int32_t id);
    bool Fade(int32_t id, int32_t volume, int32_t ms);
    void SetTimerInterval(int32_t ms);
    void Perform();
    void UpdateFades();
    void InitPlaylist(int32_t list, int32_t a);
    bool AddTitleToPlaylist(int32_t list, void *file, int32_t fadeTime);
    /* 0x19002459 (thiscall, 1 argument, ret 4): frees the old queue, then queue = count entries (see SoundEngineCore.cpp) */
    void CreateQueue(int32_t count);
    /* 0x190029CB (thiscall, 2 arguments: result, index; ret 8; returns result): copies the name of sound card index into result */
    msvc6::MsvcString *CopyCardName(msvc6::MsvcString *result, int32_t index);
    int32_t SampleIdByHandle(void *handle);
    bool IsRunning(int32_t id);
    int32_t FindSampleIndex(int32_t id);
    int32_t FindStreamIndex(int32_t id);
    void SetStreamVolumes(int32_t volume);
    void SetSamplesVolume(int32_t volume);
    int32_t StartQueued(int32_t list, int32_t volume);
    uint32_t PlayQueueEntry(int32_t list, int32_t volume);
    void PauseAll();
    void ResumeAll();
    void OnStreamFinished(void *handle);
};

static_assert(offsetof(SoundEngineCore, vtable) == 0x00, "vtable");
static_assert(offsetof(SoundEngineCore, streamSlotCount) == 0x04, "streamSlotCount");
static_assert(offsetof(SoundEngineCore, sampleSlotCount) == 0x08, "sampleSlotCount");
static_assert(offsetof(SoundEngineCore, format) == 0x0C, "format");
static_assert(offsetof(SoundEngineCore, sampleRate) == 0x10, "sampleRate");
static_assert(offsetof(SoundEngineCore, timerInterval) == 0x14, "timerInterval");
static_assert(offsetof(SoundEngineCore, soundCardCount) == 0x18, "soundCardCount");
static_assert(offsetof(SoundEngineCore, selectedSoundCard) == 0x1C, "selectedSoundCard");
static_assert(offsetof(SoundEngineCore, nextHandleId) == 0x20, "nextHandleId");
static_assert(offsetof(SoundEngineCore, digitalDriver) == 0x24, "digitalDriver");
static_assert(offsetof(SoundEngineCore, samples) == 0x28, "samples");
static_assert(offsetof(SoundEngineCore, streams) == 0x2C, "streams");
static_assert(offsetof(SoundEngineCore, fades) == 0x30, "fades");
static_assert(offsetof(SoundEngineCore, soundCards) == 0x34, "soundCards");
static_assert(offsetof(SoundEngineCore, queue) == 0x38, "queue");
static_assert(offsetof(SoundEngineCore, queueCount) == 0x3C, "queueCount");
static_assert(offsetof(SoundEngineCore, queueCursor) == 0x40, "queueCursor");
static_assert(sizeof(SoundEngineCore) == 0x44, "SoundEngineCore is 0x44 bytes");

/* hook entry point of ClearSampleHandle (SoundEngineCore_SampleSlots.cpp) */
CC_THISCALL void S4R_SoundEngineCore_ClearSampleHandle(SoundEngineCore *self, uint32_t handle);
CC_THISCALL void S4R_SoundEngineCore_Destruct(SoundEngineCore *self);
CC_THISCALL SoundEngineCore *S4R_SoundEngineCore_DeletingDestruct(SoundEngineCore *self, uint8_t flags);
CC_STDCALL int32_t S4R_SoundEngineCore_EnumerateSoundCard(void *guid, const char *description, const char *module, void *context);
CC_THISCALL void S4R_SoundEngineCore_RewindQueueStream(SoundEngineCore *self);

} // namespace engine::soundengine

#endif
