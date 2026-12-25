/*
 * HelperShadow.cpp - see HelperShadow.hpp.
 */
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"
#include "engine/gfxengine/objectdraw/CacheCalls.hpp"
#include "engine/gfxengine/objectdraw/HardwareHelpers.hpp"
#include "engine/gfxengine/objectdraw/HelperShadow.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawCacheEntry.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareBlit.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

enum Helper { kPictureHelper, kBlitHelper, kEntryHelper, kHelpers };
const uint32_t sAddress[kHelpers] = {HardwareHelpers::kCachedPicture, HardwareHelpers::kBlit,
                                     HardwareHelpers::kCacheEntry};
const int sArgs[kHelpers] = {12, 14, 11};
constexpr uint32_t kPrologue = 6; /* push ebp; mov ebp, esp; sub esp, imm8 in all three */
const uint8_t sHead[kHelpers][5] = {
    {0x55, 0x8B, 0xEC, 0x83, 0xEC}, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, {0x55, 0x8B, 0xEC, 0x83, 0xEC}};

constexpr uint32_t kDataBegin = 0x18C38000, kDataEnd = 0x18CB8000;
constexpr uint32_t kDataSize = kDataEnd - kDataBegin;
/* the private locked texture: the bits start in the middle of the buffer, as a draw may write before them */
constexpr uint32_t kBufferSize = 0x200000, kBufferBase = 0x80000, kPitch = 0x400;
constexpr uint32_t kDeviceBytes = 0x720, kManagerBytes = 0x9A4, kManagers = 16;
/* the two at device+0x6FC and +0x700 are of a larger class with the key table at its end; the listed ones are not */
constexpr uint32_t kListedManagerBytes = 0x824;
uint32_t ManagerBytes(uint32_t i) { return i < 2 ? kManagerBytes : kListedManagerBytes; }

/* --- the recorders --- */

struct Call {
    uint32_t target;
    uint32_t args[8];
};
constexpr uint32_t kMaxCalls = 32;
struct CallLog { uint32_t count; uint32_t addCalls; Call calls[kMaxCalls]; };
CallLog *sLog;
uint8_t *sTexture;      /* the private buffer */
bool sFailFirstAdd;     /* the first AddEntry of this comparison fails, so that the flush path runs */

void Note(uint32_t target, uint32_t a0 = 0, uint32_t a1 = 0, uint32_t a2 = 0, uint32_t a3 = 0, uint32_t a4 = 0,
          uint32_t a5 = 0, uint32_t a6 = 0, uint32_t a7 = 0)
{
    if (sLog->count < kMaxCalls)
        sLog->calls[sLog->count] = {target, {a0, a1, a2, a3, a4, a5, a6, a7}};
    sLog->count++;
}

uint32_t CC_FASTCALL AddEntryStub(void *self, int, float a1, float a2, int32_t width, int32_t height, uint32_t key,
                                  uint8_t flag, uint32_t *outX, uint32_t *outY)
{
    uint32_t b1, b2;
    memcpy(&b1, &a1, 4);
    memcpy(&b2, &a2, 4);
    Note(CacheCalls::kAddEntry, (uint32_t)(uintptr_t)self, b1, b2, (uint32_t)width, (uint32_t)height, key, flag);
    if (sFailFirstAdd && sLog->addCalls++ == 0)
        return 0;
    *outX = 16;
    *outY = 32;
    return 1;
}

uint32_t CC_FASTCALL BltStripsStub(void *self, int, int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, uint8_t a6)
{
    Note(CacheCalls::kBltStrips, (uint32_t)(uintptr_t)self, a1, a2, a3, a4, a5, a6);
    return 0;
}

