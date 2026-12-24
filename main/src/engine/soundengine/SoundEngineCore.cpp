/*
 * SoundEngineCore.cpp - the internal functions of SoundEngine.dll (image base 0x19000000) that work on the engine object
 * at 0x19007264, ported from the listing. Each member names its listing address in the comment; the S4R_SoundEngineCore_*
 * thunks at the bottom are the hook entry points (SoundEngineHooks.cpp).
 *
 * Verified against the listing (every hooked member): stack arguments and ret N, argument order, stores, call order, return
 * values, signedness. The listing's IAT calls through the 0x19004532 (DirectSoundEnumerate), 0x19004720 (strlen) and
 * 0x19004864 (_ftol) thunks are the same calls as the IAT slots they jump to; the IAT slots are called here directly.
 *
 * Boundary (called at their original addresses, not ported here):
 *   - the playlist entry methods 0x19002A84 (init), 0x19002A9F (add title), 0x19002B60 (next title), 0x19002B1A (clear);
 *   - the CRT helpers: operator new 0x190046EE, operator delete 0x1900468C, the start-up helper 0x19004540;
 *   - 0x19002459, 0x190029CB, 0x190028CC, 0x1900163D (EH frames / std::string / the DirectSound enumeration callback).
 *
 * Not hooked (not confirmed, the code is not in this file): StreamEndCallback 0x19001611 (forwards to OnStreamFinished),
 * Fade 0x19001E8E and UpdateFades 0x19001FA3 (x87 float math: the listing's 80-bit intermediates are not reproduced),
 * StartQueued 0x19002602 (depends on Fade and the playlist methods), OnStreamFinished 0x19002709. Perform calls UpdateFades
 * at its original address.
 */
#include <stddef.h>
#include <stdint.h>
#include "s4.h"
#include "SoundEngineCore.hpp"

