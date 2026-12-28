/*
 * VoiceClient.hpp - one voice slot of the voice chat (RTTI CVCClient, vtable 0x190051D4), 0x78 bytes. VoiceChat keeps an array of
 * these (VoiceChat::slots). A client receives the packets of one player (Receive, 0x1900323D, through VoiceChat::ReceiveBlock),
 * sends the pending data to the callback at +0x08 (PumpPending, 0x19003290), and feeds the Miles sample buffers (FeedSample,
 * 0x19003311). Write (0x19003445) fills the blocks of the ring at +0x44.
 *
 * Field names describe the listings; the meaning of each ring is a guess, the offsets are checked by the static_asserts.
 */
#ifndef S4R_SOUNDENGINE_VOICECLIENT_HPP
#define S4R_SOUNDENGINE_VOICECLIENT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::soundengine {

class VoiceClient {
public:
    /* the vtable the constructor and the destructor store (0x190051D4) */
    static constexpr uintptr_t kVTable = 0x190051D4;

    /* 0x19002F22 (thiscall, no argument, ret 0; returns this): the constructor. */
    VoiceClient *Construct();

    /* 0x19002F86 (thiscall, no argument, ret 0): the destructor body; frees the rings, the sample buffers and releases the sample. */
    void Destruct();

    /* 0x19002F6A (thiscall, one argument, ret 4; returns this): the scalar deleting destructor; flag bit 0 frees the object. */
    VoiceClient *DeletingDestruct(uint8_t flags);

    /* 0x19003229 (thiscall, no argument, ret 0): calls the release callback (+0x10) with the context (+0x2C) and clears the context. */
    void ReleaseContext();

    /* 0x1900323D (thiscall, one argument, ret 4; returns bool): copies a received chunk into the block at receiveIndex (the chunk
     * size is the block size at +0x5C); returns true also when the block was busy and the chunk was dropped. */
    bool Receive(uint8_t *chunk);

    /* 0x19003290 (thiscall, no argument, ret 0): sends the pending data of the pump ring through the callback at +0x08. */
    void PumpPending();

    /* 0x19003311 (thiscall, no argument, ret 0): loads the next sample buffer of the Miles sample (AIL_load_sample_buffer). */
    void FeedSample();

    /* 0x19003300 (thiscall, no argument, ret 0): PumpPending, then FeedSample. */
    void Pump();

    /* 0x19003445 (thiscall, three arguments: source, length, flag; ret 0xC; returns the bytes written): fills the blocks of the ring
     * from the source, recursively for the rest. The flag is passed on to the recursive call only. */
    int32_t Write(uint8_t *source, int32_t length, int32_t flag);

    /* 0x190034D1 (thiscall, one argument, ret 4): AIL_set_sample_volume on the sample handle (+0x70). */
    void SetVolume(int32_t volume);

    /* 0x1900338E (thiscall, four arguments, ret 0x10; returns bool): opens the Miles sample for the digital driver, allocates the
     * two sample buffers (twice the minimum size), then runs the playback stream setup (0x19003062, not ported) with the first and
     * fourth arguments. Always returns true after the setup, as the listing does; false only when the sample handle is null. */
    bool Open(int32_t setupArgument, void *digitalDriver, int32_t newBlockBytes, int32_t fileArgument);

    /* the fields, by offset */
    void *vtable;                    /* +0x00: 0x190051D4 */
    uint8_t gap04[4];                /* +0x04: not known */
    void *pumpCallback;              /* +0x08: stdcall (context, bytes, count) returning the count (PumpPending) */
    uint8_t gap0C[4];                /* +0x0C: not known */
    void *releaseCallback;           /* +0x10: stdcall (context), called by ReleaseContext */
    uint8_t gap14[0x18];             /* +0x14..+0x2B: not known */
    void *callbackContext;           /* +0x2C: the context passed to the callbacks */
    uint8_t *sampleBuffers[2];       /* +0x30, +0x34: the two Miles sample buffers, each sampleBufferBytes bytes */
    int32_t sampleBufferBytes;       /* +0x38: size of a sample buffer and of a pump block */
    uint8_t *blockReady;             /* +0x3C: one byte per block of blockPointers: 1 while the block holds data */
    uint8_t *pumpReady;              /* +0x40: one byte per block of pumpRing: 1 while the block is waiting for the pump */
    uint8_t **blockPointers;         /* +0x44: blockCount block pointers, each blockBytes bytes */
    int32_t pumpIndex;               /* +0x48: index of the pump ring block being sent */
    int32_t sampleIndex;             /* +0x4C: index of the pump ring block being loaded into a sample (-1 when none) */
    int32_t writeIndex;              /* +0x50: index of the block that Write fills (-1 when none) */
    int32_t receiveIndex;            /* +0x54: index of the block that Receive fills */
    int32_t fillBytes;               /* +0x58: bytes already written into the write block */
    int32_t blockBytes;              /* +0x5C: size of one block of blockPointers */
    int32_t blockCount;              /* +0x60: number of blocks of blockPointers (2 from the constructor) */
    int32_t ringCount;               /* +0x64: number of blocks of pumpRing (3 from the constructor) */
    uint8_t **pumpRing;              /* +0x68: ringCount block pointers, each sampleBufferBytes bytes */
    void *codecProvider;             /* +0x6C: the RIB provider of the playback codec, found by the stream setup (0x19003062) */
    void *sampleHandle;              /* +0x70: the Miles sample handle (AIL_allocate_sample_handle) */
    int32_t pumpOffset;              /* +0x74: bytes of the current pump block already sent */
};