uint32_t Lock(uint32_t target, void *self, uint32_t *pitch, uint32_t *surface)
{
    Note(target, (uint32_t)(uintptr_t)self);
    *pitch = kPitch;
    *surface = (uint32_t)(uintptr_t)(sTexture + kBufferBase);
    return 0;
}
uint32_t CC_FASTCALL Lock0Stub(void *self, int, uint32_t *pitch, uint32_t *surface)
{
    return Lock(CacheCalls::kLockSurface0, self, pitch, surface);
}
uint32_t CC_FASTCALL Lock4Stub(void *self, int, uint32_t *pitch, uint32_t *surface)
{
    return Lock(CacheCalls::kLockSurface4, self, pitch, surface);
}
uint32_t CC_FASTCALL Unlock0Stub(void *self, int)
{
    Note(CacheCalls::kUnlockSurface0, (uint32_t)(uintptr_t)self);
    return 0;
}
uint32_t CC_FASTCALL Unlock4Stub(void *self, int)
{
    Note(CacheCalls::kUnlockSurface4, (uint32_t)(uintptr_t)self);
    return 0;
}
void CC_FASTCALL SetPairStub(void *self, int, uint32_t index, uint8_t first, uint8_t second)
{
    Note(CacheCalls::kSetPair, (uint32_t)(uintptr_t)self, index, first, second);
}
void CC_CDECL AppendStub(uint32_t a0, uint32_t a1, uint32_t a2, uint8_t a3, uint8_t a4, uint8_t a5, uint8_t a6, uint8_t a7)
{
    Note(CacheCalls::kAppend, a0, a1, a2, a3, a4, a5, a6, a7);
}
void CC_CDECL FlushStub()
{
    Note(CacheCalls::kFlush);
}
/* the cache entry draw, when the cached picture is compared (the last three arguments are bytes) */
void CC_CDECL CacheEntryStub(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7,
                             uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11)
{
    Note(HardwareHelpers::kCacheEntry, a1, a2, a3, a4, a5, a6, a7, a8);
    Note(HardwareHelpers::kCacheEntry, a9 & 0xFF, a10 & 0xFF, a11 & 0xFF);
}

struct Patch {
    uint32_t addr;
    const void *stub;
    uint8_t saved[5];

    void Install()
    {
        DWORD old;
        VirtualProtect((void *)(uintptr_t)addr, 5, PAGE_EXECUTE_READWRITE, &old);
        memcpy(saved, (const void *)(uintptr_t)addr, 5);
        uint8_t jump[5] = {0xE9};
        const int32_t rel = (int32_t)((uint32_t)(uintptr_t)stub - (addr + 5));
        memcpy(jump + 1, &rel, 4);
        memcpy((void *)(uintptr_t)addr, jump, 5);
        FlushInstructionCache(GetCurrentProcess(), (void *)(uintptr_t)addr, 5);
    }
    void Remove()
    {
        memcpy((void *)(uintptr_t)addr, saved, 5);
        FlushInstructionCache(GetCurrentProcess(), (void *)(uintptr_t)addr, 5);
    }
};

Patch sPatches[] = {
    {CacheCalls::kAddEntry, (const void *)AddEntryStub, {}},
    {CacheCalls::kBltStrips, (const void *)BltStripsStub, {}},
    {CacheCalls::kLockSurface0, (const void *)Lock0Stub, {}},
    {CacheCalls::kLockSurface4, (const void *)Lock4Stub, {}},
    {CacheCalls::kUnlockSurface0, (const void *)Unlock0Stub, {}},
    {CacheCalls::kUnlockSurface4, (const void *)Unlock4Stub, {}},
    {CacheCalls::kSetPair, (const void *)SetPairStub, {}},
    {CacheCalls::kAppend, (const void *)AppendStub, {}},
    {CacheCalls::kFlush, (const void *)FlushStub, {}},
};
Patch sEntryPatch = {HardwareHelpers::kCacheEntry, (const void *)CacheEntryStub, {}};

/* --- calling the two sides --- */

using Proc11 = void(CC_CDECL *)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                uint32_t, uint32_t);
using Proc12 = uint8_t(CC_CDECL *)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                   uint32_t, uint32_t, uint32_t, uint32_t);
using Proc14 = void(CC_CDECL *)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

void *Trampoline(int helper)
{
    static void *tramp[kHelpers];
    if (tramp[helper] == NULL) {
        const uint32_t addr = sAddress[helper];
        uint8_t *code = (uint8_t *)VirtualAlloc(NULL, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        memcpy(code, sHead[helper], 5);
        memcpy(code + 5, (const void *)(uintptr_t)(addr + 5), kPrologue - 5);
        code[kPrologue] = 0xE9;
        const int32_t rel = (int32_t)(addr + kPrologue - (uint32_t)(uintptr_t)(code + kPrologue + 5));
        memcpy(code + kPrologue + 1, &rel, 4);
        FlushInstructionCache(GetCurrentProcess(), code, 32);
        tramp[helper] = code;
    }
    return tramp[helper];
}

float AsFloat(uint32_t bits)
{
    float f;
    memcpy(&f, &bits, 4);
    return f;
}

/* returns the result of the cached picture, 0 for the two others */
uint8_t CallOriginal(int helper, const uint32_t *a)
{
    void *proc = Trampoline(helper);
    switch (helper) {
    case kPictureHelper:
        return ((Proc12)proc)(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11]);
    case kBlitHelper:
        ((Proc14)proc)(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13]);
        return 0;
    default:
        ((Proc11)proc)(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10]);
        return 0;
    }
}