namespace engine::soundengine {
namespace {

/* the import slot of SoundEngine.dll: the loader writes the target function's address into it */
template <typename Fn>
Fn Iat(uintptr_t slot)
{
    return reinterpret_cast<Fn>(*reinterpret_cast<void *const *>(slot));
}

/* Miles Sound System (mss32.dll), stdcall, through the IAT */
using AilVoid1 = void(CC_STDCALL *)(void *);
using AilInt1 = int32_t(CC_STDCALL *)(void *);
using AilVoid2 = void(CC_STDCALL *)(void *, int32_t);
using AilVoid2Ptr = void(CC_STDCALL *)(void *, void *);
using AilSetPreference = void(CC_STDCALL *)(int32_t, int32_t);

/* the playlist entry methods at their original addresses (thiscall) */
using EntryVoid = void(CC_THISCALL *)(void *);
using EntryUint = uint32_t(CC_THISCALL *)(void *);
using EntryPtr = const char *(CC_THISCALL *)(void *);
using EntryArg = void(CC_THISCALL *)(void *, int32_t);
using EntryArgPtr = void(CC_THISCALL *)(void *, void *);

inline void *Alloc(size_t size) { return reinterpret_cast<void *(CC_CDECL *)(size_t)>(0x190046EE)(size); }
inline void Free(void *block) { reinterpret_cast<void(CC_CDECL *)(void *)>(0x1900468C)(block); }

inline void *AddressOf(uintptr_t addr) { return reinterpret_cast<void *>(addr); }

constexpr int32_t kQueueEntrySize = 0x30; /* lea eax,[eax+eax*2]; shl eax,4 */
constexpr uintptr_t kStartStreamCallback = 0x19002362;
constexpr uintptr_t kStreamEndCallback = 0x19001611;
constexpr uintptr_t kSampleEndCallback = 0x1900236F;

SoundPlaylist *QueueAt(SoundEngineCore *self, int32_t index)
{
    return reinterpret_cast<SoundPlaylist *>(reinterpret_cast<uint8_t *>(self->queue) + index * kQueueEntrySize);
}

} // namespace

/* 0x1900165A (thiscall, no argument, returns this): sets the defaults, seeds the random numbers with the time(NULL). */
SoundEngineCore *SoundEngineCore::Construct()
{
    vtable = reinterpret_cast<void *>(kVTable);
    streamSlotCount = 0;
    sampleSlotCount = 0;
    format = 3;
    sampleRate = 0xAC44;
    digitalDriver = nullptr;
    samples = nullptr;
    streams = nullptr;
    fades = nullptr;
    soundCards = nullptr;
    queue = nullptr;
    timerInterval = 0;
    soundCardCount = 0;
    selectedSoundCard = -1;
    nextHandleId = 1;
    queueCount = 0;
    queueCursor = 0;
    const int32_t now = Iat<int32_t(CC_CDECL *)(void *)>(0x190050A0)(nullptr); /* time(NULL): msvcrt time_t is 32 bits */
    Iat<void(CC_CDECL *)(unsigned)>(0x1900506C)(static_cast<unsigned>(now));  /* srand */
    return this;
}

/* 0x1900175C (thiscall, no argument, returns the card count): clears the count and the selected card, then enumerates the
 * DirectSound drivers (ordinal 2 of DSOUND.dll, stdcall, 2 arguments: the callback and its context; the listing reaches it
 * through the jmp at 0x19004532). */
int32_t SoundEngineCore::EnumerateSoundCards()
{
    soundCardCount = 0;
    selectedSoundCard = -1;
    Iat<int32_t(CC_STDCALL *)(void *, void *)>(0x19005000)(AddressOf(0x1900163D), nullptr);
    return soundCardCount;
}

/* 0x19002A0D (thiscall, 1 argument, ret 4): selectedSoundCard = card. The only caller in the DLL is the export
 * RebuiltSoundEngine::SetSoundCard, so this is a member of the engine object (+0x1C), not of the playlist. */
void SoundEngineCore::SetSoundCard(int32_t card)
{
    selectedSoundCard = card;
}

/* 0x19001933 (thiscall, no argument, returns bool): sets the mixer preference, builds a PCM format from format/sampleRate
 * and opens the digital driver on the selected card (or the default card when none is selected). */
bool SoundEngineCore::OpenDriver()
{
    Iat<AilSetPreference>(0x19005174)(0xF, 0); /* AIL_set_preference */

    const int32_t stereo = (format & 2) != 0 ? 1 : 0;
    const int32_t channels = stereo + 1;
    const int32_t sixteen = format & 1;
    const int32_t bytesPerSample = (sixteen != 0 ? 1 : 0) + 1;
    PcmWaveFormat fmt;
    fmt.formatTag = 1;
    fmt.channels = static_cast<uint16_t>(channels);
    fmt.samplesPerSec = static_cast<uint32_t>(sampleRate);
    fmt.blockAlign = static_cast<uint16_t>(bytesPerSample * channels);
    fmt.avgBytesPerSec = static_cast<uint32_t>(fmt.blockAlign) * static_cast<uint32_t>(sampleRate);
    fmt.bitsPerSample = static_cast<uint16_t>((sixteen != 0 ? 8 : 0) + 8);

    int32_t device = -1;
    if (selectedSoundCard >= 0)
        device = soundCards[selectedSoundCard].deviceId;
    const int32_t result = Iat<int32_t(CC_STDCALL *)(void *, void *, int32_t, const void *)>(0x19005164)(
        &digitalDriver, nullptr, device, &fmt); /* AIL_waveOutOpen(&driver, 0, device, &format) */
    if (result == 0)
        return true;
    digitalDriver = nullptr;
    return false;
}

/* 0x190017FB (thiscall, no argument): frees the tables, then allocates the sample slots (with a handle each), the stream
 * slots, and the fade table (zeroed). */
void SoundEngineCore::AllocateTables()
{
    FreeTables();

    samples = static_cast<SoundSlot *>(Alloc(static_cast<size_t>(sampleSlotCount) * 0x10));
    for (int32_t i = 0; i < sampleSlotCount; ++i) {
        SoundSlot &slot = samples[i];
        slot.handle = Iat<void *(CC_STDCALL *)(void *)>(0x19005170)(digitalDriver); /* AIL_allocate_sample_handle */
        slot.lockedBuffer = nullptr;
        slot.id = -1;
    }

    streams = static_cast<SoundSlot *>(Alloc(static_cast<size_t>(streamSlotCount) * 0x10));
    for (int32_t i = 0; i < streamSlotCount; ++i) {
        SoundSlot &slot = streams[i];
        slot.handle = nullptr;
        slot.id = -1;
        slot.queueSlot = -1;
    }

    fades = static_cast<FadeRecord **>(Alloc(static_cast<size_t>(sampleSlotCount + streamSlotCount) * 4));
    for (int32_t i = 0; i < streamSlotCount + sampleSlotCount; ++i)
        fades[i] = nullptr;
}

/* 0x19002279 (thiscall, no argument): releases the sample buffers and handles, the streams and the fades, and frees the
 * three tables. */
void SoundEngineCore::FreeTables()
{
    if (samples) {
        for (int32_t i = 0; i < sampleSlotCount; ++i) {
            SoundSlot &slot = samples[i];
            if (slot.lockedBuffer)
                Iat<AilVoid1>(0x1900516C)(slot.lockedBuffer); /* AIL_mem_free_lock */
            slot.lockedBuffer = nullptr;
            if (slot.handle)
                Iat<AilVoid1>(0x190050D4)(slot.handle); /* AIL_release_sample_handle */
            slot.handle = nullptr;
        }
        Free(samples);
        samples = nullptr;
    }
    if (streams) {
        for (int32_t i = 0; i < streamSlotCount; ++i) {
            SoundSlot &slot = streams[i];
            if (slot.handle) {
                Iat<AilVoid1>(0x19005110)(slot.handle); /* AIL_close_stream */
                slot.handle = nullptr;
            }
        }
        Free(streams);
        streams = nullptr;
    }
    if (fades) {
        for (int32_t i = 0; i < streamSlotCount + sampleSlotCount; ++i) {
            if (fades[i])
                Free(fades[i]);
            fades[i] = nullptr;
        }
        Free(fades);
        fades = nullptr;
    }
}

/* 0x190018B6 (thiscall, no argument): the first stream slot without a handle, or -1. */
int32_t SoundEngineCore::FindFreeStream()
{
    for (int32_t i = 0; i < streamSlotCount; ++i) {
        if (streams[i].handle == nullptr)
            return i;
    }
    return -1;
}

/* 0x190018D6 (thiscall, no argument): the first sample slot whose AIL status is 1, 2 or 8 (finished). Its locked buffer is
 * released; the handle stays. Returns the slot index, or -1. */
int32_t SoundEngineCore::FindFinishedSample()
{
    for (int32_t i = 0; i < sampleSlotCount; ++i) {
        SoundSlot &slot = samples[i];
        const int32_t status = Iat<AilInt1>(0x19005168)(slot.handle); /* AIL_sample_status */
        if (status == 2 || status == 8 || status == 1) {
            if (slot.lockedBuffer)
                Iat<AilVoid1>(0x1900516C)(slot.lockedBuffer);
            slot.lockedBuffer = nullptr;
            return i;
        }
    }
    return -1;
}

/* 0x19001778 (thiscall, 6 arguments, ret 0x18, returns bool): sets the rate and the format (bit 0 = 16-bit when bits is 0x10,
 * bit 1 = stereo), the slot counts, sets the AIL preference, the redistribution directory and starts AIL, then opens the
 * driver and allocates the tables. */
bool SoundEngineCore::Init(const char *redistDir, int32_t rate, bool stereo, int32_t bits, int32_t sampleSlots,
                           int32_t streamSlots)
{
    sampleRate = rate;
    if (stereo)
        format = (bits == 0x10) ? 3 : 2;
    else
        format = (bits == 0x10) ? 1 : 0;
    streamSlotCount = streamSlots;
    sampleSlotCount = sampleSlots;

    Iat<AilSetPreference>(0x19005174)(1, sampleSlots + streamSlots + 8); /* AIL_set_preference */
    Iat<void(CC_STDCALL *)(const char *)>(0x19005178)(redistDir);       /* AIL_set_redist_directory */
    reinterpret_cast<void(CC_CDECL *)()>(0x19004540)();                 /* start-up helper (CRT) */
    Iat<void(CC_STDCALL *)()>(0x1900517C)();                            /* AIL_startup */

    if (!OpenDriver())
        return false;
    AllocateTables();
    return true;
}

/* 0x19001ACF (thiscall, 3 arguments, ret 0xC, returns the play id or 0): plays a sound file on a finished sample slot. The
 * AIL_set_named_sample_file arguments are (handle, file + 1, buffer + 4, size + 1, 0), as the listing pushes them. */
uint32_t SoundEngineCore::PlaySoundFile(const char *file, int32_t volume, int32_t pan)
{
    if (!digitalDriver)
        return 0;
    const int32_t index = FindFinishedSample();
    if (index == -1)
        return 0;

    SoundSlot &slot = samples[index];
    slot.lockedBuffer = Iat<void *(CC_STDCALL *)(const char *, int32_t)>(0x19005130)(file, -1); /* AIL_file_read */
    if (!slot.lockedBuffer)
        return 0;
    const int32_t size = Iat<int32_t(CC_STDCALL *)(const char *)>(0x19005134)(file); /* AIL_file_size */
    Iat<AilVoid1>(0x19005138)(slot.handle);                                           /* AIL_init_sample */

    const int32_t named = Iat<int32_t(CC_STDCALL *)(void *, const char *, void *, int32_t, int32_t)>(0x1900513C)(
        slot.handle, file + 1, static_cast<uint8_t *>(slot.lockedBuffer) + 4, size + 1, 0);
    if (named == 0)
        return 0;

    const int32_t id = nextHandleId;
    slot.id = id;
    nextHandleId++;
    slot.volume = static_cast<int16_t>(volume);
    Iat<AilVoid2>(0x19005140)(slot.handle, volume); /* AIL_set_sample_volume */
    slot.pan = static_cast<int16_t>(pan);
    Iat<AilVoid2>(0x19005144)(slot.handle, pan); /* AIL_set_sample_pan */
    Iat<AilVoid1>(0x19005148)(slot.handle);      /* AIL_start_sample */
    return static_cast<uint32_t>(id);
}

/* 0x19001B9E (thiscall, 7 arguments, ret 0x1C, returns the play id or 0): plays a sound from memory on a finished sample
 * slot; speed is a percentage of the sample's playback rate ((rate * speed) / 100, signed), eos asks for the end-of-sample
 * callback. */
uint32_t SoundEngineCore::PlaySoundFromMemory(void *buffer, const char *name, uint32_t size, int32_t volume, int32_t pan,
                                              int32_t speed, bool eos)
{
    if (!digitalDriver)
        return 0;
    const int32_t index = FindFinishedSample();
    if (index < 0)
        return 0;

    SoundSlot &slot = samples[index];
    Iat<AilVoid1>(0x19005138)(slot.handle); /* AIL_init_sample */
    const int32_t named = Iat<int32_t(CC_STDCALL *)(void *, const char *, void *, uint32_t, int32_t)>(0x1900513C)(
        slot.handle, name, buffer, size, 0);
    if (named == 0)
        return 0;

    const int32_t id = nextHandleId;
    slot.id = id;
    nextHandleId++;
    slot.volume = static_cast<int16_t>(volume);
    Iat<AilVoid2>(0x19005140)(slot.handle, volume); /* AIL_set_sample_volume */
    slot.pan = static_cast<int16_t>(pan);
    Iat<AilVoid2>(0x19005144)(slot.handle, pan); /* AIL_set_sample_pan */

    const int32_t rate = Iat<AilInt1>(0x19005124)(slot.handle); /* AIL_sample_playback_rate */
    const int32_t scaled = static_cast<int32_t>(static_cast<uint32_t>(rate) * static_cast<uint32_t>(speed));
    Iat<AilVoid2>(0x19005128)(slot.handle, scaled / 100); /* AIL_set_sample_playback_rate */

    if (eos)
        Iat<AilVoid2Ptr>(0x1900512C)(slot.handle, AddressOf(kSampleEndCallback)); /* AIL_register_EOS_callback */
    Iat<AilVoid1>(0x19005148)(slot.handle);                                       /* AIL_start_sample */
    return static_cast<uint32_t>(id);
}

/* 0x190019C6 (thiscall, 5 arguments, ret 0x14, returns the play id or 0): opens a stream on a free stream slot, sets its
 * volume and pan, optionally registers the start callback, puts it on a queue entry when queueSlot >= 0 (with the end
 * callback), and starts it. */
uint32_t SoundEngineCore::PlayStream(const char *file, int32_t volume, int32_t pan, bool withEndCallback, int32_t queueSlot)
{
    const int32_t index = FindFreeStream();
    if (index == -1)
        return 0;

    SoundSlot &slot = streams[index];
    slot.handle = Iat<void *(CC_STDCALL *)(void *, const char *, int32_t)>(0x1900514C)(digitalDriver, file, 0); /* AIL_open_stream */
    if (!slot.handle)
        return 0;

    const int32_t id = nextHandleId;
    slot.id = id;
    nextHandleId++;
    slot.streamActive = 1;
    slot.queueSlot = static_cast<int16_t>(queueSlot);
    slot.volume = static_cast<int16_t>(volume);
    Iat<AilVoid2>(0x19005150)(slot.handle, volume); /* AIL_set_stream_volume */
    slot.pan = static_cast<int16_t>(pan);
    Iat<AilVoid2>(0x19005154)(slot.handle, pan); /* AIL_set_stream_pan */
    Iat<AilVoid2>(0x19005158)(slot.handle, 0);   /* AIL_set_stream_position */

    if (withEndCallback)
        Iat<AilVoid2Ptr>(0x1900515C)(slot.handle, AddressOf(kStartStreamCallback)); /* AIL_register_stream_callback */
    if (queueSlot >= 0) {
        Iat<AilVoid2Ptr>(0x1900515C)(slot.handle, AddressOf(kStreamEndCallback));
        QueueAt(this, queueSlot)->SetField28(id);
        QueueAt(this, queueSlot)->SetStream(static_cast<int32_t>(reinterpret_cast<uintptr_t>(slot.handle)));
    }
    Iat<AilVoid1>(0x19005160)(slot.handle); /* AIL_start_stream */
    return static_cast<uint32_t>(slot.id);
}

/* 0x190021E6 (thiscall, no argument): stops every sample that has a play id. */
void SoundEngineCore::StopAllSamples()
{
    if (!samples)
        return;
    for (int32_t i = 0; i < sampleSlotCount; ++i) {
        if (samples[i].id != 0)
            StopSample(samples[i].id);
    }
}

/* 0x19002219 (thiscall, no argument): stops every stream that has a handle (end its callback, pause, close). */
void SoundEngineCore::StopAllStreams()
{
    if (!streams)
        return;
    for (int32_t i = 0; i < streamSlotCount; ++i) {
        SoundSlot &slot = streams[i];
        if (slot.handle) {
            Iat<AilVoid2Ptr>(0x1900515C)(slot.handle, nullptr); /* AIL_register_stream_callback */
            Iat<AilVoid2>(0x19005120)(slot.handle, 1);          /* AIL_pause_stream */
            Iat<AilVoid1>(0x19005110)(slot.handle);             /* AIL_close_stream */
            slot.handle = nullptr;
            slot.id = 0;
        }
    }
}

/* 0x19002118 (thiscall, 1 argument, ret 4): stops the play id: a stream is closed (its queue entry's position is read first),
 * a sample has its buffer freed and its AIL sample ended. */
void SoundEngineCore::StopSample(int32_t id)
{
    const int32_t streamIndex = FindStreamIndex(id);
    if (streamIndex >= 0) {
        SoundSlot &slot = streams[streamIndex];
        if (slot.queueSlot >= 0)
            QueueAt(this, slot.queueSlot)->UpdateStreamPosition();
        Iat<AilVoid1>(0x19005110)(slot.handle);                                    /* AIL_close_stream */
        slot.handle = nullptr;
        slot.id = 0;
        return;
    }

    const int32_t sampleIndex = FindSampleIndex(id);
    if (sampleIndex < 0)
        return;
    SoundSlot &slot = samples[sampleIndex];
    if (slot.lockedBuffer)
        Iat<AilVoid1>(0x1900516C)(slot.lockedBuffer); /* AIL_mem_free_lock */
    slot.lockedBuffer = nullptr;
    if (slot.handle)
        Iat<AilVoid1>(0x1900510C)(slot.handle); /* AIL_end_sample */
    slot.id = 0;
}

/* 0x19001C7D (thiscall, no argument): stops every sample and stream (when a driver is open). */
void SoundEngineCore::StopAll()
{
    if (!digitalDriver)
        return;
    if (samples) {
        for (int32_t i = 0; i < sampleSlotCount; ++i) {
            if (samples[i].id != 0)
                StopSample(samples[i].id);
            samples[i].id = 0;
        }
    }
    if (streams) {
        for (int32_t i = 0; i < streamSlotCount; ++i) {
            SoundSlot &slot = streams[i];
            if (slot.handle) {
                Iat<AilVoid2Ptr>(0x1900515C)(slot.handle, nullptr); /* AIL_register_stream_callback */
                Iat<AilVoid2>(0x19005120)(slot.handle, 1);          /* AIL_pause_stream */
                slot.id = 0;
            }
        }
    }
}

/* 0x19001D69 (thiscall, no argument): stops everything, frees the tables, shuts AIL down. */
void SoundEngineCore::Shutdown()
{
    StopAll();
    FreeTables();
    Iat<void(CC_STDCALL *)()>(0x19005114)(); /* AIL_shutdown */
}

/* 0x19001D56 (thiscall, no argument, returns the CPU percent or -1): the digital driver's CPU use. */
int32_t SoundEngineCore::GetCpuUsage()
{
    if (digitalDriver)
        return Iat<AilInt1>(0x19005108)(digitalDriver); /* AIL_digital_CPU_percent */
    return -1;
}

/* 0x19001D80 (thiscall, 2 arguments, ret 8, returns bool): sets the volume of a stream, or of a sample (stopping it when
 * the volume is 0). */
bool SoundEngineCore::ChangeVolume(int32_t id, int32_t volume)
{
    const int32_t streamIndex = FindStreamIndex(id);
    if (streamIndex >= 0) {
        SoundSlot &slot = streams[streamIndex];
        Iat<AilVoid2>(0x19005150)(slot.handle, volume); /* AIL_set_stream_volume */
        slot.volume = static_cast<int16_t>(volume);
        return true;
    }

    const int32_t sampleIndex = FindSampleIndex(id);
    if (sampleIndex < 0)
        return false;
    SoundSlot &slot = samples[sampleIndex];
    Iat<AilVoid2>(0x19005140)(slot.handle, volume); /* AIL_set_sample_volume */
    slot.volume = static_cast<int16_t>(volume);
    if (volume == 0) {
        StopSample(id);
        slot.id = 0;
    }
    return true;
}

/* 0x19001E01 (thiscall, 2 arguments, ret 8, returns bool): sets the pan of a stream, or of a sample. */
bool SoundEngineCore::ChangePan(int32_t id, int32_t pan)
{
    const int32_t streamIndex = FindStreamIndex(id);
    if (streamIndex >= 0) {
        Iat<AilVoid2>(0x19005154)(streams[streamIndex].handle, pan); /* AIL_set_stream_pan */
        return true;
    }
    const int32_t sampleIndex = FindSampleIndex(id);
    if (sampleIndex < 0)
        return false;
    Iat<AilVoid2>(0x19005144)(samples[sampleIndex].handle, pan); /* AIL_set_sample_pan */
    return true;
}

/* 0x19001E54 (thiscall, 1 argument, ret 4, returns the volume): the stored volume of a stream, else of a sample, else 0. */
int32_t SoundEngineCore::GetVolume(int32_t id)
{
    const int32_t streamIndex = FindStreamIndex(id);
    if (streamIndex >= 0)
        return streams[streamIndex].volume;
    const int32_t sampleIndex = FindSampleIndex(id);
    if (sampleIndex < 0)
        return 0;
    return samples[sampleIndex].volume;
}

/* 0x19001F56 (thiscall, 1 argument, ret 4): the ms per fade tick. */
void SoundEngineCore::SetTimerInterval(int32_t ms)
{
    timerInterval = ms;
}

/* 0x19001F60 (thiscall, no argument): one engine tick: closes the streams that have ended, then advances the fades by calling
 * UpdateFades at its original address (0x19001FA3; not hooked). */
void SoundEngineCore::Perform()
{
    if (streams) {
        for (int32_t i = 0; i < streamSlotCount; ++i) {
            SoundSlot &slot = streams[i];
            if (slot.handle && slot.streamActive == 0) {
                Iat<AilVoid1>(0x19005110)(slot.handle); /* AIL_close_stream */
                slot.handle = nullptr;
            }
        }
    }
    reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x19001FA3)(this);
}

