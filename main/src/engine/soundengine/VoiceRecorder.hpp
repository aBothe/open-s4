/*
 * VoiceRecorder.hpp - the microphone recorder of the voice chat (RTTI CVCRecorder, vtable 0x190051DC). It is the 0x6C-byte
 * sub-object at VoiceChat +0x18 (the member recorder of VoiceChat.hpp). It opens the digital input (Miles, mss32.dll), receives
 * the captured chunks through the input callback (OnInputBuffer, 0x19003644, reached by the trampoline 0x19003630) into a ring of
 * blocks, and hands them to the codec stream (ASI, set up by 0x1900373D).
 *
 * Field names are the meanings found in the listings; where a meaning is still a guess the comment says so. Not ported yet (they
 * run at their original addresses through aliases in VoiceRecorder.cpp): 0x19003A47 (OpenInput), 0x19003990 (SetInputState),
 * 0x1900373D (codec setup), 0x190038E4 (codec processing of large chunks), 0x19003B31 (size of the processed audio).
 */
#ifndef S4R_SOUNDENGINE_VOICERECORDER_HPP
#define S4R_SOUNDENGINE_VOICERECORDER_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::soundengine {

class VoiceRecorder {
public:
    /* the Miles input description at +0x38: AIL_open_input fills it from this object (see OpenInput, 0x19003A47) */
    struct InputDescription {
        int32_t status;             /* +0x00: -1 (set before every open) */
        int32_t channels;           /* +0x04: 1 */
        int32_t sampleRate;         /* +0x08: the sample rate: 0x1F40 (8000 Hz), or the argument of OpenInput */
        void *callback;             /* +0x0C: the capture trampoline 0x19003630 */
        int32_t bytesPerBlock;      /* +0x10: blockBytes, or the size of the processed audio after SizeProcessed */
        VoiceRecorder *context;     /* +0x14: this (the trampoline's context argument) */
    };
    static_assert(sizeof(InputDescription) == 0x18, "InputDescription is 0x18 bytes");

    /* the local buffer record of SizeProcessed (0x19003B31, ebp-0x80 in its listing); the Miles fields are not all named */
    struct DigitalAudioBuffer {
        int32_t reserved;           /* +0x00: 1 in every caller (a Miles field, name not known) */
        uint8_t *source;            /* +0x04: the temporary buffer that receives the processed bytes */
        int32_t byteCount;          /* +0x08: the byte count in, and the processed byte count out */
        int32_t sampleRate;         /* +0x0C: the sample rate of the audio */
        int32_t formatTag;          /* +0x10: 0x10 */
        int32_t flags;              /* +0x14: 1 in every caller (a Miles field, name not known) */
        int32_t unnamedField18[2];  /* +0x18: not set by SizeProcessed */
        uint8_t *copyOfSource;      /* +0x20: the temporary buffer again */
        uint8_t unusedFrameBytes[0x78 - 0x24]; /* the rest of the 0x78 bytes that both callers reserve in their frame (sub esp, N) */
    };
    static_assert(sizeof(DigitalAudioBuffer) == 0x78, "DigitalAudioBuffer is the 0x78 bytes the callers reserve");

    /* one entry of a RIB_request_interface table (0x1900373D): the kind, the name of the interface, the address that the provider
     * writes the interface to, and a reserved word that is zero */
    struct RibInterfaceEntry {
        int32_t kind;
        const char *name;
        void *target;
        int32_t reserved;
    };
    static_assert(sizeof(RibInterfaceEntry) == 0x10, "RibInterfaceEntry is 0x10 bytes");

    /* the vtable that the constructor and the destructor store (0x190051DC) */
    static constexpr uintptr_t kVTable = 0x190051DC;

    /* 0x190034E1 (thiscall, no argument, ret 0; returns this): the constructor (the vtable and the zeroed fields). */
    VoiceRecorder *Construct();

    /* 0x1900353D (thiscall, no argument, ret 0): the destructor body; closes the input, frees the blocks and the block table. */
    void Destruct();

    /* 0x19003521 (thiscall, one argument, ret 4; returns this): the deleting destructor; flag bit 0 frees the object. */
    VoiceRecorder *DeletingDestruct(uint8_t flags);

    /* 0x19003587 (thiscall, no argument, ret 0): closes the codec stream and the digital input. */
    void CloseInput();

    /* 0x19003C03 (thiscall, one argument, ret 4): stores the flag at +0x63. */
    void SetCaptureEnabled(bool enabled);

    /* 0x190035BC (thiscall, four arguments, ret 0x10; returns al): sets the block table and the blocks, runs the codec setup
     * (0x1900373D) and opens the input with sampleRate. */
    bool Init(int32_t newBlockCount, int32_t codecArgument, int32_t sampleRate, void *newDigitalDriver);