uint8_t CallPort(int helper, const uint32_t *a)
{
    switch (helper) {
    case kPictureHelper:
        return ObjectDrawHardwareCachedPicture::Run(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10],
                                                    a[11]);
    case kBlitHelper:
        ObjectDrawHardwareBlit::Draw(a[0], (uint16_t *)(uintptr_t)a[1], (const uint8_t *)(uintptr_t)a[2], (int32_t)a[3],
                                     (int32_t)a[4], AsFloat(a[5]), AsFloat(a[6]), a[7], a[8], (int32_t)a[9],
                                     (int32_t)a[10], (int32_t)a[11], (int32_t)a[12], (uint8_t)a[13]);
        return 0;
    default:
        ObjectDrawCacheEntry::Run(a[0], (uint16_t *)(uintptr_t)a[1], (const uint8_t *)(uintptr_t)a[2], (int32_t)a[3],
                                  (int32_t)a[4], AsFloat(a[5]), AsFloat(a[6]), a[7], (uint8_t)a[8], (uint8_t)a[9],
                                  (uint8_t)a[10]);
        return 0;
    }
}

/* --- the comparison --- */

/* the memory a helper may write */
struct State {
    uint8_t data[kDataSize];
    uint8_t texture[kBufferSize];
    uint8_t device[kDeviceBytes];
    uint8_t managers[kManagers][kManagerBytes];
    uint8_t *managerAt[kManagers];
    uint8_t result;
    CallLog log;

    void Save()
    {
        uint8_t *dev = (uint8_t *)GfxDevice::Current();
        memcpy(data, (const void *)(uintptr_t)kDataBegin, kDataSize);
        memcpy(texture, sTexture, kBufferSize);
        memcpy(device, dev, kDeviceBytes);
        /* the managers at device+0x6FC and +0x700, then the list */
        managerAt[0] = *(uint8_t **)(dev + 0x6FC);
        managerAt[1] = *(uint8_t **)(dev + 0x700);
        GfxDeviceFields *fields = GfxDeviceFields::Of(GfxDevice::Current());
        for (uint32_t i = 2; i < kManagers; i++)
            managerAt[i] = i - 2 < fields->cacheCount ? (uint8_t *)fields->cacheManagers[i - 2] : NULL;
        for (uint32_t i = 0; i < kManagers; i++)
            if (managerAt[i] != NULL)
                memcpy(managers[i], managerAt[i], ManagerBytes(i));
    }
    void Restore() const
    {
        memcpy((void *)(uintptr_t)kDataBegin, data, kDataSize);
        memcpy(sTexture, texture, kBufferSize);
        memcpy(GfxDevice::Current(), device, kDeviceBytes);
        for (uint32_t i = 0; i < kManagers; i++)
            if (managerAt[i] != NULL)
                memcpy(managerAt[i], managers[i], ManagerBytes(i));
    }
};

struct SlotStats { uint32_t calls, compared, mismatches; };
SlotStats sStats[kHelpers];

uint32_t FirstDifference(const uint8_t *a, const uint8_t *b, uint32_t size)
{
    uint32_t i = 0;
    while (i < size && a[i] == b[i])
        i++;
    return i;
}

