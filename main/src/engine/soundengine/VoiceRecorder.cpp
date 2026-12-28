/*
 * VoiceRecorder.cpp - the microphone recorder of the voice chat (see VoiceRecorder.hpp), ported from the listings. The S4R_
 * functions at the bottom are the hook entry points (SoundEngineHooks.cpp). Functions that are not ported yet run at their
 * original addresses through the aliases below.
 */
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "SoundEngineImports.hpp"
#include "VoiceRecorder.hpp"

namespace engine::soundengine {
namespace {

/* MSVCRT memcpy, memset and abs, through their IAT cells (the DLL's thunks 0x190048F2, 0x190048F8, 0x190048FE jump there) */
constexpr uintptr_t kMemsetSlot = 0x19005058;
constexpr uintptr_t kMemcpySlot = 0x1900505C;
constexpr uintptr_t kAbsSlot = 0x19005060;
/* KERNEL32 Sleep, Miles AIL_set_input_state and AIL_close_input */
constexpr uintptr_t kSleepSlot = 0x19005028;
constexpr uintptr_t kSetInputStateSlot = 0x19005180;
constexpr uintptr_t kCloseInputSlot = 0x190050D0;

using MemcpyFunction = void *(CC_CDECL *)(void *, const void *, size_t);
using MemsetFunction = void *(CC_CDECL *)(void *, int32_t, size_t);
using AbsFunction = int32_t(CC_CDECL *)(int32_t);
using SleepFunction = void(CC_STDCALL *)(uint32_t);
using SetInputStateFunction = void(CC_STDCALL *)(void *, int32_t);
using CloseInputFunction = void(CC_STDCALL *)(void *);
/* the codec stream functions of the recorder's +0x58 (close) and +0x5C (process) */
using CodecCloseFunction = void(CC_STDCALL *)(void *);
using CodecProcessFunction = int32_t(CC_STDCALL *)(void *, uint8_t *, int32_t);

/* the RIB (mss32.dll) provider functions of the codec setup, and the strings they look up in the DLL's data */
constexpr uintptr_t kRibFindFileProviderSlot = 0x190050F8;
constexpr uintptr_t kRibRequestInterfaceSlot = 0x190050FC;
constexpr uintptr_t kAsiCodecName = 0x19007180;
constexpr uintptr_t kOutputFileTypesName = 0x190071EC;
constexpr uintptr_t kAsiStreamName = 0x19007174;
constexpr uintptr_t kAsiStreamOpenName = 0x1900714C;
constexpr uintptr_t kAsiStreamCloseName = 0x19007128;
constexpr uintptr_t kAsiStreamProcessName = 0x19007114;
constexpr uintptr_t kProviderQueryAttributeName = 0x190071D0;
constexpr uintptr_t kMaximumFrameSizeName = 0x190071BC;
using RibFindFileProviderFunction = void *(CC_STDCALL *)(const char *, const char *, int32_t);
using RibRequestInterfaceFunction = int32_t(CC_STDCALL *)(void *, const char *, int32_t, VoiceRecorder::RibInterfaceEntry *);
using CodecMaximumFrameSizeFunction = int32_t(CC_STDCALL *)(int32_t);
using CodecOpenStreamFunction = void *(CC_STDCALL *)(VoiceRecorder *, void *, int32_t);

/* Miles (mss32.dll) digital input and handle functions, stdcall */
constexpr uintptr_t kOpenInputSlot = 0x19005104;
constexpr uintptr_t kDigitalHandleReleaseSlot = 0x190050E4;
constexpr uintptr_t kDigitalHandleReacquireSlot = 0x190050E8;
constexpr uintptr_t kSizeProcessedSlot = 0x190050EC;
constexpr uintptr_t kProcessDigitalAudioSlot = 0x19005100;
using OpenDigitalInputFunction = void *(CC_STDCALL *)(void *);
using DigitalHandleFunction = void(CC_STDCALL *)(void *);
using SetInputStateResultFunction = int32_t(CC_STDCALL *)(void *, int32_t);
using SizeProcessedFunction = int32_t(CC_STDCALL *)(int32_t, int32_t, int32_t, VoiceRecorder::DigitalAudioBuffer *);
using ProcessDigitalAudioFunction = int32_t(CC_STDCALL *)(void *, int32_t, int32_t, int32_t, int32_t, VoiceRecorder::DigitalAudioBuffer *);

} // namespace

CC_STDCALL void S4R_VoiceRecorder_InputTrampoline(uint8_t *buffer, int32_t sizeBytes, VoiceRecorder *recorder);
CC_STDCALL int32_t S4R_VoiceRecorder_ReadBlocksWrapper(VoiceRecorder *self, uint8_t *destination, int32_t count, int32_t unused);

/* 0x190034E1 (thiscall, no argument, ret 0; returns this): the constructor. */
VoiceRecorder *VoiceRecorder::Construct()
{
    readBlock = -1;
    vtable = reinterpret_cast<void *>(kVTable);
    keepInputOpen = 1;
    inputActive = 0;
    captureEnabled = 0;
    largeChunk = 0;
    blockCount = 0;
    blockBytes = 0;
    blocks = nullptr;
    writeBlock = 0;
    readOffset = 0;
    processOffset = 0;
    inputSampleRate = 0;
    codecProvider = nullptr;
    inputHandle = nullptr;
    codecStream = nullptr;
    levelSum = 0;
    levelSamplesLeft = 0;
    return this;
}

/* 0x1900353D (thiscall, no argument, ret 0): the destructor body. */
void VoiceRecorder::Destruct()
{
    vtable = reinterpret_cast<void *>(kVTable);
    CloseInput();
    if (blocks == nullptr)
        return;
    for (int32_t index = 0; index < blockCount; ++index)
    {
        if (blocks[index] != nullptr)
        {
            FreeBlock(blocks[index]);
            blocks[index] = nullptr;
        }
    }
    FreeBlock(blocks);
    blocks = nullptr;
}

/* 0x19003521 (thiscall, one argument, ret 4; returns this): the deleting destructor. */
VoiceRecorder *VoiceRecorder::DeletingDestruct(uint8_t flags)
{
    Destruct();
    if ((flags & 1) != 0)
        FreeBlock(this);
    return this;
}

/* 0x19003587 (thiscall, no argument, ret 0): the codec stream is closed, then the input is set to state 0 and closed. */
void VoiceRecorder::CloseInput()
{
    inputActive = 0;
    if (codecStream != nullptr)
    {
        reinterpret_cast<CodecCloseFunction>(codecClose)(codecStream);
        codecStream = nullptr;
    }
    if (inputHandle != nullptr)
    {
        ImportAt<SetInputStateFunction>(kSetInputStateSlot)(inputHandle, 0);
        ImportAt<CloseInputFunction>(kCloseInputSlot)(inputHandle);
        inputHandle = nullptr;
    }
}

/* 0x19003C03 (thiscall, one argument, ret 4): stores the flag at +0x63. */
void VoiceRecorder::SetCaptureEnabled(bool enabled)
{
    captureEnabled = enabled ? 1 : 0;
}

/* 0x190035BC (thiscall, four arguments, ret 0x10; returns al): the block count, the codec setup, the block size and the blocks,
 * then the input is opened with the chunk size. */
bool VoiceRecorder::Init(int32_t newBlockCount, int32_t codecArgument, int32_t sampleRate, void *newDigitalDriver)
{
    blockCount = newBlockCount;
    readBlock = -1;
    writeBlock = 0;
    digitalDriver = newDigitalDriver;
    if (!SetUpCodec(codecArgument))
        return false;
    blockBytes = framesPerBlock << 2;
    blocks = reinterpret_cast<uint8_t **>(AllocateBlock(static_cast<size_t>(blockCount) << 2));
    for (int32_t index = 0; index < blockCount; ++index)
        blocks[index] = static_cast<uint8_t *>(AllocateBlock(static_cast<size_t>(blockBytes)));
    return OpenInput(sampleRate);
}

/* 0x19003644 (thiscall, two arguments: buffer, size; ret 8): the capture callback body. The level of the chunk is the mean of
 * the absolute samples while capture is on; the chunk is then copied into the write block (zeros when the input was closed
 * here), and the write index advances. */
void VoiceRecorder::OnInputBuffer(uint8_t *buffer, int32_t sizeBytes)
{
    const bool closedHere = inputActive == 0;
    if (closedHere)
        ImportAt<SetInputStateFunction>(kSetInputStateSlot)(inputHandle, 0);

    if (captureEnabled != 0)
    {
        int32_t meanLevel = 0;
        if (!closedHere)
        {
            /* the number of 16-bit samples, rounded toward zero as the cdq/sar pair of the listing does */
            const int32_t sampleCount = (sizeBytes - (sizeBytes >> 31)) >> 1;
            const int16_t *samples = reinterpret_cast<const int16_t *>(buffer);
            int32_t sum = 0;
            const AbsFunction absolute = ImportAt<AbsFunction>(kAbsSlot);
            for (int32_t index = 0; index < sampleCount; ++index)
                sum += absolute(samples[index]);
            meanLevel = sum / sizeBytes;
            if (levelSamplesLeft != 0)
            {
                levelSum += meanLevel;
                --levelSamplesLeft;
            }
        }
        if (meanLevel < levelSum && readOffset == 0)
            return;
    }

    if (largeChunk != 0 && !closedHere)
    {
        ProcessLargeChunk(buffer, sizeBytes);
        return;
    }

    uint8_t *block = blocks[writeBlock];
    if (sizeBytes < blockBytes)
        ImportAt<MemsetFunction>(kMemsetSlot)(block, 0, static_cast<size_t>(blockBytes));
    if (closedHere)
        ImportAt<MemsetFunction>(kMemsetSlot)(block, 0, static_cast<size_t>(sizeBytes));
    else
        ImportAt<MemcpyFunction>(kMemcpySlot)(block, buffer, static_cast<size_t>(sizeBytes));

    writeBlock = (writeBlock == blockCount - 1) ? 0 : writeBlock + 1;
    if (readBlock == -1)
    {
        readBlock = 0;
        readOffset = 0;
    }
}

/* 0x190038BE (thiscall, two arguments: buffer, size; ret 8): the codec stream receives the bytes while a block is ready;
 * returns the codec's count, or 0 when the read and write blocks are equal or there is no read block. */
int32_t VoiceRecorder::WriteToCodec(uint8_t *buffer, int32_t size)
{
    if (readBlock == writeBlock || readBlock == -1)
        return 0;
    return reinterpret_cast<CodecProcessFunction>(codecProcess)(codecStream, buffer, size);
}

/* 0x19003839 (thiscall, three arguments: destination, count, unused; ret 0xC; returns the bytes read). Copies from the read block;
 * when the ring is empty, an inactive input gives zeros for the count and an active one gives nothing. */
int32_t VoiceRecorder::ReadBlocks(uint8_t *destination, int32_t count)
{
    if (readBlock == writeBlock || readBlock == -1)
    {
        if (inputActive != 0)
            return 0;
        ImportAt<MemsetFunction>(kMemsetSlot)(destination, 0, static_cast<size_t>(count));
        return count;
    }
    int32_t bytes = blockBytes - readOffset;
    if (count < bytes)
        bytes = count;
    ImportAt<MemcpyFunction>(kMemcpySlot)(destination, blocks[readBlock] + readOffset, static_cast<size_t>(bytes));
    readOffset += bytes;
    if (readOffset == blockBytes)
    {
        readBlock = (readBlock == blockCount - 1) ? 0 : readBlock + 1;
        readOffset = 0;
    }
    return bytes;
}

/* 0x19003BDF (thiscall, no argument, ret 0): the input callback counts 40 level samples; this waits for them (Sleep 5 ms between
 * the checks) and averages the level sum over them. */
void VoiceRecorder::WaitForLevelSamples()
{
    levelSamplesLeft = 40;
    do
    {
        ImportAt<SleepFunction>(kSleepSlot)(5);
    } while (levelSamplesLeft != 0);
    levelSum /= 40;
}

/* 0x19003990 (thiscall, one argument: the wanted state, ret 4). With keepInputOpen the handle stays open and only the Miles
 * input state changes; without it, the input is opened for state 1 and closed for state 0 (the driver is released and
 * reacquired around that). */
void VoiceRecorder::SetInputState(bool wanted)
{
    const uint8_t state = wanted ? 1 : 0;
    if (inputActive == state)
        return;
    const SetInputStateResultFunction setInputState = ImportAt<SetInputStateResultFunction>(kSetInputStateSlot);
    const OpenDigitalInputFunction openInput = ImportAt<OpenDigitalInputFunction>(kOpenInputSlot);
    const CloseInputFunction closeInput = ImportAt<CloseInputFunction>(kCloseInputSlot);
    if (keepInputOpen == 0)
    {
        if (state != 0)
        {
            inputActive = 1;
            ImportAt<DigitalHandleFunction>(kDigitalHandleReleaseSlot)(digitalDriver);
            inputHandle = openInput(&input);
            setInputState(inputHandle, 1);
        }
        else if (inputHandle != nullptr)
        {
            inputActive = 0;
            setInputState(inputHandle, 0);
            closeInput(inputHandle);
            inputHandle = nullptr;
            ImportAt<DigitalHandleFunction>(kDigitalHandleReacquireSlot)(digitalDriver);
        }
        return;
    }
    if (inputHandle == nullptr)
        return;
    if (state == 0)
    {
        inputActive = 0;
        return;
    }
    if (setInputState(inputHandle, 1) == 0)
    {
        closeInput(inputHandle);
        inputHandle = openInput(&input);
        setInputState(inputHandle, 1);
    }
    inputActive = 1;
}

/* 0x19003A47 (thiscall, one argument: the chunk size, ret 4; returns bool). Opens the Miles input with the default chunk size
 * 0x1F40; when that fails, it opens with the chunk size and the processed size (SizeProcessed), and a last try closes the
 * input again after the default size (keepInputOpen is cleared). The input description is filled in before each open. */
bool VoiceRecorder::OpenInput(int32_t sampleRate)
{
    constexpr int32_t kDefaultSampleRate = 0x1F40;
    const OpenDigitalInputFunction openInput = ImportAt<OpenDigitalInputFunction>(kOpenInputSlot);
    const CloseInputFunction closeInput = ImportAt<CloseInputFunction>(kCloseInputSlot);
    const DigitalHandleFunction releaseDriver = ImportAt<DigitalHandleFunction>(kDigitalHandleReleaseSlot);
    const DigitalHandleFunction reacquireDriver = ImportAt<DigitalHandleFunction>(kDigitalHandleReacquireSlot);

    input.status = -1;
    input.channels = 1;
    input.callback = reinterpret_cast<void *>(&S4R_VoiceRecorder_InputTrampoline);
    input.bytesPerBlock = blockBytes;
    input.context = this;
    input.sampleRate = kDefaultSampleRate;
    inputHandle = openInput(&input);
    if (inputHandle != nullptr)
    {
        inputSampleRate = kDefaultSampleRate;
        return true;
    }

    input.sampleRate = sampleRate;
    input.bytesPerBlock = SizeProcessed(sampleRate);
    inputHandle = openInput(&input);
    if (inputHandle != nullptr)
    {
        if (sampleRate > kDefaultSampleRate)
            largeChunk = 1;
        inputSampleRate = sampleRate;
        return true;
    }

    keepInputOpen = 0;
    releaseDriver(digitalDriver);
    input.bytesPerBlock = blockBytes;
    input.sampleRate = kDefaultSampleRate;
    inputHandle = openInput(&input);
    if (inputHandle != nullptr)
    {
        inputSampleRate = kDefaultSampleRate;
        closeInput(inputHandle);
        inputHandle = nullptr;
        reacquireDriver(digitalDriver);
        return true;
    }

    input.sampleRate = sampleRate;
    input.bytesPerBlock = SizeProcessed(sampleRate);
    inputHandle = openInput(&input);
    if (inputHandle != nullptr)
    {
        inputSampleRate = sampleRate;
        if (sampleRate > kDefaultSampleRate)
            largeChunk = 0;
        closeInput(inputHandle);
        inputHandle = nullptr;
        reacquireDriver(digitalDriver);
        return true;
    }
    reacquireDriver(digitalDriver);
    return false;
}

/* 0x19003B31 (thiscall, one argument: the chunk size, ret 4; returns the size left unprocessed). Asks Miles for the processed size
 * of a block (the first call), then processes one block into a temporary buffer; the result is the first size minus the bytes that
 * Miles reports as processed. Both temporary buffers are freed again. */
int32_t VoiceRecorder::SizeProcessed(int32_t sampleRate)
{
    constexpr int32_t kDefaultSampleRate = 0x1F40;
    const SizeProcessedFunction sizeProcessed = ImportAt<SizeProcessedFunction>(kSizeProcessedSlot);
    const ProcessDigitalAudioFunction processAudio = ImportAt<ProcessDigitalAudioFunction>(kProcessDigitalAudioSlot);

    DigitalAudioBuffer audioBuffer{};
    audioBuffer.reserved = 1;
    audioBuffer.source = blocks[0];
    audioBuffer.byteCount = blockBytes;
    audioBuffer.sampleRate = kDefaultSampleRate;
    audioBuffer.formatTag = 0x10;
    audioBuffer.flags = 1;
    audioBuffer.copyOfSource = blocks[0];
    const int32_t sizeNeeded = sizeProcessed(sampleRate, 1, 1, &audioBuffer);

    uint8_t *sizeBuffer = static_cast<uint8_t *>(AllocateBlock(static_cast<size_t>(sizeNeeded)));
    uint8_t *blockCopy = static_cast<uint8_t *>(AllocateBlock(static_cast<size_t>(blockBytes)));
    audioBuffer.source = sizeBuffer;
    audioBuffer.byteCount = sizeNeeded;
    audioBuffer.sampleRate = sampleRate;
    audioBuffer.copyOfSource = sizeBuffer;
    processAudio(blockCopy, blockBytes, kDefaultSampleRate, 1, 1, &audioBuffer);

    const int32_t remaining = sizeNeeded - audioBuffer.byteCount;
    FreeBlock(sizeBuffer);
    FreeBlock(blockCopy);
    return remaining;
}

/* 0x190038E4 (thiscall, two arguments: buffer, size; ret 8; returns bool). Fills the write blocks from the chunk with
 * AIL_process_digital_audio, block after block (processOffset counts the filled bytes of the write block). The record handed
 * to Miles is the DigitalAudioBuffer; its byteCount is the size left after each call. */
bool VoiceRecorder::ProcessLargeChunk(uint8_t *buffer, int32_t sizeBytes)
{
    constexpr int32_t kDefaultSampleRate = 0x1F40;
    const ProcessDigitalAudioFunction processAudio = ImportAt<ProcessDigitalAudioFunction>(kProcessDigitalAudioSlot);

    DigitalAudioBuffer audioBuffer{};
    audioBuffer.reserved = 1;
    audioBuffer.source = buffer;
    audioBuffer.byteCount = sizeBytes;
    audioBuffer.sampleRate = inputSampleRate;
    audioBuffer.formatTag = 0x10;
    audioBuffer.flags = 1;
    audioBuffer.copyOfSource = buffer;

    uint8_t *destination = blocks[writeBlock] + processOffset;
    while (audioBuffer.byteCount != 0) /* the original loops on an unsigned count (ja) */
    {
        const int32_t processed = processAudio(destination, blockBytes - processOffset, kDefaultSampleRate, 1, 1, &audioBuffer);
        if (processed == 0)
            return false;
        if (processOffset + processed == blockBytes)
        {
            processOffset = 0;
            writeBlock = (writeBlock == blockCount - 1) ? 0 : writeBlock + 1;
            if (readBlock == -1)
            {
                readBlock = 0;
                readOffset = 0;
            }
            destination = blocks[writeBlock];
        }
        else
        {
            processOffset += processed;
            destination += processed;
        }
    }
    return true;
}

/* 0x1900373D (thiscall, one argument: the file argument; ret 4; returns bool). The provider "ASI codec" is found for the
 * output file types; its stream functions (open, close, process) are requested into codecOpen, codecClose and codecProcess;
 * the codec's maximum frame size (queried with the file argument) gives framesPerBlock; the stream is opened with the
 * ReadBlocks wrapper as its callback. Returns true when the stream opened. */
bool VoiceRecorder::SetUpCodec(int32_t fileArgument)
{
    codecProvider = ImportAt<RibFindFileProviderFunction>(kRibFindFileProviderSlot)(
        reinterpret_cast<const char *>(kAsiCodecName), reinterpret_cast<const char *>(kOutputFileTypesName), fileArgument);
    if (codecProvider == nullptr)
        return false;

    RibInterfaceEntry streamEntries[3] = {
        {0, reinterpret_cast<const char *>(kAsiStreamOpenName), &codecOpen, 0},
        {0, reinterpret_cast<const char *>(kAsiStreamCloseName), &codecClose, 0},
        {0, reinterpret_cast<const char *>(kAsiStreamProcessName), &codecProcess, 0},
    };
    if (ImportAt<RibRequestInterfaceFunction>(kRibRequestInterfaceSlot)(
            codecProvider, reinterpret_cast<const char *>(kAsiStreamName), 3, streamEntries) != 0)
        return false;

    void *queryFunction = nullptr;
    RibInterfaceEntry queryEntries[2] = {
        {0, reinterpret_cast<const char *>(kProviderQueryAttributeName), &queryFunction, 0},
        {1, reinterpret_cast<const char *>(kMaximumFrameSizeName), &fileArgument, 0},
    };
    if (ImportAt<RibRequestInterfaceFunction>(kRibRequestInterfaceSlot)(
            codecProvider, reinterpret_cast<const char *>(kAsiCodecName), 2, queryEntries) != 0)
        return false;

    framesPerBlock = reinterpret_cast<CodecMaximumFrameSizeFunction>(queryFunction)(fileArgument);
    codecStream = reinterpret_cast<CodecOpenStreamFunction>(codecOpen)(this, reinterpret_cast<void *>(&S4R_VoiceRecorder_ReadBlocksWrapper), 0);
    return codecStream != nullptr;
}

/* 0x19003630 (stdcall, three arguments: buffer, size, context; ret 0xC): the trampoline that Miles calls for each chunk; the context
 * is the recorder, and the body is OnInputBuffer (0x19003644). */
CC_STDCALL void S4R_VoiceRecorder_InputTrampoline(uint8_t *buffer, int32_t sizeBytes, VoiceRecorder *recorder)
{
    recorder->OnInputBuffer(buffer, sizeBytes);
}

/* The hook entry points (the original calling conventions and ret sizes). */
CC_THISCALL VoiceRecorder *S4R_VoiceRecorder_Construct(VoiceRecorder *self) { return self->Construct(); }
CC_THISCALL void S4R_VoiceRecorder_Destruct(VoiceRecorder *self) { self->Destruct(); }
CC_THISCALL VoiceRecorder *S4R_VoiceRecorder_DeletingDestruct(VoiceRecorder *self, uint8_t flags)
{
    return self->DeletingDestruct(flags);
}
CC_THISCALL void S4R_VoiceRecorder_CloseInput(VoiceRecorder *self) { self->CloseInput(); }
CC_THISCALL void S4R_VoiceRecorder_SetCaptureEnabled(VoiceRecorder *self, bool enabled) { self->SetCaptureEnabled(enabled); }
CC_THISCALL bool S4R_VoiceRecorder_Init(VoiceRecorder *self, int32_t blockCount, int32_t codecArgument, int32_t sampleRate,
                                        void *digitalDriver)
{
    return self->Init(blockCount, codecArgument, sampleRate, digitalDriver);
}
CC_THISCALL void S4R_VoiceRecorder_OnInputBuffer(VoiceRecorder *self, uint8_t *buffer, int32_t sizeBytes)
{
    self->OnInputBuffer(buffer, sizeBytes);
}
CC_THISCALL int32_t S4R_VoiceRecorder_WriteToCodec(VoiceRecorder *self, uint8_t *buffer, int32_t size)
{
    return self->WriteToCodec(buffer, size);
}
CC_THISCALL int32_t S4R_VoiceRecorder_ReadBlocks(VoiceRecorder *self, uint8_t *destination, int32_t count, int32_t unused)
{
    (void)unused;
    return self->ReadBlocks(destination, count);
}
CC_THISCALL void S4R_VoiceRecorder_WaitForLevelSamples(VoiceRecorder *self) { self->WaitForLevelSamples(); }
CC_THISCALL void S4R_VoiceRecorder_SetInputState(VoiceRecorder *self, bool wanted) { self->SetInputState(wanted); }
CC_THISCALL bool S4R_VoiceRecorder_OpenInput(VoiceRecorder *self, int32_t sampleRate) { return self->OpenInput(sampleRate); }
CC_THISCALL int32_t S4R_VoiceRecorder_SizeProcessed(VoiceRecorder *self, int32_t sampleRate)
{
    return self->SizeProcessed(sampleRate);
}
CC_THISCALL bool S4R_VoiceRecorder_ProcessLargeChunk(VoiceRecorder *self, uint8_t *buffer, int32_t sizeBytes)
{
    return self->ProcessLargeChunk(buffer, sizeBytes);
}
CC_THISCALL bool S4R_VoiceRecorder_SetUpCodec(VoiceRecorder *self, int32_t fileArgument) { return self->SetUpCodec(fileArgument); }

/* 0x19003821 (stdcall, four arguments: recorder, destination, count, unused; ret 0x10; returns the bytes read): the wrapper of
 * ReadBlocks (0x19003839), which it calls with the recorder as this. */
CC_STDCALL int32_t S4R_VoiceRecorder_ReadBlocksWrapper(VoiceRecorder *self, uint8_t *destination, int32_t count, int32_t unused)
{
    (void)unused;
    return self->ReadBlocks(destination, count);
}

} // namespace engine::soundengine