/* 0x190020D4 (thiscall, 2 arguments, ret 8): initialises the queue entry of a list (0x19002A84, not ported). */
void SoundEngineCore::InitPlaylist(int32_t list, int32_t a)
{
    reinterpret_cast<EntryArg>(0x19002A84)(QueueAt(this, list), a);
}

/* 0x190020EF (thiscall, 3 arguments, ret 0xC, returns bool): adds a title to a queue entry (0x19002A9F, not ported). */
bool SoundEngineCore::AddTitleToPlaylist(int32_t list, void *file, int32_t fadeTime)
{
    if (!queue)
        return false;
    reinterpret_cast<void(CC_THISCALL *)(void *, void *, int32_t)>(0x19002A9F)(QueueAt(this, list), file, fadeTime);
    return true;
}

/* 0x190021B6 (thiscall, 1 argument, ret 4): the play id of the sample slot with this handle, or 0. */
int32_t SoundEngineCore::SampleIdByHandle(void *handle)
{
    for (int32_t i = 0; i < sampleSlotCount; ++i) {
        if (samples[i].handle == handle)
            return samples[i].id;
    }
    return 0;
}

/* 0x19002393 (thiscall, 1 argument, ret 4, returns bool): the id is a stream, or a sample that is not -1. */
bool SoundEngineCore::IsRunning(int32_t id)
{
    if (FindStreamIndex(id) >= 0)
        return true;
    return FindSampleIndex(id) != -1;
}

