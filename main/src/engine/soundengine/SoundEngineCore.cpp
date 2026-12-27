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
 *   - the playlist entry method 0x19002A9F (add title: SEH frame and std::string);
 *   - the CRT helpers: operator new 0x190046EE, operator delete 0x1900468C, the start-up helper 0x19004540;
 *   - 0x19002459, 0x190029CB, 0x190028CC, 0x1900163D (EH frames / std::string / the DirectSound enumeration callback).
 *
 * Ported here and hooked: OnStreamFinished 0x19002709, StreamEndCallback 0x19001611, StartQueued 0x19002602 (its two fades
 * are Fade), PlayQueueEntry 0x1900250E, Fade 0x19001E8E and UpdateFades 0x19001FA3 (the x87 parts in inline asm, the listing's
 * instructions in the same order; see the helpers above Construct). The playlist methods they use are in SoundPlaylist.cpp.
 */
#include <stddef.h>
#include <stdint.h>
#include "s4.h"
#include "SoundEngineCore.hpp"
#include "UnwindGuard.hpp"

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

/* ---- the x87 parts of Fade (0x19001E8E) and UpdateFades (0x19001FA3): the listing's instructions in the listing's order. The
 * 80-bit intermediates of the listing are kept: nothing is computed in C++ float arithmetic. The MSVCRT _ftol (the DLL's import
 * at 0x1900509C; the listing jumps there from 0x19004864) takes st(0) and returns the truncated value in eax. */
#define S4R_X87_CLOBBERS "st", "st(1)", "st(2)", "memory"

// Origin (inferred): compiler-generated from ordinary C++: a double copy (fld/fstp) in Fade (0x19001E8E)
// Float to int: none
/* 0x19001EDD (found record) and 0x19001F07 (new record): temp = the value of the record, or (double)GetVolume(id) */
void FadeTempFromValue(double &temp, const FadeRecord *rec)
{
    __asm__ volatile("fldl %[value]\n\t"
                     "fstpl %[temp]"
                     : [temp] "=m"(temp)
                     : [value] "m"(rec->value)
                     : S4R_X87_CLOBBERS);
}

// Origin (inferred): compiler-generated from ordinary C++: fild and fstp of a double in Fade (0x19001E8E)
// Float to int: none
void FadeTempFromVolume(double &temp, int32_t oldVolume)
{
    __asm__ volatile("fildl %[volume]\n\t"
                     "fstpl %[temp]"
                     : [temp] "=m"(temp)
                     : [volume] "m"(oldVolume)
                     : S4R_X87_CLOBBERS);
}

// Origin (inferred): compiler-generated from ordinary C++: double arithmetic with fild/fidiv/fdivp in Fade (0x19001E8E)
// Float to int: none
/* 0x19001F28 .. 0x19001F4A: value = temp; target = (double)volume; step = (volume - temp) / (ms / timerInterval) */
void FadeStoreRecord(FadeRecord *rec, double temp, int32_t volume, int32_t ms, int32_t interval)
{
    __asm__ volatile("fldl %[temp]\n\t"
                     "fstpl %[value]\n\t"
                     "fildl %[volume]\n\t"
                     "fstl %[target]\n\t"
                     "fsubl %[temp]\n\t"
                     "fildl %[ms]\n\t"
                     "fidivl %[interval]\n\t"
                     ".byte 0xDE, 0xF9\n\t" /* fdivp st(1), st: st(1) = st(1) / st(0), pop */
                     "fstpl %[step]"
                     : [value] "=m"(rec->value), [target] "=m"(rec->target), [step] "=m"(rec->step)
                     : [temp] "m"(temp), [volume] "m"(volume), [ms] "m"(ms), [interval] "m"(interval)
                     : S4R_X87_CLOBBERS);
}

// Origin (inferred): compiler-generated from ordinary C++: fadd on the value, then _ftol in UpdateFades (0x19001FA3)
// Float to int: _ftol truncation
/* 0x19001FC7 .. 0x19001FF0: value += step (fld step; fadd value; fstp value), then st(0) = value and _ftol. Returns eax. */
int32_t FadeAdvanceTicks(FadeRecord *rec, void *ftol)
{
    int32_t result;
    __asm__ volatile("fldl %[step]\n\t"
                     "faddl %[value]\n\t"
                     "fstpl %[value]\n\t"
                     "fldl %[value]\n\t"
                     "calll *%[ftol]\n\t"
                     "movl %%eax, %[result]"
                     : [result] "=m"(result), [value] "+m"(rec->value)
                     : [step] "m"(rec->step), [ftol] "m"(ftol)
                     : "eax", "ecx", "edx", "st", "st(1)", "st(2)", "memory");
    return result;
}