    /* 0x19003644 (thiscall, two arguments: buffer, size; ret 8): the input callback body. */
    void OnInputBuffer(uint8_t *buffer, int32_t sizeBytes);

    /* 0x190038E4 (thiscall, two arguments: buffer, size; ret 8; returns bool): the large chunk path of OnInputBuffer, which fills
     * the write blocks from the chunk through AIL_process_digital_audio. Returns false when Miles processes nothing. */
    bool ProcessLargeChunk(uint8_t *buffer, int32_t sizeBytes);

    /* 0x1900373D (thiscall, one argument: the codec's file argument; ret 4; returns bool): finds the ASI codec provider, requests
     * the stream functions (open, close, process), asks the codec for the maximum frame size (framesPerBlock) and opens the stream
     * with the ReadBlocks wrapper as its callback. */
    bool SetUpCodec(int32_t fileArgument);

    /* 0x190038BE (thiscall, two arguments: buffer, size; ret 8; returns the codec's count, or 0 when no block is ready). */
    int32_t WriteToCodec(uint8_t *buffer, int32_t size);

    /* 0x19003839 (thiscall, three arguments: destination, count, unused; ret 0xC; returns the bytes read). */
    int32_t ReadBlocks(uint8_t *destination, int32_t count);

    /* 0x19003BDF (thiscall, no argument, ret 0): waits for 40 level samples (Sleep 5 ms) and averages levelSum over them. */
    void WaitForLevelSamples();

    /* 0x19003990 (thiscall, one argument, ret 4): sets the input state; with keepInputOpen the handle stays open and only the
     * Miles input state changes, otherwise the input is closed or reopened. */
    void SetInputState(bool wanted);

    /* 0x19003A47 (thiscall, one argument, the sample rate; ret 4; returns bool): opens the digital input with the sample rate, or
     * with the default size (0x1F40) and then the processed size. */
    bool OpenInput(int32_t sampleRate);

    /* 0x19003B31 (thiscall, one argument, the sample rate; ret 4; returns the processed size): asks Miles how much of a block is
     * processed (AIL_size_processed_digital_audio and AIL_process_digital_audio on two temporary buffers). */
    int32_t SizeProcessed(int32_t sampleRate);

    /* the fields, by offset */
    void *vtable;                 /* +0x00: 0x190051DC */
    uint8_t **blocks;             /* +0x04: blockCount block pointers, each blockBytes bytes */
    int32_t readBlock;            /* +0x08: index of the block being read; -1 when none */
    int32_t writeBlock;           /* +0x0C: index of the block being written */
    int32_t blockBytes;           /* +0x10: bytes per block (framesPerBlock << 2) */
    int32_t readOffset;           /* +0x14: bytes of the read block already read */
    int32_t processOffset;        /* +0x18: bytes of the write block already filled by the large chunk path (ProcessLargeChunk) */
    int32_t inputSampleRate;      /* +0x1C: sample rate of the open input */
    int32_t framesPerBlock;       /* +0x20: frames per block, from the codec's maximum frame size */
    int32_t blockCount;           /* +0x24: number of blocks */
    int32_t unnamedField28;       /* +0x28: not used in the listings read so far */
    void *codecProvider;          /* +0x2C: the RIB provider of the codec (set by 0x1900373D) */
    void *inputHandle;            /* +0x30: the Miles digital input handle (0 when closed) */
    void *digitalDriver;          /* +0x34: the digital driver handle passed to Init */
    InputDescription input;       /* +0x38: the Miles input description, see InputDescription */
    void *codecStream;            /* +0x50: the codec stream, passed to the callbacks at +0x58 and +0x5C */
    void *codecOpen;              /* +0x54: the codec stream open function, set by the RIB request in SetUpCodec (stdcall, three arguments) */
    void *codecClose;             /* +0x58: the codec stream close function (stdcall, one argument) */
    void *codecProcess;           /* +0x5C: the codec process function (stdcall, three arguments) */
    uint8_t largeChunk;           /* +0x60: 1 when the chunks take the codec path (0x190038E4); guess from the listing */
    uint8_t keepInputOpen;        /* +0x61: 1 from the constructor (guess: the input stays wanted) */
    uint8_t inputActive;          /* +0x62: 1 while the input is wanted and open */
    uint8_t captureEnabled;       /* +0x63: set by SetCaptureEnabled; the callback measures the level only when set */
    int32_t levelSum;             /* +0x64: the level threshold, then the average of the level samples */
    int32_t levelSamplesLeft;     /* +0x68: level samples still to be counted (40 after WaitForLevelSamples starts) */
};