/* 0x190023C0 (thiscall, 1 argument, ret 4): the sample slot with this play id whose AIL status is 4, or -1. */
int32_t SoundEngineCore::FindSampleIndex(int32_t id)
{
    for (int32_t i = 0; i < sampleSlotCount; ++i) {
        SoundSlot &slot = samples[i];
        if (slot.id == id && Iat<AilInt1>(0x19005168)(slot.handle) == 4) /* AIL_sample_status */
            return i;
    }
    return -1;
}

/* 0x190023FF (thiscall, 1 argument, ret 4): the stream slot with this play id whose AIL stream status is 4 or 2, or -1. */
int32_t SoundEngineCore::FindStreamIndex(int32_t id)
{
    for (int32_t i = 0; i < streamSlotCount; ++i) {
        SoundSlot &slot = streams[i];
        if (slot.id != id)
            continue;
        if (Iat<AilInt1>(0x1900511C)(slot.handle) == 4) /* AIL_stream_status */
            return i;
        if (Iat<AilInt1>(0x1900511C)(slot.handle) == 2)
            return i;
    }
    return -1;
}

/* 0x1900254F (thiscall, 1 argument, ret 4): sets the volume of every stream with a handle. A stream is paused when the new
 * volume is 0 (pause flag 1), or resumed when it was silent and gets a volume (flag 0). */