// Origin (inferred): compiler-generated from ordinary C++: fcomp against 0.0 with fnstsw in UpdateFades (0x19001FA3)
// Float to int: none
/* 0x1900205B .. 0x19002078 and 0x19002083..: the fade's end test. stepUp = step > 0.0 (ja after the first compare); valueBelow =
 * value < target or unordered (jb); valueAbove = value > target (ja). The flags come from fnstsw/sahf as in the listing. */
void FadeCompare(const FadeRecord *rec, unsigned char &stepUp, unsigned char &valueBelow, unsigned char &valueAbove)
{
    __asm__ volatile("fldl %[step]\n\t"
                     "fcompl %[zero]\n\t"
                     "fldl %[value]\n\t"
                     "fnstsw %%ax\n\t"
                     "fcompl %[target]\n\t"
                     "sahf\n\t"
                     "seta %[up]\n\t"
                     "fnstsw %%ax\n\t"
                     "sahf\n\t"
                     "setb %[below]\n\t"
                     "seta %[above]"
                     : [up] "=q"(stepUp), [below] "=q"(valueBelow), [above] "=q"(valueAbove)
                     : [step] "m"(rec->step), [zero] "m"(*reinterpret_cast<const double *>(0x190051C0)), [value] "m"(rec->value),
                       [target] "m"(rec->target)
                     : "eax", "cc", "st", "st(1)", "st(2)", "memory");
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
            /* the handle first: see StopSample */
            if (slot.handle)
                Iat<AilVoid1>(0x190050D4)(slot.handle); /* AIL_release_sample_handle */
            slot.handle = nullptr;
            if (slot.lockedBuffer)
                Iat<AilVoid1>(0x1900516C)(slot.lockedBuffer); /* AIL_mem_free_lock */
            slot.lockedBuffer = nullptr;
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
    /* bug of the original fixed: it frees the buffer first, while Miles' mixer thread is still reading it (the sample
     * found above is playing), which crashed in mss32.dll when a briefing's speech was stopped */
    if (slot.handle)
        Iat<AilVoid1>(0x1900510C)(slot.handle); /* AIL_end_sample */
    if (slot.lockedBuffer)
        Iat<AilVoid1>(0x1900516C)(slot.lockedBuffer); /* AIL_mem_free_lock */
    slot.lockedBuffer = nullptr;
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
    UpdateFades();
}