static_assert(offsetof(VoiceRecorder, vtable) == 0x00, "vtable");
static_assert(offsetof(VoiceRecorder, blocks) == 0x04, "blocks");
static_assert(offsetof(VoiceRecorder, readBlock) == 0x08, "readBlock");
static_assert(offsetof(VoiceRecorder, writeBlock) == 0x0C, "writeBlock");
static_assert(offsetof(VoiceRecorder, blockBytes) == 0x10, "blockBytes");
static_assert(offsetof(VoiceRecorder, readOffset) == 0x14, "readOffset");
static_assert(offsetof(VoiceRecorder, processOffset) == 0x18, "processOffset");
static_assert(offsetof(VoiceRecorder, inputSampleRate) == 0x1C, "inputSampleRate");
static_assert(offsetof(VoiceRecorder, framesPerBlock) == 0x20, "framesPerBlock");
static_assert(offsetof(VoiceRecorder, blockCount) == 0x24, "blockCount");
static_assert(offsetof(VoiceRecorder, codecProvider) == 0x2C, "codecProvider");
static_assert(offsetof(VoiceRecorder, inputHandle) == 0x30, "inputHandle");
static_assert(offsetof(VoiceRecorder, digitalDriver) == 0x34, "digitalDriver");
static_assert(offsetof(VoiceRecorder, input) == 0x38, "input");
static_assert(offsetof(VoiceRecorder, codecStream) == 0x50, "codecStream");
static_assert(offsetof(VoiceRecorder, codecOpen) == 0x54, "codecOpen");
static_assert(offsetof(VoiceRecorder, codecClose) == 0x58, "codecClose");
static_assert(offsetof(VoiceRecorder, codecProcess) == 0x5C, "codecProcess");
static_assert(offsetof(VoiceRecorder, largeChunk) == 0x60, "largeChunk");
static_assert(offsetof(VoiceRecorder, keepInputOpen) == 0x61, "keepInputOpen");
static_assert(offsetof(VoiceRecorder, inputActive) == 0x62, "inputActive");
static_assert(offsetof(VoiceRecorder, captureEnabled) == 0x63, "captureEnabled");
static_assert(offsetof(VoiceRecorder, levelSum) == 0x64, "levelSum");
static_assert(offsetof(VoiceRecorder, levelSamplesLeft) == 0x68, "levelSamplesLeft");
static_assert(sizeof(VoiceRecorder) == 0x6C, "VoiceRecorder is 0x6C bytes");

/* hook entry points (the thunks in VoiceRecorder.cpp, original calling conventions and ret sizes) */
CC_STDCALL void S4R_VoiceRecorder_InputTrampoline(uint8_t *buffer, int32_t sizeBytes, VoiceRecorder *recorder);
CC_THISCALL VoiceRecorder *S4R_VoiceRecorder_Construct(VoiceRecorder *self);
CC_THISCALL void S4R_VoiceRecorder_Destruct(VoiceRecorder *self);
CC_THISCALL VoiceRecorder *S4R_VoiceRecorder_DeletingDestruct(VoiceRecorder *self, uint8_t flags);
CC_THISCALL void S4R_VoiceRecorder_CloseInput(VoiceRecorder *self);
CC_THISCALL void S4R_VoiceRecorder_SetCaptureEnabled(VoiceRecorder *self, bool enabled);
CC_THISCALL bool S4R_VoiceRecorder_Init(VoiceRecorder *self, int32_t blockCount, int32_t codecArgument, int32_t sampleRate,
                                        void *digitalDriver);
CC_THISCALL void S4R_VoiceRecorder_OnInputBuffer(VoiceRecorder *self, uint8_t *buffer, int32_t sizeBytes);
CC_THISCALL int32_t S4R_VoiceRecorder_WriteToCodec(VoiceRecorder *self, uint8_t *buffer, int32_t size);
CC_THISCALL int32_t S4R_VoiceRecorder_ReadBlocks(VoiceRecorder *self, uint8_t *destination, int32_t count, int32_t unused);
CC_STDCALL int32_t S4R_VoiceRecorder_ReadBlocksWrapper(VoiceRecorder *self, uint8_t *destination, int32_t count, int32_t unused);
CC_THISCALL void S4R_VoiceRecorder_SetInputState(VoiceRecorder *self, bool wanted);
CC_THISCALL bool S4R_VoiceRecorder_OpenInput(VoiceRecorder *self, int32_t sampleRate);
CC_THISCALL int32_t S4R_VoiceRecorder_SizeProcessed(VoiceRecorder *self, int32_t sampleRate);
CC_THISCALL bool S4R_VoiceRecorder_ProcessLargeChunk(VoiceRecorder *self, uint8_t *buffer, int32_t sizeBytes);
CC_THISCALL bool S4R_VoiceRecorder_SetUpCodec(VoiceRecorder *self, int32_t fileArgument);

} // namespace engine::soundengine

#endif