void SoundEngineCore::SetStreamVolumes(int32_t volume)
{
    for (int32_t i = 0; i < streamSlotCount; ++i) {
        SoundSlot &slot = streams[i];
        if (!slot.handle)
            continue;
        if (volume == 0)
            Iat<AilVoid2>(0x19005120)(slot.handle, 1); /* AIL_pause_stream */
        else if (slot.volume == 0)
            Iat<AilVoid2>(0x19005120)(slot.handle, 0);
        slot.volume = static_cast<int16_t>(volume);
        Iat<AilVoid2>(0x19005150)(slot.handle, volume); /* AIL_set_stream_volume */
    }
}

/* 0x190025B9 (thiscall, 1 argument, ret 4): a volume of 0 stops every sample; otherwise each sample with a handle gets the
 * volume. The loop bound is streamSlotCount, as in the listing. */
void SoundEngineCore::SetSamplesVolume(int32_t volume)
{
    if (volume == 0) {
        StopAllSamples();
        return;
    }
    for (int32_t i = 0; i < streamSlotCount; ++i) {
        SoundSlot &slot = samples[i];
        if (!slot.handle)
            continue;
        Iat<AilVoid2>(0x19005140)(slot.handle, volume); /* AIL_set_sample_volume */
        slot.volume = static_cast<int16_t>(volume);
    }
}