/* Original listing of 0x19001FA3 (SoundEngine.dll), kept as the reference for this port. Operands: [esp+0x10] = loop index i (the
 * saved ecx slot), [esi+4] streamSlotCount, [esi+8] sampleSlotCount, [esi+0x28] samples, [esi+0x2C] streams, [esi+0x30] fades.
 * Each record: +0x8 value, +0x10 target, +0x18 step, +0x0 id. The AIL and engine calls are the ported ones.
 *
 *   19001FA3: push ecx; push ebx; push ebp; push esi; mov esi,ecx; push edi
 *   19001FAA: cmp dword [esi+0x30],0; je 190020ce                ; no fades: return
 *   19001FB4: mov eax,[esi+4]; and dword [esp+0x10],0            ; i = 0
 *   19001FBC: add eax,[esi+8]; test eax,eax; jle 190020ce        ; total <= 0: return
 *   19001FC7: mov eax,[esp+0x10]; mov edi,eax; mov eax,[esi+0x30]; shl edi,2
 *   19001FD3: mov eax,[edi+eax]                  ; rec = fades[i]
 *   19001FD6: test eax,eax; je 1900209c           ; null: next
 *   19001FDE: fld qword [eax+0x18]               ; st0 = step
 *   19001FE1: fadd qword [eax+8]                 ; st0 = step + value
 *   19001FE4: fstp qword [eax+8]                 ; value = st0
 *   19001FE7: mov eax,[esi+0x30]; mov ebp,[edi+eax]    ; ebp = rec
 *   19001FED: fld qword [ebp+8]                  ; st0 = value (argument of _ftol)
 *   19001FF0: call 19004864 (_ftol: jmp [0x1900509C]); eax = (int) truncated value
 *   19001FF5: mov ebx,eax; test ebx,ebx; jge 19001fff; xor ebx,ebx; jmp 19002007   ; below 0 -> 0
 *   19001FFF: cmp ebx,0x7f; jle 19002007; push 0x7f; pop ebx                      ; above 127 -> 127
 *   19002007: push [ebp]                          ; rec->id
 *   1900200A: mov ecx,esi; call 190023ff           ; FindStreamIndex(id)
 *   19002011: test eax,eax; jl 1900202d
 *   19002015: shl eax,4; mov ebp,eax; mov eax,[esi+0x2c]
 *   1900201D: push ebx; push [eax+ebp+8]; call [0x19005150]        ; AIL_set_stream_volume(handle, volume)
 *   19002028: mov eax,[esi+0x2c]; jmp 19002056
 *   1900202D: mov eax,[esi+0x30]; mov ecx,esi; mov eax,[edi+eax]; push [eax]
 *   19002037: call 190023c0                        ; FindSampleIndex(id)
 *   1900203C: test eax,eax; jl 190020b2           ; not a sample: free the record and return
 *   19002040: shl eax,4; mov ebp,eax; mov eax,[esi+0x28]
 *   19002048: push ebx; push [eax+ebp+8]; call [0x19005140]        ; AIL_set_sample_volume(handle, volume)
 *   19002053: mov eax,[esi+0x28]
 *   19002056: mov word [eax+ebp+4],bx             ; slot.volume = volume
 *   1900205B: mov eax,[esi+0x30]; mov ecx,[edi+eax]               ; ecx = rec
 *   19002061: fld qword [ecx+0x18]               ; st0 = step
 *   19002064: fcomp qword [0x190051C0]           ; compare with 0.0, pop
 *   1900206A: fld qword [ecx+8]                  ; st0 = value
 *   1900206D: fnstsw ax                           ; AX = status (step vs 0.0)
 *   1900206F: fcomp qword [ecx+0x10]             ; value vs target, pop
 *   19002072: sahf                                ; flags from step vs 0.0
 *   19002073: fnstsw ax                           ; AX = status (value vs target)
 *   19002075: ja 1900208b                         ; step > 0.0
 *   19002077: sahf                                ; flags from value vs target
 *   19002078: ja 1900209c                         ; value > target: keep
 *   1900207A: push [ecx]; mov ecx,esi; call 19002118   ; StopSample(id)
 *   19002083: mov eax,[esi+0x30]; push [edi+eax]   ; the record
 *   1900208F: call 1900468c (operator delete); mov eax,[esi+0x30]; pop ecx; and dword [edi+eax],0
 *   1900208B: sahf                                ; flags from value vs target
 *   1900208C: jb 1900209c                         ; value < target (or unordered): keep
 *   1900208E: push ecx; call 1900468c; ...; and dword [edi+eax],0      ; rising fade reached target: free, no StopSample
 *   1900209C: mov eax,[esi+4]; inc dword [esp+0x10]; add eax,[esi+8]; cmp [esp+0x10],eax; jl 19001fc7
 *   190020B2: mov eax,[esp+0x10]; ... push [edi+eax]; call 1900468c; ... and dword [edi+eax],0; (falls into the return)
 *   190020CE: pop edi; pop esi; pop ebp; pop ebx; pop ecx; ret
 */
/* 0x19001FA3 (thiscall, no argument, ret 0): one fade tick over every fade record (streams first, then samples, by index). The
 * value moves by step; the volume is set to the value truncated (_ftol) and clamped to 0..127, on the stream or the sample of
 * the id (a record whose id is neither a stream nor a sample ends the loop, as in the listing). Then the record ends when the
 * value reaches the target: for a rising fade (step > 0) when value >= target, which leaves the sound playing; otherwise
 * (step <= 0) when value <= target, which first stops the sample (StopSample) and then frees the record. */
