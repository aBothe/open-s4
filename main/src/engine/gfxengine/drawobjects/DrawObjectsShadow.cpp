/*
 * DrawObjectsShadow.cpp - DrawObjectsShadow.hpp. Compared are the object draw calls (slot and arguments) and the
 * result, and with software object drawing the .data section of GfxEngine.dll and the pixels of the final render
 * surface. The surface is locked and unlocked around each copy, since DrawObjects locks it itself.
 */
#include <stdint.h>
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/drawobjects/DrawObjects.hpp"
#include "engine/gfxengine/drawobjects/DrawObjectsShadow.hpp"

namespace engine::gfxengine::drawobjects {

namespace {

using Proc = uint8_t(CC_CDECL *)(uint32_t);

constexpr uint32_t kOriginal = 0x18C11BB0;
/* push ebp; mov ebp, esp; mov eax, 0x6498 (position independent) */
constexpr uint8_t kPrologue[8] = {0x55, 0x8B, 0xEC, 0xB8, 0x98, 0x64, 0x00, 0x00};
constexpr uint32_t kDataBegin = 0x18C38000, kDataEnd = 0x18CB8000, kDataSize = kDataEnd - kDataBegin;
/* the scratch variables of the pixel loops: not compared */
constexpr uint32_t kScratchBegin = 0x18CB7D90, kScratchEnd = 0x18CB7E60;
constexpr uint32_t kMaxSurface = 0x2000000;
constexpr uint32_t kSurfaceLockSlot = 7, kSurfaceUnlockSlot = 8;
constexpr uint32_t kMaxReports = 12;

Proc Original()
{
    static Proc trampoline;
    if (trampoline == NULL) {
        uint8_t *code = (uint8_t *)VirtualAlloc(NULL, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        memcpy(code, kPrologue, sizeof kPrologue);
        code[sizeof kPrologue] = 0xE9;
        const int32_t rel = (int32_t)(kOriginal + sizeof kPrologue - (uint32_t)(uintptr_t)(code + sizeof kPrologue + 5));
        memcpy(code + sizeof kPrologue + 1, &rel, 4);
        FlushInstructionCache(GetCurrentProcess(), code, 32);
        trampoline = (Proc)code;
    }
    return trampoline;
}

uint32_t Setting(const char *name)
{
    char text[16] = {};
    GetEnvironmentVariableA(name, text, sizeof text);
    uint32_t value = 0;
    for (const char *c = text; *c >= '0' && *c <= '9'; c++)
        value = value * 10 + (*c - '0');
    return value;
}

/* the object draws the compared code makes: recording wrappers are put into the table around each run. An argument
 * that points into the stack (the list, the count and the records built in the frame) is recorded as kInStack. */
constexpr int kSlots = 7;
constexpr int kArgs[kSlots] = {4, 4, 4, 6, 4, 4, 5};
constexpr uint32_t kInStack = 0xFFFFFFFF, kMaxCalls = 0x8000;
using SlotProc = uint8_t(CC_CDECL *)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

struct SlotCall {
    uint32_t slot, args[6];
};

SlotProc sSaved[kSlots];
uint32_t sSlotCalls[kSlots];
SlotCall *sRecord;
uint32_t sRecorded;

template <int Slot> uint8_t CC_CDECL Record(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f)
{
    sSlotCalls[Slot]++;
    if (sRecorded < kMaxCalls) {
        const uint32_t args[6] = {a, b, c, d, e, f};
        SlotCall &call = sRecord[sRecorded];
        call.slot = Slot;
        const uint32_t stackTop = (uint32_t)(uintptr_t)__builtin_frame_address(0);
        for (int i = 0; i < 6; i++)
            call.args[i] = i >= kArgs[Slot] ? 0 : args[i] - (stackTop - 0x10000) < 0x20000 ? kInStack : args[i];
    }
    sRecorded++;
    return sSaved[Slot](a, b, c, d, e, f);
}

void RecordSlots(SlotCall *into)
{
    static const SlotProc recorders[kSlots] = {Record<0>, Record<1>, Record<2>, Record<3>, Record<4>, Record<5>,
                                               Record<6>};
    sRecord = into;
    sRecorded = 0;
    for (int i = 0; i < kSlots; i++) {
        uint32_t &entry = GfxHardwareState::ObjectProcs()[i];
        sSaved[i] = reinterpret_cast<SlotProc>(entry);
        entry = reinterpret_cast<uint32_t>(recorders[i]);
    }
}

void RestoreSlots()
{
    for (int i = 0; i < kSlots; i++)
        GfxHardwareState::ObjectProcs()[i] = reinterpret_cast<uint32_t>(sSaved[i]);
}

struct Picture {
    uint8_t *bits;
    uint32_t size;
};

/* the pixels of the final render surface; the lock's out-parameters are the pitch and the pointer */
bool LockPicture(Picture &picture)
{
    GfxSurface *const surface = GfxDevice::Current()->finalRenderSurface;
    void *const *const vtable = *reinterpret_cast<void *const *const *>(surface);
    uint32_t pitch = 0, bits = 0;
    if (((uint32_t(CC_THISCALL *)(void *, uint32_t *, uint32_t *, uint32_t))vtable[kSurfaceLockSlot])(surface, &pitch,
                                                                                                      &bits, 1) != 0)
        return false;
    const uint32_t rows = static_cast<uint32_t>(GAME_VAR(int32_t, 0x18C38FF4) + GAME_VAR(int32_t, 0x18C38FDC));
    picture.bits = reinterpret_cast<uint8_t *>(bits);
    picture.size = pitch * rows <= kMaxSurface ? pitch * rows : 0;
    return true;
}

void UnlockPicture()
{
    GfxSurface *const surface = GfxDevice::Current()->finalRenderSurface;
    void *const *const vtable = *reinterpret_cast<void *const *const *>(surface);
    ((uint32_t(CC_THISCALL *)(void *))vtable[kSurfaceUnlockSlot])(surface);
}

bool CopyPicture(uint8_t *out, uint32_t &size)
{
    Picture p;
    if (!LockPicture(p))
        return false;
    size = p.size;
    memcpy(out, p.bits, p.size);
    UnlockPicture();
    return size != 0;
}

void RestorePicture(const uint8_t *from)
{
    Picture p;
    if (!LockPicture(p))
        return;
    memcpy(p.bits, from, p.size);
    UnlockPicture();
}

uint8_t *Buffer(uint32_t size) { return (uint8_t *)VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); }

/* With software object drawing the data section and the surface are restored between the two runs and compared as
 * well; with hardware object drawing only the calls are (the caches of the hardware draws must not be rolled back). */
uint8_t Compare(uint32_t cameraView, bool control, bool software)
{
    static uint8_t *dataBefore, *dataAfter, *surfaceBefore, *surfaceAfter, *surfaceNow;
    static SlotCall *callsBefore, *callsNow;
    static uint32_t compared, mismatches, reports, lastReport, drew;
    if (dataBefore == NULL) {
        dataBefore = Buffer(kDataSize);
        dataAfter = Buffer(kDataSize);
        surfaceBefore = Buffer(kMaxSurface);
        surfaceAfter = Buffer(kMaxSurface);
        surfaceNow = Buffer(kMaxSurface);
        callsBefore = (SlotCall *)Buffer(kMaxCalls * sizeof(SlotCall));
        callsNow = (SlotCall *)Buffer(kMaxCalls * sizeof(SlotCall));
    }
    uint8_t *const live = (uint8_t *)kDataBegin;
    uint32_t size = 0;
    if (software) {
        if (!CopyPicture(surfaceBefore, size))
            return Original()(cameraView);
        memcpy(dataBefore, live, kDataSize);
    }

    RecordSlots(callsBefore);
    const uint8_t expected = Original()(cameraView);
    RestoreSlots();
    const uint32_t expectedCalls = sRecorded;
    if (software) {
        memcpy(dataAfter, live, kDataSize);
        CopyPicture(surfaceAfter, size);
        memcpy(live, dataBefore, kDataSize);
        RestorePicture(surfaceBefore);
    }
    RecordSlots(callsNow);
    const uint8_t result = control ? Original()(cameraView) : DrawObjects::Run(cameraView);
    RestoreSlots();
    const uint32_t calls = sRecorded;

    compared++;
    uint32_t callAt = 0;
    const uint32_t shared = calls < expectedCalls ? calls : expectedCalls;
    while (callAt < shared && callAt < kMaxCalls && memcmp(&callsNow[callAt], &callsBefore[callAt], sizeof(SlotCall)) == 0)
        callAt++;
    const bool callsDiffer = calls != expectedCalls || (callAt < shared && callAt < kMaxCalls);
    uint32_t dataAt = kDataSize, surfaceAt = 0, pixels = 0;
    if (software) {
        CopyPicture(surfaceNow, size);
        drew += memcmp(surfaceAfter, surfaceBefore, size) != 0;
        for (uint32_t i = 0; i < kDataSize; i++)
            if (live[i] != dataAfter[i] && (kDataBegin + i < kScratchBegin || kDataBegin + i >= kScratchEnd)) {
                dataAt = i;
                break;
            }
        for (uint32_t i = 0; i < size; i++)
            if (surfaceNow[i] != surfaceAfter[i]) {
                if (pixels == 0)
                    surfaceAt = i;
                pixels++;
            }
    }
    const bool differs = callsDiffer || dataAt != kDataSize || pixels != 0 || result != expected;
    mismatches += differs;
    if (differs && reports < kMaxReports) {
        reports++;
        S4R_Log("objdiff MISMATCH view %u result %u/%u calls %u/%u", cameraView, result, expected, calls, expectedCalls);
        if (callsDiffer && callAt < kMaxCalls) {
            const SlotCall &n = callsNow[callAt], &o = callsBefore[callAt];
            S4R_Log("objdiff   call %u port     slot %u: %08X %08X %08X %08X %08X %08X", callAt, n.slot, n.args[0],
                    n.args[1], n.args[2], n.args[3], n.args[4], n.args[5]);
            S4R_Log("objdiff   call %u original slot %u: %08X %08X %08X %08X %08X %08X", callAt, o.slot, o.args[0],
                    o.args[1], o.args[2], o.args[3], o.args[4], o.args[5]);
        }
        if (dataAt != kDataSize)
            S4R_Log("objdiff   data %08X is %02X, original %02X", kDataBegin + dataAt, live[dataAt], dataAfter[dataAt]);
        if (pixels != 0)
            S4R_Log("objdiff   surface byte %u of %u: %02X, original %02X; %u bytes differ", surfaceAt, size,
                    surfaceNow[surfaceAt], surfaceAfter[surfaceAt], pixels);
    }
    const uint32_t now = GetTickCount();
    if (now - lastReport > 1000) {
        lastReport = now;
        S4R_Log("objdiff compared %u (%s) drew %u mismatches %u%s", compared, software ? "software" : "hardware", drew,
                mismatches, control ? " (control: original twice)" : "");
        S4R_Log("objdiff slot calls %u %u %u %u %u %u %u", sSlotCalls[0], sSlotCalls[1], sSlotCalls[2], sSlotCalls[3],
                sSlotCalls[4], sSlotCalls[5], sSlotCalls[6]);
    }
    return result;
}

} /* namespace */

uint8_t CC_CDECL DrawObjectsShadow::Run(uint32_t cameraView)
{
    static int32_t interval = -1, control;
    static uint32_t calls;
    if (interval < 0) {
        interval = (int32_t)Setting("S4REBUILD_OBJDIFF");
        control = (int32_t)Setting("S4REBUILD_OBJDIFF_CONTROL");
    }
    if (interval == 0 || calls++ % (uint32_t)interval != 0)
        return DrawObjects::Run(cameraView);
    return Compare(cameraView, control != 0, GfxHardwareState::ObjectHardware() == 0);
}

} /* namespace engine::gfxengine::drawobjects */