/* 0x19002801 (thiscall, no argument): stops the samples and pauses the streams (when a driver is open). */
void SoundEngineCore::PauseAll()
{
    if (!digitalDriver)
        return;
    if (samples) {
        for (int32_t i = 0; i < sampleSlotCount; ++i) {
            if (samples[i].handle)
                Iat<AilVoid1>(0x190050F0)(samples[i].handle); /* AIL_stop_sample */
        }
    }
    if (streams) {
        for (int32_t i = 0; i < streamSlotCount; ++i) {
            if (streams[i].handle)
                Iat<AilVoid2>(0x19005120)(streams[i].handle, 1); /* AIL_pause_stream */
        }
    }
}

/* 0x19002867 (thiscall, no argument): resumes the samples and the streams (when a driver is open). */
void SoundEngineCore::ResumeAll()
{
    if (!digitalDriver)
        return;
    if (samples) {
        for (int32_t i = 0; i < sampleSlotCount; ++i) {
            if (samples[i].handle)
                Iat<AilVoid1>(0x190050D8)(samples[i].handle); /* AIL_resume_sample */
        }
    }
    if (streams) {
        for (int32_t i = 0; i < streamSlotCount; ++i) {
            if (streams[i].handle)
                Iat<AilVoid2>(0x19005120)(streams[i].handle, 0); /* AIL_pause_stream */
        }
    }
}

} // namespace engine::soundengine