void SoundEngineCore::UpdateFades()
{
    if (!fades)
        return;

    for (int32_t i = 0; i < streamSlotCount + sampleSlotCount; ++i) {
        FadeRecord *rec = fades[i];
        if (!rec)
            continue;

        int32_t ticks = FadeAdvanceTicks(rec, Iat<void *>(0x1900509C)); /* _ftol: MSVCRT import of SoundEngine.dll */
        if (ticks < 0)
            ticks = 0;
        else if (ticks > 0x7F)
            ticks = 0x7F;

        const int32_t streamIndex = FindStreamIndex(rec->id);
        if (streamIndex >= 0) {
            SoundSlot &slot = streams[streamIndex];
            Iat<AilVoid2>(0x19005150)(slot.handle, ticks); /* AIL_set_stream_volume */
            slot.volume = static_cast<int16_t>(ticks);
        } else {
            const int32_t sampleIndex = FindSampleIndex(rec->id);
            if (sampleIndex < 0) {
                /* the original frees this record and returns: the rest of the fades are not updated this tick */
                Free(fades[i]);
                fades[i] = nullptr;
                return;
            }
            SoundSlot &slot = samples[sampleIndex];
            Iat<AilVoid2>(0x19005140)(slot.handle, ticks); /* AIL_set_sample_volume */
            slot.volume = static_cast<int16_t>(ticks);
        }

        unsigned char stepUp = 0;
        unsigned char valueBelow = 0;
        unsigned char valueAbove = 0;
        FadeCompare(rec, stepUp, valueBelow, valueAbove);
        if (stepUp) {
            if (valueBelow)
                continue;
        } else {
            if (valueAbove)
                continue;
            StopSample(rec->id);
        }
        Free(fades[i]);
        fades[i] = nullptr;
    }
}

/* 0x190020D4 (thiscall, 2 arguments, ret 8): initialises the queue entry of a list (SoundPlaylist::Init). */
void SoundEngineCore::InitPlaylist(int32_t list, int32_t a)
{
    QueueAt(this, list)->Init(a);
}

/* 0x19002709 (thiscall, 1 argument, ret 4): the end of the stream with this handle. Finds its slot (the first whose handle is
 * the argument; nothing when none). When the slot has a queue entry, that entry advances to its next title and the title is
 * played on a new stream with the finished slot's volume and pan (no callbacks). The finished slot is cleared: streamActive 0,
 * id 0, queueSlot -1. Then the new stream's slot gets the finished play id, and the queue entry gets it too (SetField28).
 * Bug of the original kept: when GetCurrentTitle gives null, the new play id is the byte offset of the queue entry
 * (queueSlot * 0x30), and FindStreamIndex and the store use it without a check (a -1 index writes before the slot array). */
void SoundEngineCore::OnStreamFinished(void *handle)
{
    int32_t i = 0;
    while (i < streamSlotCount && streams[i].handle != handle)
        ++i;
    if (i >= streamSlotCount)
        return;

    SoundSlot &finished = streams[i];
    const int32_t finishedId = finished.id;
    const int32_t queueSlot = finished.queueSlot;
    int32_t newId = 0;
    if (queueSlot != -1) {
        SoundPlaylist *entry = QueueAt(this, queueSlot);
        entry->NextTitle();
        const char *title = entry->GetCurrentTitle();
        if (title)
            newId = static_cast<int32_t>(PlayStream(title, finished.volume, finished.pan, false, queueSlot));
        else
            newId = queueSlot * kQueueEntrySize; /* bug of the original kept: the offset is used as the play id */
    }

    finished.streamActive = 0;
    finished.id = 0;
    finished.queueSlot = -1;
    if (newId == 0)
        return;

    const int32_t index = FindStreamIndex(newId);
    SoundSlot *newSlot = reinterpret_cast<SoundSlot *>(reinterpret_cast<uint8_t *>(streams) + static_cast<intptr_t>(index) * 16);
    newSlot->id = finishedId;
    QueueAt(this, queueSlot)->SetField28(finishedId);
}

/* 0x19002602 (thiscall, 2 arguments, ret 8, returns the new play id or 0): switches the queue to list. The cursor entry keeps
 * its index, which list takes over (its own index is restored when the title cannot be played). Then the new title plays on a
 * stream without callbacks, the cursor's stream (when it is not the new one) loses its queue slot, list's stream position is
 * set, the cursor becomes list, and both streams fade: the cursor's to 0, the new one to volume, over list's item value. The
 * two fades are the original 0x19001E8E (not ported). */