static_assert(offsetof(VoiceClient, vtable) == 0x00, "vtable");
static_assert(offsetof(VoiceClient, pumpCallback) == 0x08, "pumpCallback");
static_assert(offsetof(VoiceClient, releaseCallback) == 0x10, "releaseCallback");
static_assert(offsetof(VoiceClient, callbackContext) == 0x2C, "callbackContext");
static_assert(offsetof(VoiceClient, sampleBuffers) == 0x30, "sampleBuffers");
static_assert(offsetof(VoiceClient, sampleBufferBytes) == 0x38, "sampleBufferBytes");
static_assert(offsetof(VoiceClient, blockReady) == 0x3C, "blockReady");
static_assert(offsetof(VoiceClient, pumpReady) == 0x40, "pumpReady");
static_assert(offsetof(VoiceClient, blockPointers) == 0x44, "blockPointers");
static_assert(offsetof(VoiceClient, pumpIndex) == 0x48, "pumpIndex");
static_assert(offsetof(VoiceClient, sampleIndex) == 0x4C, "sampleIndex");
static_assert(offsetof(VoiceClient, writeIndex) == 0x50, "writeIndex");
static_assert(offsetof(VoiceClient, receiveIndex) == 0x54, "receiveIndex");
static_assert(offsetof(VoiceClient, fillBytes) == 0x58, "fillBytes");
static_assert(offsetof(VoiceClient, blockBytes) == 0x5C, "blockBytes");
static_assert(offsetof(VoiceClient, blockCount) == 0x60, "blockCount");
static_assert(offsetof(VoiceClient, ringCount) == 0x64, "ringCount");
static_assert(offsetof(VoiceClient, pumpRing) == 0x68, "pumpRing");
static_assert(offsetof(VoiceClient, sampleHandle) == 0x70, "sampleHandle");
static_assert(offsetof(VoiceClient, pumpOffset) == 0x74, "pumpOffset");
static_assert(sizeof(VoiceClient) == 0x78, "VoiceClient is 0x78 bytes");

/* hook entry points (the thunks in VoiceClient.cpp, original calling conventions and ret sizes) */
CC_THISCALL VoiceClient *S4R_VoiceClient_Construct(VoiceClient *self);
CC_THISCALL void S4R_VoiceClient_Destruct(VoiceClient *self);
CC_THISCALL VoiceClient *S4R_VoiceClient_DeletingDestruct(VoiceClient *self, uint8_t flags);
CC_THISCALL void S4R_VoiceClient_ReleaseContext(VoiceClient *self);
CC_THISCALL bool S4R_VoiceClient_Receive(VoiceClient *self, uint8_t *chunk);
CC_THISCALL void S4R_VoiceClient_PumpPending(VoiceClient *self);
CC_THISCALL void S4R_VoiceClient_FeedSample(VoiceClient *self);
CC_THISCALL void S4R_VoiceClient_Pump(VoiceClient *self);
CC_THISCALL int32_t S4R_VoiceClient_Write(VoiceClient *self, uint8_t *source, int32_t length, int32_t flag);
CC_STDCALL int32_t S4R_VoiceClient_WriteWrapper(VoiceClient *self, uint8_t *source, int32_t length, int32_t flag);
CC_THISCALL void S4R_VoiceClient_SetVolume(VoiceClient *self, int32_t volume);
CC_THISCALL bool S4R_VoiceClient_Open(VoiceClient *self, int32_t setupArgument, void *digitalDriver, int32_t newBlockBytes,
                                      int32_t fileArgument);

} // namespace engine::soundengine

#endif