/* ---- hook entry points: thiscall members with the listing's arguments; the callbacks are stdcall (as AIL calls them) ---- */
namespace engine::soundengine {

CC_THISCALL SoundEngineCore *S4R_SoundEngineCore_Construct(SoundEngineCore *self) { return self->Construct(); }
CC_THISCALL int32_t S4R_SoundEngineCore_EnumerateSoundCards(SoundEngineCore *self) { return self->EnumerateSoundCards(); }
CC_THISCALL void S4R_SoundEngineCore_SetSoundCard(SoundEngineCore *self, int32_t card) { self->SetSoundCard(card); }
CC_THISCALL bool S4R_SoundEngineCore_OpenDriver(SoundEngineCore *self) { return self->OpenDriver(); }
CC_THISCALL void S4R_SoundEngineCore_AllocateTables(SoundEngineCore *self) { self->AllocateTables(); }
CC_THISCALL void S4R_SoundEngineCore_FreeTables(SoundEngineCore *self) { self->FreeTables(); }
CC_THISCALL int32_t S4R_SoundEngineCore_FindFreeStream(SoundEngineCore *self) { return self->FindFreeStream(); }
CC_THISCALL int32_t S4R_SoundEngineCore_FindFinishedSample(SoundEngineCore *self) { return self->FindFinishedSample(); }
CC_THISCALL bool S4R_SoundEngineCore_Init(SoundEngineCore *self, const char *redistDir, int32_t rate, bool stereo,
                                          int32_t bits, int32_t sampleSlots, int32_t streamSlots)
{
    return self->Init(redistDir, rate, stereo, bits, sampleSlots, streamSlots);
}
CC_THISCALL uint32_t S4R_SoundEngineCore_PlaySoundFile(SoundEngineCore *self, const char *file, int32_t volume, int32_t pan)
{
    return self->PlaySoundFile(file, volume, pan);
}
CC_THISCALL uint32_t S4R_SoundEngineCore_PlaySoundFromMemory(SoundEngineCore *self, void *buffer, const char *name,
                                                             uint32_t size, int32_t volume, int32_t pan, int32_t speed,
                                                             bool eos)
{
    return self->PlaySoundFromMemory(buffer, name, size, volume, pan, speed, eos);
}
CC_THISCALL uint32_t S4R_SoundEngineCore_PlayStream(SoundEngineCore *self, const char *file, int32_t volume, int32_t pan,
                                                    bool withEndCallback, int32_t queueSlot)
{
    return self->PlayStream(file, volume, pan, withEndCallback, queueSlot);
}
CC_THISCALL void S4R_SoundEngineCore_StopAllSamples(SoundEngineCore *self) { self->StopAllSamples(); }
CC_THISCALL void S4R_SoundEngineCore_StopAllStreams(SoundEngineCore *self) { self->StopAllStreams(); }
CC_THISCALL void S4R_SoundEngineCore_StopSample(SoundEngineCore *self, int32_t id) { self->StopSample(id); }
CC_THISCALL void S4R_SoundEngineCore_StopAll(SoundEngineCore *self) { self->StopAll(); }
CC_THISCALL void S4R_SoundEngineCore_Shutdown(SoundEngineCore *self) { self->Shutdown(); }
CC_THISCALL int32_t S4R_SoundEngineCore_GetCpuUsage(SoundEngineCore *self) { return self->GetCpuUsage(); }
CC_THISCALL bool S4R_SoundEngineCore_ChangeVolume(SoundEngineCore *self, int32_t id, int32_t volume)
{
    return self->ChangeVolume(id, volume);
}
CC_THISCALL bool S4R_SoundEngineCore_ChangePan(SoundEngineCore *self, int32_t id, int32_t pan) { return self->ChangePan(id, pan); }
CC_THISCALL int32_t S4R_SoundEngineCore_GetVolume(SoundEngineCore *self, int32_t id) { return self->GetVolume(id); }
CC_THISCALL void S4R_SoundEngineCore_SetTimerInterval(SoundEngineCore *self, int32_t ms) { self->SetTimerInterval(ms); }
CC_THISCALL void S4R_SoundEngineCore_Perform(SoundEngineCore *self) { self->Perform(); }
CC_THISCALL void S4R_SoundEngineCore_InitPlaylist(SoundEngineCore *self, int32_t list, int32_t a) { self->InitPlaylist(list, a); }
CC_THISCALL bool S4R_SoundEngineCore_AddTitleToPlaylist(SoundEngineCore *self, int32_t list, void *file, int32_t fadeTime)
{
    return self->AddTitleToPlaylist(list, file, fadeTime);
}
CC_THISCALL int32_t S4R_SoundEngineCore_SampleIdByHandle(SoundEngineCore *self, void *handle)
{
    return self->SampleIdByHandle(handle);
}
CC_THISCALL bool S4R_SoundEngineCore_IsRunning(SoundEngineCore *self, int32_t id) { return self->IsRunning(id); }
CC_THISCALL int32_t S4R_SoundEngineCore_FindSampleIndex(SoundEngineCore *self, int32_t id) { return self->FindSampleIndex(id); }
CC_THISCALL int32_t S4R_SoundEngineCore_FindStreamIndex(SoundEngineCore *self, int32_t id) { return self->FindStreamIndex(id); }
CC_THISCALL void S4R_SoundEngineCore_SetStreamVolumes(SoundEngineCore *self, int32_t volume) { self->SetStreamVolumes(volume); }
CC_THISCALL void S4R_SoundEngineCore_SetSamplesVolume(SoundEngineCore *self, int32_t volume) { self->SetSamplesVolume(volume); }
CC_THISCALL void S4R_SoundEngineCore_PauseAll(SoundEngineCore *self) { self->PauseAll(); }
CC_THISCALL void S4R_SoundEngineCore_ResumeAll(SoundEngineCore *self) { self->ResumeAll(); }

/* 0x19002362 (stdcall, 1 argument, ret 4): the stream start callback: starts the stream (AIL_start_stream). */
CC_STDCALL void S4R_SoundEngineCore_StartStreamCallback(void *handle)
{
    Iat<AilVoid1>(0x19005160)(handle);
}

/* 0x1900236F (stdcall, 1 argument, ret 4): the sample end callback. With an engine object, a sample whose handle is not one of
 * the engine's sample ids (SampleIdByHandle == 0) is not started again; without an engine object it is always started. */
CC_STDCALL void S4R_SoundEngineCore_SampleEndCallback(void *handle)
{
    SoundEngineCore *engine = SoundEngineCore::Current();
    if (engine && engine->SampleIdByHandle(handle) == 0)
        return;
    Iat<AilVoid1>(0x19005148)(handle);
}

} // namespace engine::soundengine