int32_t SoundEngineCore::StartQueued(int32_t list, int32_t volume)
{
    if (!queue || list >= queueCount)
        return 0;

    SoundPlaylist *cursor = QueueAt(this, queueCursor);
    const int32_t cursorPlayId = cursor->GetField28();
    const int32_t cursorIndex = cursor->GetIndex();

    SoundPlaylist *entry = QueueAt(this, list);
    const int32_t listIndex = entry->GetIndex();
    entry->SetIndex(cursorIndex);

    int32_t newId = 0;
    const char *title = entry->GetCurrentTitle();
    if (title)
        newId = static_cast<int32_t>(PlayStream(title, 0, 0x40, false, list));
    if (newId == 0) {
        entry->SetIndex(listIndex);
        return 0;
    }

    if (cursorPlayId != 0 && cursorPlayId != newId) {
        const int32_t index = FindStreamIndex(cursorPlayId);
        if (index >= 0)
            streams[index].queueSlot = -1;
    }
    entry->SeekStream();
    queueCursor = list;

    const int32_t ms = static_cast<int32_t>(entry->GetItemValue(entry->GetIndex()));
    Fade(cursorPlayId, 0, ms);
    Fade(newId, volume, ms);
    return newId;
}

/* Original listing of 0x19001E8E (SoundEngine.dll), kept as the reference for this port. Operands: [ebp+8] = id, [ebp+0xC] =
 * volume, [ebp+0x10] = ms, [ebp-4] = cursor into fades, [ebp-8] = index (-1) or the old volume, [ebp-0xC] = temp double,
 * [esi+4] streamSlotCount, [esi+8] sampleSlotCount, [esi+0x14] timerInterval, [esi+0x30] fades.
 *
 *   19001E8E: push ebp; mov ebp,esp; sub esp,0xC; push ebx; push esi; mov esi,ecx; xor eax,eax
 *   19001E9A: or ebx,-1; push edi; cmp [esi+0x14],eax; mov [ebp-8],ebx; je 19001f03   ; timerInterval == 0 -> false
 *   19001EA6: mov ecx,[esi+8]; mov edx,[esi+4]; add ecx,edx; cmp ecx,eax; jle 19001ee5  ; total slots
 *   19001EB2: mov edi,[esi+0x30]; mov [ebp-4],edi
 *   19001EB8: mov edx,[ebp-4]; mov edx,[edx]; test edx,edx; je 19001ecb             ; fades[i] == null: skip
 *   19001EC1: mov ebx,[ebp+8]; cmp [edx],ebx; je 19001ed6                           ; rec->id == id: found
 *   19001EC8: mov ebx,[ebp-8]                                                        ; ebx = -1 again
 *   19001ECB: add dword [ebp-4],4; inc eax; cmp eax,ecx; jl 19001eb8
 *   19001ED4: jmp 19001ee5
 *   19001ED6: mov edx,[edi+eax*4]; mov ebx,eax; test eax,eax
 *   19001EDD: fld qword [edx+8]                  ; st0 = rec->value
 *   19001EE0: fstp qword [ebp-0xC]               ; temp = value
 *   19001EE3: jge 19001f28                       ; index >= 0: use the record
 *   19001EE5: xor edx,edx; test ecx,ecx; jle 19001eff
 *   19001EEB: mov eax,[esi+0x30]
 *   19001EEE: cmp dword [eax],0; je 19001efd    ; first free slot
 *   19001EF3: inc edx; add eax,4; cmp edx,ecx; jl 19001eee; jmp 19001eff
 *   19001EFD: mov ebx,edx
 *   19001EFF: test ebx,ebx; jge 19001f07; (no slot) 19001F03: xor al,al; jmp 19001f4f   ; return false
 *   19001F07: push [ebp+8]; mov ecx,esi; call 19001e54                ; GetVolume(id)
 *   19001F11: mov [ebp-8],eax
 *   19001F14: push 0x20; fild dword [ebp-8]      ; st0 = (double)old volume
 *   19001F19: fstp qword [ebp-0xC]               ; temp
 *   19001F1C: call 190046ee (operator new); pop ecx      ; new FadeRecord (0x20 bytes)
 *   19001F22: mov ecx,[esi+0x30]; mov [ecx+ebx*4],eax   ; fades[index] = record
 *   19001F28: mov eax,[esi+0x30]; mov ecx,[ebp+8]
 *   19001F2E: fld qword [ebp-0xC]               ; st0 = temp
 *   19001F31: mov eax,[eax+ebx*4]               ; eax = fades[index]
 *   19001F34: fstp qword [eax+8]                 ; rec->value = temp
 *   19001F37: fild dword [ebp+0xC]               ; st0 = (double)volume
 *   19001F3A: mov [eax],ecx                      ; rec->id = id
 *   19001F3C: fst qword [eax+0x10]               ; rec->target = (double)volume (st0 kept)
 *   19001F3F: fsub qword [ebp-0xC]               ; st0 = volume - temp (80-bit)
 *   19001F42: fild dword [ebp+0x10]              ; st0 = ms, st1 = volume - temp
 *   19001F45: fidiv dword [esi+0x14]             ; st0 = ms / timerInterval
 *   19001F48: fdivp st(1)                        ; st1 = (volume - temp) / st0, pop (DE F9)
 *   19001F4A: fstp qword [eax+0x18]              ; rec->step
 *   19001F4D: mov al,1                           ; return true
 *   19001F52: leave; ret 0xC
 */