void Compare(int helper, const uint32_t *a)
{
    static State *states;
    if (states == NULL) {
        states = (State *)VirtualAlloc(NULL, 3 * sizeof(State), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        sTexture = (uint8_t *)VirtualAlloc(NULL, kBufferSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (states == NULL || sTexture == NULL) {
            states = NULL;
            return;
        }
        for (uint32_t i = 0; i < kBufferSize; i++)
            sTexture[i] = (uint8_t)(i * 7 + (i >> 9));
    }
    State &before = states[0], &original = states[1], &port = states[2];
    SlotStats &s = sStats[helper];

    before.Save();
    for (Patch &p : sPatches)
        p.Install();
    if (helper == kPictureHelper)
        sEntryPatch.Install();
    sFailFirstAdd = s.compared % 5 == 4;

    original.log = {};
    sLog = &original.log;
    original.result = CallOriginal(helper, a);
    original.Save();
    before.Restore();
    port.log = {};
    sLog = &port.log;
    port.result = CallPort(helper, a);
    port.Save();
    before.Restore();

    if (helper == kPictureHelper)
        sEntryPatch.Remove();
    for (Patch &p : sPatches)
        p.Remove();
    s.compared++;

    const uint32_t dataAt = FirstDifference(port.data, original.data, kDataSize);
    const uint32_t textureAt = FirstDifference(port.texture, original.texture, kBufferSize);
    const uint32_t deviceAt = FirstDifference(port.device, original.device, kDeviceBytes);
    uint32_t manager = 0, managerAt = 0;
    for (; manager < kManagers; manager++)
        if (original.managerAt[manager] != NULL &&
            (managerAt = FirstDifference(port.managers[manager], original.managers[manager], ManagerBytes(manager))) !=
                ManagerBytes(manager))
            break;
    const uint32_t calls = original.log.count < kMaxCalls ? original.log.count : kMaxCalls;
    const bool callsDiffer = original.log.count != port.log.count ||
                             memcmp(original.log.calls, port.log.calls, calls * sizeof(Call)) != 0;
    if (dataAt == kDataSize && textureAt == kBufferSize && deviceAt == kDeviceBytes && manager == kManagers &&
        !callsDiffer && port.result == original.result)
        return;
    if (s.mismatches++ >= 8)
        return;
    S4R_Log("helperdiff MISMATCH %08X result %u/%u args %08X %08X %08X %08X %08X %08X %08X", sAddress[helper], port.result,
            original.result, a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
    S4R_Log("helperdiff   more args %08X %08X %08X %08X %08X %08X %08X", a[7], a[8], a[9], a[10], a[11], a[12], a[13]);
    if (dataAt != kDataSize)
        S4R_Log("helperdiff   data %08X is %02X, original %02X", kDataBegin + dataAt, port.data[dataAt], original.data[dataAt]);
    if (textureAt != kBufferSize)
        S4R_Log("helperdiff   texture row %d byte %u is %02X, original %02X", (int)(textureAt / kPitch) - (int)(kBufferBase / kPitch),
                textureAt % kPitch, port.texture[textureAt], original.texture[textureAt]);
    if (deviceAt != kDeviceBytes)
        S4R_Log("helperdiff   device +%X is %02X, original %02X", deviceAt, port.device[deviceAt], original.device[deviceAt]);
    if (manager != kManagers)
        S4R_Log("helperdiff   manager %u +%X is %02X, original %02X", manager, managerAt, port.managers[manager][managerAt],
                original.managers[manager][managerAt]);
    if (callsDiffer) {
        S4R_Log("helperdiff   calls %u, original %u", port.log.count, original.log.count);
        for (uint32_t i = 0; i < calls && i < port.log.count; i++)
            if (memcmp(&original.log.calls[i], &port.log.calls[i], sizeof(Call)) != 0) {
                const Call &o = original.log.calls[i], &p = port.log.calls[i];
                S4R_Log("helperdiff   call %u is %08X, original %08X", i, p.target, o.target);
                for (int k = 0; k < 8; k++)
                    if (o.args[k] != p.args[k])
                        S4R_Log("helperdiff     arg %d is %08X, original %08X", k + 1, p.args[k], o.args[k]);
                break;
            }
    }
}

uint8_t Dispatch(int helper, const uint32_t *a)
{
    static int32_t interval = -1;
    if (interval < 0) {
        char text[16] = {};
        GetEnvironmentVariableA("S4REBUILD_HELPERDIFF", text, sizeof text);
        interval = 0;
        for (const char *c = text; *c >= '0' && *c <= '9'; c++)
            interval = interval * 10 + (*c - '0');
    }
    if (interval == 0)
        return CallPort(helper, a);

    SlotStats &s = sStats[helper];
    static uint32_t lastReport;
    const uint32_t now = GetTickCount();
    if (now - lastReport > 1000) {
        lastReport = now;
        for (int i = 0; i < kHelpers; i++)
            S4R_Log("helperdiff %08X: calls %u compared %u mismatches %u", sAddress[i], sStats[i].calls, sStats[i].compared,
                    sStats[i].mismatches);
    }
    /* a helper that the compared one calls is not compared inside the comparison (it is a recorder there) */
    if (s.calls++ % interval == 0)
        Compare(helper, a);
    /* the texture cache only ever sees the original while comparing */
    return CallOriginal(helper, a);
}

} /* namespace */

uint8_t CC_CDECL HelperShadow::CachedPicture(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6,
                                             uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12)
{
    const uint32_t a[14] = {a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12};
    return Dispatch(kPictureHelper, a);
}

void CC_CDECL HelperShadow::Blit(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7,
                                 uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12, uint32_t a13,
                                 uint32_t a14)
{
    const uint32_t a[14] = {a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14};
    Dispatch(kBlitHelper, a);
}

void CC_CDECL HelperShadow::CacheEntry(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6,
                                       uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11)
{
    const uint32_t a[14] = {a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11};
    Dispatch(kEntryHelper, a);
}

} /* namespace engine::gfxengine::objectdraw */
