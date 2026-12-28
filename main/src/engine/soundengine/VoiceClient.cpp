/*
 * VoiceClient.cpp - one voice slot of the voice chat (see VoiceClient.hpp), ported from the listings. The S4R_ functions at the
 * bottom are the hook entry points (SoundEngineHooks.cpp).
 */
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "SoundEngineImports.hpp"
#include "VoiceClient.hpp"

namespace engine::soundengine {
namespace {

/* MSVCRT memcpy and memset through their IAT cells, and the Miles sample functions (stdcall) */
constexpr uintptr_t kMemsetSlot = 0x19005058;
constexpr uintptr_t kMemcpySlot = 0x1900505C;
constexpr uintptr_t kSampleBufferReadySlot = 0x19005188;
constexpr uintptr_t kLoadSampleBufferSlot = 0x19005184;
constexpr uintptr_t kSetSampleVolumeSlot = 0x19005140;
constexpr uintptr_t kReleaseSampleHandleSlot = 0x190050D4;
constexpr uintptr_t kAllocateSampleHandleSlot = 0x19005170;
constexpr uintptr_t kInitSampleSlot = 0x19005138;
constexpr uintptr_t kSetPlaybackRateSlot = 0x19005128;
constexpr uintptr_t kSetSampleTypeSlot = 0x190050DC;
constexpr uintptr_t kMinimumSampleBufferSizeSlot = 0x190050E0;
/* the playback rate of the voice chat (0x1F40 = 8000 Hz) and the playback stream setup (0x19003062, not ported; thiscall) */
constexpr int32_t kPlaybackRate = 0x1F40;
constexpr uintptr_t kStreamSetupAddress = 0x19003062;

using MemcpyFunction = void *(CC_CDECL *)(void *, const void *, size_t);
using MemsetFunction = void *(CC_CDECL *)(void *, int32_t, size_t);
using SampleBufferReadyFunction = int32_t(CC_STDCALL *)(void *);
using LoadSampleBufferFunction = void(CC_STDCALL *)(void *, int32_t, void *, int32_t);
using SetSampleVolumeFunction = void(CC_STDCALL *)(void *, int32_t);
using ReleaseSampleHandleFunction = void(CC_STDCALL *)(void *);
/* the callbacks stored in the object: the pump callback returns the count, the release callback takes the context */
using PumpCallbackFunction = int32_t(CC_STDCALL *)(void *, uint8_t *, int32_t);
using ReleaseCallbackFunction = void(CC_STDCALL *)(void *);

} // namespace

/* 0x19002F22 (thiscall, no argument, ret 0; returns this): the constructor. */
VoiceClient *VoiceClient::Construct()
{
    writeIndex = -1;
    sampleIndex = -1;
    vtable = reinterpret_cast<void *>(kVTable);
    receiveIndex = 0;
    fillBytes = 0;
    blockBytes = 0;
    blockCount = 2;
    blockReady = nullptr;
    pumpIndex = 0;
    pumpReady = nullptr;
    ringCount = 3;
    pumpRing = nullptr;
    sampleBuffers[0] = nullptr;
    sampleBuffers[1] = nullptr;
    blockPointers = nullptr;
    sampleHandle = nullptr;
    pumpOffset = 0;
    callbackContext = nullptr;
    return this;
}

/* 0x19002F86 (thiscall, no argument, ret 0): the destructor body. */
void VoiceClient::Destruct()
{
    vtable = reinterpret_cast<void *>(kVTable);
    ReleaseContext();
    if (pumpRing != nullptr)
    {
        for (int32_t index = 0; index < ringCount; ++index)
        {
            if (pumpRing[index] != nullptr)
            {
                FreeBlock(pumpRing[index]);
                pumpRing[index] = nullptr;
            }
        }
        FreeBlock(pumpRing);
        pumpRing = nullptr;
    }
    if (pumpReady != nullptr)
    {
        FreeBlock(pumpReady);
        pumpReady = nullptr;
    }
    if (blockPointers != nullptr)
    {
        for (int32_t index = 0; index < blockCount; ++index)
        {
            if (blockPointers[index] != nullptr)
            {
                FreeBlock(blockPointers[index]);
                blockPointers[index] = nullptr;
            }
        }
        FreeBlock(blockPointers);
        blockPointers = nullptr;
    }
    if (blockReady != nullptr)
    {
        FreeBlock(blockReady);
        blockReady = nullptr;
    }
    ReleaseContext();
    if (sampleHandle != nullptr)
    {
        ImportAt<ReleaseSampleHandleFunction>(kReleaseSampleHandleSlot)(sampleHandle);
        sampleHandle = nullptr;
    }
    for (int32_t index = 0; index < 2; ++index)
    {
        if (sampleBuffers[index] != nullptr)
        {
            FreeBlock(sampleBuffers[index]);
            sampleBuffers[index] = nullptr;
        }
    }
}

/* 0x19002F6A (thiscall, one argument, ret 4; returns this): the scalar deleting destructor. */
VoiceClient *VoiceClient::DeletingDestruct(uint8_t flags)
{
    Destruct();
    if ((flags & 1) != 0)
        FreeBlock(this);
    return this;
}

/* 0x19003229 (thiscall, no argument, ret 0): the release callback gets the context once; the context is then cleared. */
void VoiceClient::ReleaseContext()
{
    if (callbackContext != nullptr)
    {
        reinterpret_cast<ReleaseCallbackFunction>(releaseCallback)(callbackContext);
        callbackContext = nullptr;
    }
}

/* 0x1900323D (thiscall, one argument, ret 4; returns bool): the chunk goes into the receive block when that block is free; the
 * block is then marked, the write index starts at 0 when it was -1, and the receive index advances. */
bool VoiceClient::Receive(uint8_t *chunk)
{
    if (blockReady[receiveIndex] != 0)
        return true;
    ImportAt<MemcpyFunction>(kMemcpySlot)(blockPointers[receiveIndex], chunk, static_cast<size_t>(blockBytes));
    blockReady[receiveIndex] = 1;
    if (writeIndex == -1)
        writeIndex = 0;
    receiveIndex = (receiveIndex == blockCount - 1) ? 0 : receiveIndex + 1;
    return true;
}

/* 0x19003290 (thiscall, no argument, ret 0): while the write block holds data, the rest of the current pump block goes to the
 * pump callback; a full pump block is marked ready for FeedSample and the pump index advances. */
void VoiceClient::PumpPending()
{
    if (pumpReady[pumpIndex] != 0)
        return;
    if (writeIndex == -1)
        return;
    if (blockReady[writeIndex] == 0)
        return;

    const int32_t remaining = sampleBufferBytes - pumpOffset;
    const int32_t sent = reinterpret_cast<PumpCallbackFunction>(pumpCallback)(
        callbackContext, pumpRing[pumpIndex] + pumpOffset, remaining);
    pumpOffset += sent;
    if (pumpOffset != sampleBufferBytes)
        return;

    pumpReady[pumpIndex] = 1;
    pumpOffset = 0;
    if (sampleIndex < 0)
        sampleIndex = 0;
    pumpIndex = (pumpIndex == ringCount - 1) ? 0 : pumpIndex + 1;
}

/* 0x19003311 (thiscall, no argument, ret 0): the next Miles sample buffer gets the pump block (or silence when that block is not
 * ready), and AIL_load_sample_buffer is called for it. */
void VoiceClient::FeedSample()
{
    if (sampleIndex < 0)
        return;
    const int32_t bufferIndex = ImportAt<SampleBufferReadyFunction>(kSampleBufferReadySlot)(sampleHandle);
    if (bufferIndex == -1)
        return;

    if (pumpReady[sampleIndex] == 0)
    {
        ImportAt<MemsetFunction>(kMemsetSlot)(sampleBuffers[bufferIndex], 0, static_cast<size_t>(sampleBufferBytes));
    }
    else
    {
        ImportAt<MemcpyFunction>(kMemcpySlot)(sampleBuffers[bufferIndex], pumpRing[sampleIndex],
                                              static_cast<size_t>(sampleBufferBytes));
        pumpReady[sampleIndex] = 0;
        sampleIndex = (sampleIndex == ringCount - 1) ? 0 : sampleIndex + 1;
    }
    ImportAt<LoadSampleBufferFunction>(kLoadSampleBufferSlot)(sampleHandle, bufferIndex, sampleBuffers[bufferIndex],
                                                              sampleBufferBytes);
}

/* 0x19003300 (thiscall, no argument, ret 0): the pending data is sent, then a sample buffer is fed. */
void VoiceClient::Pump()
{
    PumpPending();
    FeedSample();
}

/* 0x19003445 (thiscall, three arguments: source, length, flag; ret 0xC; returns the bytes written): the write block takes as much
 * of the source as fits; a full block is released (blockReady cleared) and the write index advances. The rest goes to the same
 * function recursively. Returns 0 when the write block is not marked. */
int32_t VoiceClient::Write(uint8_t *source, int32_t length, int32_t flag)
{
    if (blockReady[writeIndex] == 0)
        return 0;

    int32_t take = blockBytes - fillBytes;
    if (length < take)
        take = length;
    ImportAt<MemcpyFunction>(kMemcpySlot)(source, blockPointers[writeIndex] + fillBytes, static_cast<size_t>(take));
    fillBytes += take;
    if (fillBytes == blockBytes)
    {
        fillBytes = 0;
        blockReady[writeIndex] = 0;
        writeIndex = (writeIndex == blockCount - 1) ? 0 : writeIndex + 1;
    }

    length -= take;
    if (length != 0)
        take += Write(source + take, length, flag);
    return take;
}

/* 0x190034D1 (thiscall, one argument, ret 4): AIL_set_sample_volume on the sample handle. */
void VoiceClient::SetVolume(int32_t volume)
{
    ImportAt<SetSampleVolumeFunction>(kSetSampleVolumeSlot)(sampleHandle, volume);
}

/* 0x1900338E (thiscall, four arguments; ret 0x10; returns bool): the listing's order of the Miles calls and the allocations is kept.
 * The stream setup's result is not used (the listing returns true after it). */
bool VoiceClient::Open(int32_t setupArgument, void *newDigitalDriver, int32_t newBlockBytes, int32_t fileArgument)
{
    fillBytes = 0;
    pumpIndex = 0;
    sampleIndex = -1;
    writeIndex = -1;
    receiveIndex = 0;
    blockBytes = newBlockBytes;
    sampleHandle = ImportAt<void *(CC_STDCALL *)(void *)>(kAllocateSampleHandleSlot)(newDigitalDriver);
    if (sampleHandle == nullptr)
        return false;
    ImportAt<void(CC_STDCALL *)(void *)>(kInitSampleSlot)(sampleHandle);
    ImportAt<void(CC_STDCALL *)(void *, int32_t)>(kSetPlaybackRateSlot)(sampleHandle, kPlaybackRate);
    ImportAt<void(CC_STDCALL *)(void *, int32_t, int32_t)>(kSetSampleTypeSlot)(sampleHandle, 1, 0);
    ImportAt<SetSampleVolumeFunction>(kSetSampleVolumeSlot)(sampleHandle, 100);
    const int32_t minimumBytes =
        ImportAt<int32_t(CC_STDCALL *)(void *, int32_t, int32_t)>(kMinimumSampleBufferSizeSlot)(newDigitalDriver, kPlaybackRate, 1);
    sampleBufferBytes = minimumBytes << 1;
    sampleBuffers[0] = static_cast<uint8_t *>(AllocateBlock(static_cast<size_t>(sampleBufferBytes)));
    sampleBuffers[1] = static_cast<uint8_t *>(AllocateBlock(static_cast<size_t>(sampleBufferBytes)));
    reinterpret_cast<bool(CC_THISCALL *)(VoiceClient *, int32_t, int32_t)>(kStreamSetupAddress)(this, setupArgument, fileArgument);
    return true;
}

/* The hook entry points (the original calling conventions and ret sizes). 0x1900342D is the stdcall wrapper of Write. */
CC_THISCALL VoiceClient *S4R_VoiceClient_Construct(VoiceClient *self) { return self->Construct(); }
CC_THISCALL void S4R_VoiceClient_Destruct(VoiceClient *self) { self->Destruct(); }
CC_THISCALL VoiceClient *S4R_VoiceClient_DeletingDestruct(VoiceClient *self, uint8_t flags)
{
    return self->DeletingDestruct(flags);
}
CC_THISCALL void S4R_VoiceClient_ReleaseContext(VoiceClient *self) { self->ReleaseContext(); }
CC_THISCALL bool S4R_VoiceClient_Receive(VoiceClient *self, uint8_t *chunk) { return self->Receive(chunk); }
CC_THISCALL void S4R_VoiceClient_PumpPending(VoiceClient *self) { self->PumpPending(); }
CC_THISCALL void S4R_VoiceClient_FeedSample(VoiceClient *self) { self->FeedSample(); }
CC_THISCALL void S4R_VoiceClient_Pump(VoiceClient *self) { self->Pump(); }
CC_THISCALL int32_t S4R_VoiceClient_Write(VoiceClient *self, uint8_t *source, int32_t length, int32_t flag)
{
    return self->Write(source, length, flag);
}
CC_STDCALL int32_t S4R_VoiceClient_WriteWrapper(VoiceClient *self, uint8_t *source, int32_t length, int32_t flag)
{
    return self->Write(source, length, flag);
}
CC_THISCALL void S4R_VoiceClient_SetVolume(VoiceClient *self, int32_t volume) { self->SetVolume(volume); }
CC_THISCALL bool S4R_VoiceClient_Open(VoiceClient *self, int32_t setupArgument, void *digitalDriver, int32_t newBlockBytes,
                                      int32_t fileArgument)
{
    return self->Open(setupArgument, digitalDriver, newBlockBytes, fileArgument);
}

} // namespace engine::soundengine