/* 0x19001E8E (thiscall, 3 arguments, ret 0xC, returns bool): starts a volume fade of the play id to volume over ms. The record
 * of the id is reused (its value stays where it was); otherwise the first free fade slot gets a new record whose value is the
 * id's current volume. Returns false when there is no timer interval, no record and no free slot. The step is
 * (volume - value) / (ms / timerInterval) in the listing's 80-bit arithmetic (FadeStoreRecord). */
bool SoundEngineCore::Fade(int32_t id, int32_t volume, int32_t ms)
{
    if (timerInterval == 0)
        return false;

    const int32_t total = streamSlotCount + sampleSlotCount;
    int32_t index = -1;
    bool existing = false;
    for (int32_t i = 0; i < total; ++i) {
        FadeRecord *rec = fades[i];
        if (rec && rec->id == id) {
            index = i;
            existing = true;
            break;
        }
    }
    if (!existing) {
        for (int32_t i = 0; i < total; ++i) {
            if (fades[i] == nullptr) {
                index = i;
                break;
            }
        }
    }
    if (index < 0)
        return false;

    double temp;
    FadeRecord *rec;
    if (existing) {
        rec = fades[index];
        FadeTempFromValue(temp, rec);
    } else {
        const int32_t oldVolume = GetVolume(id);
        FadeTempFromVolume(temp, oldVolume);
        rec = static_cast<FadeRecord *>(Alloc(sizeof(FadeRecord)));
        fades[index] = rec;
    }
    rec->id = id;
    FadeStoreRecord(rec, temp, volume, ms, timerInterval);
    return true;
}

/* 0x1900250E (thiscall, 2 arguments, ret 8, returns the play id or 0): the list's index is set to 0, then its current title is
 * played on a stream with volume, pan 0x40, no callbacks, and queueSlot = list. Returns 0 when there is no queue. */
uint32_t SoundEngineCore::PlayQueueEntry(int32_t list, int32_t volume)
{
    if (!queue)
        return 0;

    SoundPlaylist *entry = QueueAt(this, list);
    entry->SetIndex(0);
    const char *title = entry->GetCurrentTitle();
    return PlayStream(title, volume, 0x40, false, list);
}

/* 0x19002459 (thiscall, 1 argument, ret 4). Listing: FuncInfo 0x19005488, handler 0x19004AD6, one unwind action (state 0 -> -1,
 * 0x19004ACC): push [ebp+8]; operator delete, i.e. the new block is freed when a throw leaves the state-0 part.
 *   if queue != null: (*queue vtable[0])(queue, 3)     the vector deleting destructor frees the old array (count at block - 4)
 *   queueCount = count
 *   block = operator new(count * 0x30 + 4)           state 0 from here (the listing sets it after the store of block)
 *   if block: block[0] = count; 0x1900486A(block + 4, 0x30, count, 0x19002A1F, 0x19002A4B) (array construct, stdcall, ret 0x14)
 *   queue = block ? block + 4 : null                 (only when the construction did not throw)
 * Listing detail: the state stays 0 through the normal path (no state -1 store), so the action only runs on a throw. */
void SoundEngineCore::CreateQueue(int32_t count)
{
    if (queue != nullptr) {
        void *first = queue;
        void *const vtable = *static_cast<void *const *>(first);
        reinterpret_cast<void *(CC_THISCALL *)(void *, int32_t)>(*static_cast<void *const *>(vtable))(first, 3);
    }
    queueCount = count;
    uint8_t *block = nullptr;
    SoundPlaylist *created = nullptr;
    msvc6::UnwindGuard onThrow([&] { Free(block); });
    block = static_cast<uint8_t *>(Alloc(static_cast<size_t>(count) * 0x30 + 4));
    if (block != nullptr) {
        *reinterpret_cast<int32_t *>(block) = count;
        reinterpret_cast<void(CC_STDCALL *)(void *, uint32_t, int32_t, void *, void *)>(0x1900486A)(
            block + 4, 0x30, count, reinterpret_cast<void *>(0x19002A1F), reinterpret_cast<void *>(0x19002A4B));
        created = reinterpret_cast<SoundPlaylist *>(block + 4);
    }
    onThrow.Dismiss();
    queue = created;
}

/* 0x190029CB (thiscall, 2 arguments, ret 8; returns the result in eax). Listing: no frame, no try. The card entry is 20 bytes, its
 * name string at +4 (SoundCardInfo: deviceId at +0). src = soundCards + index * 20 + 4 (lea eax,[eax+eax*4]; [ecx+eax*4+4]).
 * Body: result.allocator = src.allocator (byte copy, mov al,[esi]; mov [edi],al); _Tidy(false) on result (0x19005030);
 * result.assign(src, 0, npos) (0x19005048, npos through the slot 0x1900504C). */
msvc6::MsvcString *SoundEngineCore::CopyCardName(msvc6::MsvcString *result, int32_t index)
{
    msvc6::MsvcString *src = reinterpret_cast<msvc6::MsvcString *>(reinterpret_cast<uint8_t *>(soundCards) + index * 20 + 4);
    result->allocator = src->allocator;
    Iat<void(CC_THISCALL *)(void *, bool)>(0x19005030)(result, false);
    Iat<void *(CC_THISCALL *)(void *, const void *, uint32_t, uint32_t)>(0x19005048)(
        result, src, 0, *static_cast<const uint32_t *>(*reinterpret_cast<void *const *>(0x1900504C)));
    return result;
}

/* 0x190020EF (thiscall, 3 arguments, ret 0xC, returns bool): adds a title to a queue entry (0x19002A9F, ported in SoundPlaylist.cpp). */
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
CC_THISCALL void S4R_SoundEngineCore_CreateQueue(SoundEngineCore *self, int32_t count) { self->CreateQueue(count); }
CC_THISCALL msvc6::MsvcString *S4R_SoundEngineCore_CopyCardName(SoundEngineCore *self, msvc6::MsvcString *result, int32_t index)
{
    return self->CopyCardName(result, index);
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

CC_THISCALL void S4R_SoundEngineCore_OnStreamFinished(SoundEngineCore *self, void *handle) { self->OnStreamFinished(handle); }
CC_THISCALL int32_t S4R_SoundEngineCore_StartQueued(SoundEngineCore *self, int32_t list, int32_t volume)
{
    return self->StartQueued(list, volume);
}
CC_THISCALL uint32_t S4R_SoundEngineCore_PlayQueueEntry(SoundEngineCore *self, int32_t list, int32_t volume)
{
    return self->PlayQueueEntry(list, volume);
}
CC_THISCALL bool S4R_SoundEngineCore_Fade(SoundEngineCore *self, int32_t id, int32_t volume, int32_t ms)
{
    return self->Fade(id, volume, ms);
}
CC_THISCALL void S4R_SoundEngineCore_UpdateFades(SoundEngineCore *self) { self->UpdateFades(); }

/* 0x19001611 (stdcall, 1 argument, ret 4): the stream end callback registered by PlayStream. With an engine object, it calls
 * OnStreamFinished (0x19002709) with the handle; without one it does nothing. */
CC_STDCALL void S4R_SoundEngineCore_StreamEndCallback(void *handle)
{
    SoundEngineCore *engine = SoundEngineCore::Current();
    if (engine)
        engine->OnStreamFinished(handle);
}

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
