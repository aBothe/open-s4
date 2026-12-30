/**
 * @file CEffects.cpp
 * @brief CEffects (RTTI, vtable 0x5D6F74): the effect table, its entries and their chains, the rings that draw them.
 *
 * Every method keeps the arithmetic of the original at its address (named in the first line of its comment). The
 * names of the fields and methods are in CEffects.hpp.
 */

#include "s4.h"
#include "game/cheats/PlayerManacopters.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CEffects.hpp"
#include "game/CEffectsDrawInterp.hpp"
#include "UnownedFunctions_Sweep3.hpp"
#include "game/CGameClock.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/map/Landscape.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CGfxManager.hpp"
#include "resources/CSoundManager.hpp"
#include "game/CPlayerManager.hpp"
#include "UnwindGuard.hpp"
#include "util/Ftol.hpp"

namespace game {

namespace {

/* the game's global values used by the effects (addresses of the S4_Main.exe image) */

/* the resource ids and fixed numbers of the effects */
const uint32_t kMoveResource = 0x15u;                    /* the resource of the frame count of a move (FillMove) */
const uint32_t kPlaceMoveResource = 0x14u;               /* the resource of PlaceMoveEntry's tick */
const uint32_t kSettlerFramesLayer = 2u;                 /* the last argument of GfxSettlerFrames in FillSettler */
const uint32_t kNoEnd = 0x7FFFFFFFu;                     /* the lifetime of an effect that does not end */
const int32_t kDefaultScalePercent = 0x64;               /* the scale of a frame (partnerOrScale) */
const int32_t kMinScalePercent = 10;
const int32_t kMaxScalePercent = 500;
const uint32_t kMaxMapPosition = 0x3FFu;                 /* the limits of SetLimits */
const int32_t kCellsPerBlockShift = 4;                   /* a cell is 16 map units */
const uint32_t kRingGroupMask = 0xFu;                    /* the ring group of a position: its low 4 bits */
const uint32_t kRingGroupCapacity = 0x40u;               /* the entries of one ring group */
const int32_t kLevelShift = 9;                           /* SetTarget scales the distance by partnerOrScale >> 9 */
const int32_t kLevelMax = 0xFF;
const uint32_t kFrameTableLimit = 0x56u;                 /* SetEntryFrame takes frames below this */
const uint32_t kFrameCountersMax = 0x74u;                /* only frame ids below this have a counter */
const float kMoveStartOffsetY = -18.0f;                  /* FillMove: the start point is 18 units higher on the screen */
const float kMoveEndOffsetX = 48.0f;                     /* FillMove: the end point less (48, 90) screen units */
const float kMoveEndOffsetY = 90.0f;
const float kMoveTicksPerUnit = 0.2f;                    /* FillMove: the move takes distance * 0.2 ticks */

typedef void(CC_FASTCALL *DrawFn)(void *, void *, int32_t);

/* the graphics manager object */
resources::CGfxManager *GraphicsManager()
{
    return resources::CGfxManager::Current();
}

/* the frame count of a resource: GfxResourceFrames & 0xFF, at least 1 (used by every fill) */
uint32_t ResourceFrameCount(uint32_t resource)
{
    const uint32_t count = S4R_GfxResourceFrames(GraphicsManager(), static_cast<unsigned>(resource)) & 0xFF;
    return count != 0 ? count : 1;
}

/* the draw handlers by kind (the table at 0x650070); kinds 0 and 1 have the handler that does nothing */
void *const kDrawHandlers[] = {
    reinterpret_cast<void *>(&S4R_CEffectsUnfilledKindHandler_4A2150),
    reinterpret_cast<void *>(&S4R_CEffectsUnfilledKindHandler_4A2150),
    reinterpret_cast<void *>(&S4R_CEffects_Entry_FillImageFrame),
    reinterpret_cast<void *>(&S4R_CEffects_Draw_Settler),
    reinterpret_cast<void *>(&S4R_CEffects_Draw_ArcTicks),
    reinterpret_cast<void *>(&S4R_CEffects_Draw_ArcCopy),
    reinterpret_cast<void *>(&S4R_CEffects_Draw_Move),
    reinterpret_cast<void *>(&S4R_CEffects_Draw_Animal),
    reinterpret_cast<void *>(&S4R_CEffects_Draw_Interp_4A2A90),
    reinterpret_cast<void *>(&S4R_CEffects_Draw_FlaggedImage),
    reinterpret_cast<void *>(&S4R_CEffects_Draw_Arc),
    reinterpret_cast<void *>(&S4R_CEffects_Draw_Partnered),
};

uint32_t DrawHandlerOfKind(uint32_t kind)
{
    return reinterpret_cast<uint32_t>(kDrawHandlers[kind]);
}

/* the cell of a map position: 16 x 16 units per cell, 64 cells per row (see LinkEntry) */
uintptr_t CellIndex(int32_t x, int32_t y)
{
    return static_cast<uintptr_t>(static_cast<uint32_t>(((y >> kCellsPerBlockShift) << 6) + (x >> kCellsPerBlockShift)));
}

/* a 32-bit integer read as float in place (the fills store screen offsets as floats in the int32 fields) */
float &AsFloat(int32_t &slot)
{
    return *reinterpret_cast<float *>(&slot);
}

/* a + b in 32 bits (the ticks of the original are added without overflow checks) */
int32_t AddTicks(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
}

/* 0x4A30D0: a limit is kept within 0..0x3FF */
int32_t ClampLimit(int32_t value)
{
    if (value < 0) {
        return 0;
    }
    if (value > static_cast<int32_t>(kMaxMapPosition)) {
        return static_cast<int32_t>(kMaxMapPosition);
    }
    return value;
}

/* 0x4A2960 (fastcall: the value in ecx, result in eax, plain ret; the name is a guess): floor of the square root of a 32-bit
   value, by the bit-by-bit method, starting at bit 0x40000000 (value >= 0x10000) or 0x4000. The original also leaves the
   remainder in ecx; its only caller (SetTarget, after the call at 0x4A28C9) reads eax only, so this version does not keep it. */
uint32_t IntegerSqrt(uint32_t value)
{
    uint32_t bit = value >= 0x10000u ? 0x40000000u : 0x4000u;
    uint32_t root = 0;
    while (bit != 0) {
        const uint32_t trial = root + bit;
        if (value >= trial) {
            value -= trial;
            root = (trial + bit) >> 1;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return root;
}

/* the interpolation step of Entry::SetTarget: from + (to - from) * delta / threshold (signed, as imul and idiv) */
int32_t InterpolateStep(int32_t from, int32_t to, int32_t delta, int32_t threshold)
{
    const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(to - from) * static_cast<uint32_t>(delta));
    return product / threshold + from;
}

/* ---- the x87 steps of the fill at 0x4A22C0 ----
   The original runs each step as one x87 instruction under the control word 0x0C7F (single precision, round toward zero),
   so SSE arithmetic would round differently. Each helper below is that instruction; its result is stored as a float, which
   is exact because the precision is single. */

/* fadd: a + b */
float X87Add(float a, float b)
{
    float result;
    __asm__ __volatile__("flds %1\n\tfadds %2\n\tfstps %0"
                         : "=m"(result)
                         : "m"(a), "m"(b)
                         : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

/* fsub: a - b */
float X87Sub(float a, float b)
{
    float result;
    __asm__ __volatile__("flds %1\n\tfsubs %2\n\tfstps %0"
                         : "=m"(result)
                         : "m"(a), "m"(b)
                         : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

/* fmul: a * b */
float X87Mul(float a, float b)
{
    float result;
    __asm__ __volatile__("flds %1\n\tfmuls %2\n\tfstps %0"
                         : "=m"(result)
                         : "m"(a), "m"(b)
                         : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

/* fdiv: a / b */
float X87Div(float a, float b)
{
    float result;
    __asm__ __volatile__("flds %1\n\tfdivs %2\n\tfstps %0"
                         : "=m"(result)
                         : "m"(a), "m"(b)
                         : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

/* fsqrt */
float X87Sqrt(float a)
{
    float result;
    __asm__ __volatile__("flds %1\n\tfsqrt\n\tfstps %0"
                         : "=m"(result)
                         : "m"(a)
                         : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

/* fild offset, fadd value: offset + value (the offset is an integer, as the original's argument) */
float X87OffsetPlus(int32_t offset, float value)
{
    float result;
    __asm__ __volatile__("fildl %1\n\tfadds %2\n\tfstps %0"
                         : "=m"(result)
                         : "m"(offset), "m"(value)
                         : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

/* fild denominator, fdivr numerator: numerator / denominator */
float X87NumeratorDividedByInt(float numerator, int32_t denominator)
{
    float result;
    __asm__ __volatile__("fildl %2\n\tfdivrs %1\n\tfstps %0"
                         : "=m"(result)
                         : "m"(numerator), "m"(denominator)
                         : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

/* the value on the x87 stack goes through the CRT's _ftol (0x5B043E, truncation); the result is its low dword in eax */
int32_t X87TruncateToInt(float value)
{
    void *ftolAddress = kFtol;
    int32_t result;
    __asm__ __volatile__("flds %1\n\tcall *%2"
                         : "=a"(result)
                         : "m"(value), "m"(ftolAddress)
                         : "ecx", "edx", "memory", "cc", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

} /* namespace */

/* ---- Entry ---- */

/* 0x4A2650 (thiscall, six stack arguments, ret 0x18): kind 7 (animal). The animal's direction is directionArgument, its frame count and
   lifetime come from GfxAnimalFrames(animalType), and the start tick is the clock's tick plus tickOffset. */
void CEffects::Entry::Fill(int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset)
{
    x = mapX;
    y = mapY;
    id = static_cast<uint8_t>(animalType);
    soundId = static_cast<uint8_t>(soundIdArgument);
    const uint32_t frames = S4R_GfxAnimalFrames(GraphicsManager(), static_cast<unsigned>(animalType));
    directionCount = 6;
    direction = static_cast<uint8_t>(directionArgument);
    frameCount = static_cast<uint8_t>(frames);
    frameTicks = 0;
    lifetime = static_cast<int32_t>(frames);
    startTick = AddTicks(static_cast<int32_t>(CGameClock::Instance().GetTick()), tickOffset);
    StoreScreenOffsets(mapX, mapY);
    kind = kKindAnimal;
    drawHandler = DrawHandlerOfKind(kKindAnimal);
}

/* the screen offsets of (mapX, mapY) go to targetX and targetY as floats (the engine at 0xA32A08 converts them) */
void CEffects::Entry::StoreScreenOffsets(int32_t mapX, int32_t mapY)
{
    engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(mapX, mapY, AsFloat(targetX), AsFloat(targetY));
}

/* 0x4A2DB0 (thiscall, one argument, ret 4): the source's map position; its y is raised by one below 0x400. The direction is
   the source's modulo this directionCount when that is above 1. */
void CEffects::Entry::CopyFrom(const Entry *src)
{
    if (directionCount > 1) {
        direction = static_cast<uint8_t>(src->direction % directionCount);
    }
    x = src->x;
    int32_t sy = src->y;
    if (sy < 0x400) {
        ++sy;
    }
    y = sy;
}

/* 0x4A2990 (fastcall: the entry in ecx, the output object in edx, one stack argument, ret 4; the draw handler of kind 2): the
   remainder of the argument by frameCount is the frame of GfxGetResourceImage (0x586770; the resource is id, direction 0)
   drawn into the output. The output's byte +0x2C8 becomes 0x80 and its dwords +0x2B8 and +0x2BC take targetX and targetY. */
void CEffects::Entry::FillImageFrame(void *out, uint32_t arg) const
{
    uint8_t *const o = reinterpret_cast<uint8_t *>(out);
    const uint32_t frame = arg % frameCount;
    S4R_GfxGetResourceImage(GraphicsManager(), reinterpret_cast<uintptr_t *>(out), id, 0, frame);
    o[0x2C8] = 0x80;
    *reinterpret_cast<int32_t *>(o + 0x2B8) = targetX;
    *reinterpret_cast<int32_t *>(o + 0x2BC) = targetY;
}

/* 0x4A2DF0 (thiscall, four stack arguments, ret 0x10): kind 0xB. The entry takes the resource id, its frame count (at least 1),
   the source's start tick and lifetime, and the partner index; directionCount is the source's when flag bit 0 is set, else 1. */
void CEffects::Entry::FillFromSource(uint32_t newId, uint32_t index, const Entry *src, uint32_t flag)
{
    id = static_cast<uint8_t>(newId);
    soundId = 0;
    spanOrLevel = 0;
    directionCount = (flag & 1) != 0 ? src->directionCount : 1;
    direction = 0;
    frameCount = static_cast<uint8_t>(ResourceFrameCount(newId));
    frameTicks = 0;
    startTick = src->startTick;
    lifetime = src->lifetime;
    PartnerFlag() = 0;
    screenX = 0;
    screenY = 0;
    partnerOrScale = static_cast<int32_t>(index);
    kind = kKindPartnered;
    drawHandler = DrawHandlerOfKind(kKindPartnered);
    CopyFrom(src);
}

/* 0x4A2160 (thiscall, seven stack arguments, ret 0x1C): kind 2 (flag 0) or kind 9 (flag set). The lifetime is frameOverride
   when that is above 0, else the frame count; the start tick is the clock's tick plus tickOffset. */
void CEffects::Entry::FillResource(int32_t resource, uint8_t sound, int32_t mapX, int32_t mapY, int32_t tickOffset,
                                   int32_t frameOverride, uint8_t flag)
{
    x = mapX;
    y = mapY;
    id = static_cast<uint8_t>(resource);
    soundId = sound;
    const uint32_t frames = ResourceFrameCount(static_cast<uint32_t>(resource));
    directionCount = 1;
    direction = 0;
    frameCount = static_cast<uint8_t>(frames);
    frameTicks = 0;
    lifetime = frameOverride > 0 ? frameOverride : static_cast<int32_t>(frames);
    startTick = AddTicks(static_cast<int32_t>(CGameClock::Instance().GetTick()), tickOffset);
    StoreScreenOffsets(mapX, mapY);
    if (flag != 0) {
        kind = kKindFlaggedImage;
        drawHandler = DrawHandlerOfKind(kKindFlaggedImage);
    } else {
        kind = kKindImage;
        drawHandler = DrawHandlerOfKind(kKindImage);
    }
}

/* 0x4A2210 (thiscall, six stack arguments, ret 0x18): kind 3 (settler). The record gives the race (directionCount) and the
   flag (direction). The frame count and the lifetime are GfxSettlerFrames of the race and the job's resource id. */
void CEffects::Entry::FillSettler(int32_t job, uint8_t sound, int32_t mapX, int32_t mapY, int32_t record, int32_t tickOffset)
{
    soundId = sound;
    x = mapX;
    y = mapY;
    id = static_cast<uint8_t>(job);
    const uint32_t race = static_cast<uint32_t>(game::CPlayerManager::Info(record).race);
    directionCount = static_cast<uint8_t>(race);
    direction = static_cast<uint8_t>(game::CPlayerManager::Info(record).colour);
    const uint32_t jobId = CEffects::JobIdAt(static_cast<uint32_t>(job));
    const uint32_t frames = S4R_GfxSettlerFrames(GraphicsManager(), static_cast<int>(race), jobId, kSettlerFramesLayer);
    frameCount = static_cast<uint8_t>(frames != 0 ? frames : 1);
    frameTicks = 0;
    lifetime = static_cast<int32_t>(frames);
    startTick = AddTicks(static_cast<int32_t>(CGameClock::Instance().GetTick()), tickOffset);
    StoreScreenOffsets(mapX, mapY);
    kind = kKindSettler;
    drawHandler = DrawHandlerOfKind(kKindSettler);
}

/* 0x4A24D0 (thiscall, three stack arguments, ret 0xC): kind 6 (move) from the packed point 'from' (x in the low word, y in the
   high word) to 'to'. The start is the screen offset of 'from' (18 up); the step is the vector to the end point (less 48
   and 90) divided by t = (int)(0.2 * distance), or zeros when t is 0. The lifetime is t (1 when t is 0). The original writes
   the fields in this order, and so does this code. */
void CEffects::Entry::FillMove(uint32_t from, uint32_t to, int32_t tickOffset)
{
    const int32_t px = static_cast<int32_t>(from & 0xFFFFu);
    const int32_t py = static_cast<int32_t>(from) >> 16;
    const int32_t qx = static_cast<int32_t>(to & 0xFFFFu);
    const int32_t qy = static_cast<int32_t>(to) >> 16;
    id = static_cast<uint8_t>(kMoveResource);
    soundId = 0;
    x = px;
    y = py;
    engine::IGfxEngine *const engine = engine::IGfxEngine::Current();
    engine->ConvertMapPositionToWorldScreenOffsets(px, py, AsFloat(targetX), AsFloat(targetY));
    AsFloat(targetX) = AsFloat(targetX) + 0.0f;
    AsFloat(targetY) = AsFloat(targetY) + kMoveStartOffsetY;
    float endX = 0.0f;
    float endY = 0.0f;
    engine->ConvertMapPositionToWorldScreenOffsets(qx, qy, endX, endY);
    const float tx = endX - kMoveEndOffsetX;
    const float ty = endY - kMoveEndOffsetY;
    const float dx = tx - AsFloat(targetX);
    const float dy = ty - AsFloat(targetY);
    const float distance = __builtin_sqrtf(dx * dx + dy * dy);
    const int32_t t = static_cast<int32_t>(distance * kMoveTicksPerUnit);
    int32_t result = 1;
    if (t > 0) {
        const float inv = 1.0f / static_cast<float>(t);
        AsFloat(screenX) = inv * dx;
        AsFloat(screenY) = inv * dy;
        AsFloat(targetScreenX) = static_cast<float>(qx - px) * inv;
        AsFloat(targetScreenY) = static_cast<float>(qy - py) * inv;
        result = t;
    } else {
        screenX = 0;
        screenY = 0;
        targetScreenX = 0;
        targetScreenY = 0;
    }
    direction = 0;
    frameTicks = 0;
    lifetime = result;
    directionCount = 1;
    frameCount = static_cast<uint8_t>(ResourceFrameCount(kMoveResource));
    kind = kKindMove;
    startTick = AddTicks(static_cast<int32_t>(CGameClock::Instance().GetTick()), tickOffset);
    drawHandler = DrawHandlerOfKind(kKindMove);
}

/* 0x4A26D0 (thiscall, three stack arguments, ret 0xC): kind 8 (frame). The frame id is stored at +1; the map position is stored
   as the position and as the target; the screen offsets of it fill screenX..targetScreenY as ints; the scale is 100. */
void CEffects::Entry::FillFrame(uint32_t frame, int32_t mapX, int32_t mapY)
{
    x = mapX;
    y = mapY;
    id = static_cast<uint8_t>(frame);
    soundId = 0;
    directionCount = 0x10;
    frameCount = static_cast<uint8_t>(ResourceFrameCount(frame));
    direction = 0;
    frameTicks = 0;
    spanOrLevel = 0;
    targetX = mapX;
    targetY = mapY;
    startTick = static_cast<int32_t>(CGameClock::Instance().GetTick());
    lifetime = static_cast<int32_t>(kNoEnd);
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(mapX, mapY, offsetX, offsetY);
    const int32_t ix = static_cast<int32_t>(offsetX);
    const int32_t iy = static_cast<int32_t>(offsetY);
    screenX = ix;
    screenY = iy;
    targetScreenX = ix;
    targetScreenY = iy;
    partnerOrScale = kDefaultScalePercent;
    kind = kKindFrame;
    drawHandler = DrawHandlerOfKind(kKindFrame);
}

/* 0x4A27A0 (thiscall, three stack arguments, ret 0xC; eax result): steps a kind-8 entry towards its target. The elapsed ticks
   are added to frameTicks (modulo frameCount). While the elapsed ticks are below spanOrLevel and above 0, the current
   position moves towards the target by (target - current) * elapsed / span; at or past the span it takes the target. Then the
   target is set: with flag bit 0 clear it is (mapX, mapY) with its screen offsets, and spanOrLevel becomes the level (the
   scale times the screen distance, shifted by 9, clamped to 1..0xFF) with direction the DirectionCode; with bit 0 set the
   target is the current position and spanOrLevel 1, and the result is the frame count. Both end with startTick = tick,
   lifetime 0x7FFFFFFF, kind 8 and the handler of kind 8. */
int32_t CEffects::Entry::SetTarget(int32_t mapX, int32_t mapY, uint32_t flag)
{
    const int32_t now = static_cast<int32_t>(CGameClock::Instance().GetTick());

    int32_t delta = 0;
    if (static_cast<uint32_t>(now) >= static_cast<uint32_t>(startTick)) {
        delta = static_cast<int32_t>(static_cast<uint32_t>(now) - static_cast<uint32_t>(startTick));
    }

    const uint32_t divisor = frameCount;
    frameTicks = static_cast<uint8_t>((static_cast<uint32_t>(frameTicks) + static_cast<uint32_t>(delta)) % divisor);

    const int32_t threshold = spanOrLevel;
    if (delta < threshold) {
        if (delta > 0) {
            x = InterpolateStep(x, targetX, delta, threshold);
            y = InterpolateStep(y, targetY, delta, threshold);
            screenX = InterpolateStep(screenX, targetScreenX, delta, threshold);
            screenY = InterpolateStep(screenY, targetScreenY, delta, threshold);
        }
    } else {
        x = targetX;
        y = targetY;
        screenX = targetScreenX;
        screenY = targetScreenY;
    }

    int32_t result;
    if ((flag & 1) == 0) {
        targetX = mapX;
        targetY = mapY;
        float offsetX = 0.0f;
        float offsetY = 0.0f;
        engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(mapX, mapY, offsetX, offsetY);
        const int32_t sx = static_cast<int32_t>(offsetX);
        const int32_t sy = static_cast<int32_t>(offsetY);
        targetScreenX = sx;
        targetScreenY = sy;

        const int32_t dx = sx - screenX;
        const int32_t dy = sy - screenY;
        const uint32_t distanceSquared = static_cast<uint32_t>(dx) * static_cast<uint32_t>(dx) + static_cast<uint32_t>(dy) * static_cast<uint32_t>(dy);
        const uint32_t distance = IntegerSqrt(distanceSquared);

        int32_t level = static_cast<int32_t>(static_cast<uint32_t>(partnerOrScale) * distance) >> kLevelShift;
        if (level <= 0) {
            level = 1;
        } else if (level > kLevelMax) {
            level = kLevelMax;
        }

        directionCount = 0x10;
        const uint32_t dirCode = DirectionCode(static_cast<float>(dx), static_cast<float>(dy));
        direction = static_cast<uint8_t>(dirCode);
        spanOrLevel = static_cast<uint8_t>(level);
        result = level;
    } else {
        targetX = x;
        targetY = y;
        targetScreenX = screenX;
        targetScreenY = screenY;
        spanOrLevel = 1;
        result = static_cast<int32_t>(divisor);
    }

    startTick = now;
    lifetime = static_cast<int32_t>(kNoEnd);
    kind = kKindFrame;
    drawHandler = DrawHandlerOfKind(kKindFrame);
    return result;
}

/* 0x4A2070 (stdcall, two float arguments, ret 8; eax result; the name is a guess): the direction code 0..15 of the vector
   (a, b). With p = b - K1 * a and q = K2 * b - a (K1 at 0x5D6F54, K2 = -K1 at 0x5D6F50), the base is 0xC when q < 0 and p > 0,
   8 when q < 0 otherwise, 4 when q >= 0 and p < 0, and 0 otherwise; the case's s0 and s1 then give +2 or +3 when s1 < s0
   (s1 > K3 * s0 decides), and +0 or +1 otherwise (K3 * s1 > s0 decides). K3 is at 0x5D6F4C. The x87 code works in double
   precision and stores p and q as floats, which is what this code does. */
uint32_t CEffects::Entry::DirectionCode(float a, float b)
{
    const double k1 = CEffects::DirectionK1();
    const double k2 = CEffects::DirectionK2();
    const double k3 = CEffects::DirectionK3();

    const float p = static_cast<float>(static_cast<double>(b) - k1 * static_cast<double>(a));
    const float q = static_cast<float>(k2 * static_cast<double>(b) - static_cast<double>(a));

    uint32_t base;
    float s0;
    float s1;
    if (q < 0.0f) {
        if (p > 0.0f) {
            base = 0xC;
            s0 = p;
            s1 = -q;
        } else {
            base = 8;
            s0 = -q;
            s1 = -p;
        }
    } else {
        if (p < 0.0f) {
            base = 4;
            s0 = -p;
            s1 = q;
        } else {
            base = 0;
            s0 = q;
            s1 = p;
        }
    }

    if (s1 < s0) {
        return static_cast<double>(s1) > static_cast<double>(s0) * k3 ? base + 2 : base + 3;
    }
    return static_cast<double>(s1) * k3 > static_cast<double>(s0) ? base : base + 1;
}

/* the direction function of the records without a direction (0x4A2060 of the original) */
static uint32_t CC_STDCALL NoDirection(float, float)
{
    return 0;
}

/* the effect records, 0x5D6E18 of the original */
const CEffects::Record &CEffects::RecordAt(uint32_t index)
{
    static const Record records[11] = {
        {1, -0x1.5000000000000p+5f, 0x1.99999a0000000p-4f, 0x1.99999a0000000p-5f, 0x1.9000000000000p+5f, &S4R_CEffects_Entry_DirectionCode, 4},
        {84, -0x1.0000000000000p+5f, 0x1.99999a0000000p-5f, 0x1.99999a0000000p-5f, 0x1.e000000000000p+4f, &S4R_CEffects_Entry_DirectionCode, 4},
        {9, -0x1.e000000000000p+4f, 0x1.3333340000000p-3f, 0x1.47ae140000000p-5f, 0x1.6800000000000p+6f, &NoDirection, 10},
        {5, -0x1.4000000000000p+4f, 0x1.0000000000000p-3f, 0x1.47ae140000000p-5f, 0x1.6800000000000p+6f, &NoDirection, 10},
        {10, -0x1.4000000000000p+4f, 0x1.0000000000000p-3f, 0x1.47ae140000000p-5f, 0x1.6800000000000p+6f, &NoDirection, 10},
        {19, 0x0.0p+0f, 0x0.0p+0f, 0x1.99999a0000000p-5f, 0x0.0p+0f, &NoDirection, 4},
        {23, 0x0.0p+0f, 0x0.0p+0f, 0x0.0p+0f, 0x0.0p+0f, &NoDirection, 2},
        {65, -0x1.5000000000000p+5f, 0x1.99999a0000000p-4f, 0x1.99999a0000000p-5f, 0x1.9000000000000p+5f, &NoDirection, 4},
        {113, -0x1.5000000000000p+5f, 0x1.99999a0000000p-4f, 0x1.99999a0000000p-5f, 0x1.9000000000000p+5f, &NoDirection, 4},
        {112, -0x1.5000000000000p+5f, 0x1.99999a0000000p-4f, 0x1.99999a0000000p-5f, 0x1.9000000000000p+5f, &NoDirection, 4},
        {107, -0x1.5000000000000p+5f, 0x1.99999a0000000p-4f, 0x1.99999a0000000p-5f, 0x1.9000000000000p+5f, &S4R_CEffects_Entry_DirectionCode, 10},
    };
    return records[index];
}

/* 0x4A22C0 (thiscall, six stack arguments: recordIndex, fromPoint, toPoint, tickOffset, offsetX, offsetY; ret 0x18; eax: the
   kind). The original fill that FillFreeHeadSpan (0x4A3800) calls through its address. Its calls are the original's:
   GfxResourceFrames (0x586810, thiscall, one argument, ret 4), the record's direction function (stdcall, two floats, ret 8),
   the engine's ConvertMapPositionToWorldScreenOffsets (stdcall member: this and the arguments on the stack, ret 0x14) and
   _ftol (0x5B043E). The original also writes floats into its own argument slots (the stack of the caller's arguments); the
   caller reads none of them after the call, so they are locals here.
   Listing of the original:
   004a22c0  sub    esp, 0xc
   004a22c3  mov    eax, dword ptr [esp + 0x10]
   004a22c7  push   ebx
   004a22c8  push   ebp
   004a22c9  push   esi
   004a22ca  mov    esi, ecx
   004a22cc  push   edi
   004a22cd  lea    ecx, [eax*8]
   004a22d4  lea    edx, [esp + 0x24]
   004a22d8  sub    ecx, eax
   004a22da  push   edx
   004a22db  mov    ebp, dword ptr [0x5c11fc]   ; GfxEngine.dll!?ConvertMapPositionToWorldScreenOffsets@IGfxEngine@@QAGXHHAAM0@Z
   004a22e1  lea    edx, [esp + 0x14]
   004a22e5  mov    ebx, dword ptr [ecx*4 + 0x5d6e18]
   004a22ec  lea    edi, [ecx*4 + 0x5d6e18]
   004a22f3  mov    ecx, dword ptr [esp + 0x28]
   004a22f7  push   edx
   004a22f8  mov    eax, ecx
   004a22fa  mov    byte ptr [esi + 1], bl
   004a22fd  sar    ecx, 0x10
   004a2300  and    eax, 0xffff
   004a2305  push   ecx
   004a2306  mov    dword ptr [esi + 0x10], eax
   004a2309  mov    dword ptr [esi + 0x14], ecx
   004a230c  mov    byte ptr [esi + 2], 0
   004a2310  push   eax
   004a2311  mov    eax, dword ptr [0xa32a08]
   004a2316  push   eax
   004a2317  call   ebp
   004a2319  fild   dword ptr [esp + 0x30]
   004a231d  mov    eax, dword ptr [esp + 0x28]
   004a2321  lea    ecx, [esp + 0x18]
   004a2325  push   ecx
   004a2326  mov    ecx, eax
   004a2328  fadd   dword ptr [esp + 0x14]
   004a232c  lea    edx, [esp + 0x18]
   004a2330  and    eax, 0xffff
   004a2335  sar    ecx, 0x10
   004a2338  push   edx
   004a2339  mov    edx, dword ptr [0xa32a08]
   004a233f  fstp   dword ptr [esp + 0x18]
   004a2343  fild   dword ptr [esp + 0x3c]
   004a2347  push   ecx
   004a2348  push   eax
   004a2349  push   edx
   004a234a  fadd   dword ptr [esp + 0x38]
   004a234e  fstp   dword ptr [esp + 0x38]
   004a2352  call   ebp
   004a2354  fld    dword ptr [esp + 0x14]
   004a2358  fsub   dword ptr [esp + 0x10]
   004a235c  mov    eax, dword ptr [0xa32a04]
   004a2361  mov    ecx, dword ptr [0xa32a1c]
   004a2367  push   ebx
   004a2368  mov    ebp, dword ptr [eax + 0x20]
   004a236b  fstp   dword ptr [esp + 0x24]
   004a236f  fld    dword ptr [esp + 0x1c]
   004a2373  fsub   dword ptr [esp + 0x28]
   004a2377  fst    dword ptr [esp + 0x34]
   004a237b  fmul   dword ptr [esp + 0x34]
   004a237f  fld    dword ptr [esp + 0x24]
   004a2383  fmul   dword ptr [esp + 0x24]
   004a2387  faddp  st(1)
   004a2389  fsqrt  
   004a238b  fstp   dword ptr [esp + 0x38]
   004a238f  call   0x586810
   004a2394  mov    edx, dword ptr [esp + 0x30]
   004a2398  and    eax, 0xff
   004a239d  sete   cl
   004a23a0  add    cl, al
   004a23a2  mov    eax, dword ptr [esp + 0x20]
   004a23a6  push   edx
   004a23a7  push   eax
   004a23a8  mov    byte ptr [esi + 6], cl
   004a23ab  call   dword ptr [edi + 0x14]
   004a23ae  fld    dword ptr [esp + 0x34]
   004a23b2  fcomp  dword ptr [0x5c5168]
   004a23b8  mov    ecx, dword ptr [esp + 0x2c]
   004a23bc  mov    byte ptr [esi + 5], al
   004a23bf  add    ebp, ecx
   004a23c1  mov    dword ptr [esi + 8], ebp
   004a23c4  fnstsw ax
   004a23c6  test   ah, 0x41
   004a23c9  jne    0x4a2488
   004a23cf  fld    dword ptr [edi + 0x10]
   004a23d2  fadd   st(0), st(0)
   004a23d4  fsubr  dword ptr [esp + 0x34]
   004a23d8  fst    dword ptr [esp + 0x2c]
   004a23dc  fcomp  dword ptr [0x5c5168]
   004a23e2  fnstsw ax
   004a23e4  test   ah, 0x41
   004a23e7  jne    0x4a2488
   004a23ed  fld    dword ptr [0x5c71e0]
   004a23f3  fdiv   dword ptr [esp + 0x34]
   004a23f7  fmul   dword ptr [edi + 0x10]
   004a23fa  fst    dword ptr [esp + 0x34]
   004a23fe  fmul   dword ptr [esp + 0x20]
   004a2402  fst    dword ptr [esp + 0x28]
   004a2406  fadd   dword ptr [esp + 0x10]
   004a240a  fld    dword ptr [esp + 0x34]
   004a240e  fmul   dword ptr [esp + 0x30]
   004a2412  fld    st(0)
   004a2414  fadd   dword ptr [esp + 0x24]
   004a2418  fstp   dword ptr [esp + 0x24]
   004a241c  fld    dword ptr [esp + 0x28]
   004a2420  fadd   st(0), st(0)
   004a2422  fsubr  dword ptr [esp + 0x20]
   004a2426  fstp   dword ptr [esp + 0x20]
   004a242a  fadd   st(0), st(0)
   004a242c  fsubr  dword ptr [esp + 0x30]
   004a2430  fld    dword ptr [esp + 0x2c]
   004a2434  fmul   dword ptr [edi + 0xc]
   004a2437  call   0x5b043e
   004a243c  cmp    eax, 1
   004a243f  mov    dword ptr [esp + 0x30], eax
   004a2443  jge    0x4a244e
   004a2445  mov    eax, 1
   004a244a  mov    dword ptr [esp + 0x30], eax
   004a244e  fild   dword ptr [esp + 0x30]
   004a2452  inc    eax
   004a2453  mov    dword ptr [esi + 0xc], eax
   004a2456  fdivr  dword ptr [0x5c71e0]
   004a245c  fld    dword ptr [esp + 0x2c]
   004a2460  fmul   dword ptr [edi + 8]
   004a2463  fmul   st(1)
   004a2465  fmul   dword ptr [0x5d6f58]
   004a246b  fld    st(1)
   004a246d  fmul   dword ptr [esp + 0x20]
   004a2471  fstp   dword ptr [esi + 0x20]
   004a2474  fld    st(1)
   004a2476  fmul   st(3)
   004a2478  fsub   st(1)
   004a247a  fstp   dword ptr [esi + 0x24]
   004a247d  fmul   st(1)
   004a247f  fstp   dword ptr [esi + 0x30]
   004a2482  fstp   st(0)
   004a2484  fstp   st(0)
   004a2486  jmp    0x4a249e
   004a2488  fld    dword ptr [esp + 0x10]
   004a248c  xor    eax, eax
   004a248e  mov    dword ptr [esi + 0xc], 1
   004a2495  mov    dword ptr [esi + 0x20], eax
   004a2498  mov    dword ptr [esi + 0x24], eax
   004a249b  mov    dword ptr [esi + 0x30], eax
   004a249e  fstp   dword ptr [esi + 0x18]
   004a24a1  fld    dword ptr [esp + 0x24]
   004a24a5  fadd   dword ptr [edi + 4]
   004a24a8  fstp   dword ptr [esi + 0x1c]
   004a24ab  mov    eax, dword ptr [edi + 0x18]
   004a24ae  cmp    eax, 0xb
   004a24b1  jle    0x4a24b8
   004a24b3  mov    eax, 1
   004a24b8  mov    byte ptr [esi], al
   004a24ba  mov    edx, dword ptr [eax*4 + 0x650070]   ; 'P!J'
   004a24c1  mov    dword ptr [esi + 0x34], edx
   004a24c4  pop    edi
   004a24c5  pop    esi
   004a24c6  pop    ebp
   004a24c7  pop    ebx
   004a24c8  add    esp, 0xc
   004a24cb  ret    0x18 */
uint32_t CEffects::Entry::FillFromRecord(uint32_t recordIndex, uint32_t fromPoint, uint32_t toPoint, int32_t tickOffset,
                                         int32_t offsetX, int32_t offsetY)
{
    const Record &record = RecordAt(recordIndex);
    id = static_cast<uint8_t>(record.resourceId);
    soundId = 0;
    x = static_cast<int32_t>(fromPoint & 0xFFFFu);
    y = static_cast<int32_t>(fromPoint) >> 16;

    /* the screen position of the from point, moved by the offsets (the first x87 steps: fild offset, fadd screen) */
    float fromScreenX = 0.0f;
    float fromScreenY = 0.0f;
    engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(x, y, fromScreenX, fromScreenY);
    const float originX = X87OffsetPlus(offsetX, fromScreenX);
    const float originY = X87OffsetPlus(offsetY, fromScreenY);

    /* the screen position of the to point, and the vector from the origin to it; distance is its length */
    float toScreenX = 0.0f;
    float toScreenY = 0.0f;
    engine::IGfxEngine::Current()->ConvertMapPositionToWorldScreenOffsets(static_cast<int32_t>(toPoint & 0xFFFFu),
                                                                          static_cast<int32_t>(toPoint) >> 16, toScreenX, toScreenY);
    const float deltaX = X87Sub(toScreenX, originX);
    const float deltaY = X87Sub(toScreenY, originY);
    const float distance = X87Sqrt(X87Add(X87Mul(deltaY, deltaY), X87Mul(deltaX, deltaX)));

    frameCount = static_cast<uint8_t>(ResourceFrameCount(record.resourceId));
    const uint32_t directionCode = record.directionFunction(deltaX, deltaY);
    direction = static_cast<uint8_t>(directionCode);
    startTick = AddTicks(static_cast<int32_t>(CGameClock::Instance().GetTick()), tickOffset);

    /* the target starts at the origin; a movement replaces it with the end of the step */
    float targetScreenX = originX;
    float targetScreenY = originY;
    bool moves = distance > 0.0f;
    float reachLevel = 0.0f;
    if (moves) {
        reachLevel = X87Sub(distance, X87Add(record.reach, record.reach));
        moves = reachLevel > 0.0f;
    }
    if (moves) {
        const float stepShare = X87Mul(X87Div(1.0f, distance), record.reach);
        const float stepDeltaX = X87Mul(stepShare, deltaX);
        const float stepDeltaY = X87Mul(stepShare, deltaY);
        targetScreenX = X87Add(stepDeltaX, originX);
        targetScreenY = X87Add(stepDeltaY, originY);
        const float remainingDeltaX = X87Sub(deltaX, X87Add(stepDeltaX, stepDeltaX));
        const float remainingDeltaY = X87Sub(deltaY, X87Add(stepDeltaY, stepDeltaY));

        int32_t steps = X87TruncateToInt(X87Mul(reachLevel, record.stepScale));
        if (steps < 1) {
            steps = 1;
        }
        lifetime = AddTicks(steps, 1);
        const float fractionPerStep = X87NumeratorDividedByInt(1.0f, steps);
        const float speed = X87Mul(X87Mul(X87Mul(reachLevel, record.speedScale), fractionPerStep), 4.0f);

        AsFloat(screenX) = X87Mul(fractionPerStep, remainingDeltaX);
        AsFloat(screenY) = X87Sub(X87Mul(fractionPerStep, remainingDeltaY), speed);
        AsFloat(partnerOrScale) = X87Mul(speed, fractionPerStep);
    } else {
        lifetime = 1;
        screenX = 0;
        screenY = 0;
        partnerOrScale = 0;
    }
    AsFloat(targetX) = targetScreenX;
    AsFloat(targetY) = X87Add(targetScreenY, record.targetYOffset);

    int32_t kindValue = static_cast<int32_t>(record.kind);
    if (kindValue > 0xB) {
        kindValue = 1;
    }
    kind = static_cast<uint8_t>(kindValue);
    drawHandler = DrawHandlerOfKind(static_cast<uint32_t>(kindValue));
    return static_cast<uint32_t>(kindValue);
}

/* ---- CEffects ---- */

/* 0x4A3B40 (thiscall, one argument, ret 4; vtable slot 12 of the 0x5D6F74 table): the frame counter of frame id index */
int32_t CEffects::ReadFrameCount(int32_t index)
{
    return frameCounts[static_cast<uint32_t>(index)];
}

/* 0x4A3D50 (thiscall, one argument, ret 4; vtable slot 18 of the 0x5D6F74 table): entryValues[index] */
int32_t CEffects::ReadEntryValue(int32_t index)
{
    return entryValues[static_cast<uint32_t>(index)];
}

/* 0x4A3D30 (thiscall, two arguments, ret 8; vtable slot 19): entryValues[index] = value */
void CEffects::WriteEntryValue(int32_t index, int32_t value)
{
    entryValues[static_cast<uint32_t>(index)] = value;
}

/* 0x4A3CB0 (thiscall, one argument, ret 4; vtable slot 16): for an index 1..0xFFF whose entry is kind 8, its direction */
uint8_t CEffects::GetEntryDirection(int32_t index)
{
    const uint32_t i = static_cast<uint32_t>(index);
    if (i == 0 || i >= kEntryCount) {
        return 0;
    }
    const Entry &entry = entries[i];
    if (entry.kind != kKindFrame) {
        return 0;
    }
    return entry.direction;
}

/* 0x4A3C10 (thiscall, two arguments, ret 8; vtable slot 14): for an index 1..0xFFF whose entry is kind 8, the scale, clamped */
void CEffects::SetEntryScale(int32_t index, int32_t value)
{
    const uint32_t i = static_cast<uint32_t>(index);
    if (i == 0 || i >= kEntryCount) {
        return;
    }
    Entry &entry = entries[i];
    if (entry.kind != kKindFrame) {
        return;
    }
    int32_t clamped = value;
    if (clamped < kMinScalePercent) {
        clamped = kMinScalePercent;
    } else if (clamped > kMaxScalePercent) {
        clamped = kMaxScalePercent;
    }
    entry.partnerOrScale = clamped;
}

/* 0x4A3CE0 (thiscall, two arguments, ret 8; vtable slot 17): for an index 1..0xFFF whose entry is kind 8 with more than one
   direction, and for value >= 0, the direction becomes value modulo the direction count */
void CEffects::SetEntryDirection(int32_t index, int32_t value)
{
    const uint32_t i = static_cast<uint32_t>(index);
    if (i == 0 || i >= kEntryCount) {
        return;
    }
    Entry &entry = entries[i];
    if (entry.kind != kKindFrame || entry.directionCount <= 1) {
        return;
    }
    if (value < 0) {
        return;
    }
    entry.direction = static_cast<uint8_t>(value % static_cast<int32_t>(entry.directionCount));
}

/* 0x4A3590 (thiscall, one argument, ret 4): links the entry into the chain of its cell. An entry of kind 0 becomes kind 1 with
   the handler of kind 1. The entry becomes the head of its cell chain. */
void CEffects::LinkEntry(int32_t index)
{
    Entry &entry = entries[static_cast<uint32_t>(index)];
    if (entry.kind == kKindFree) {
        entry.kind = kKindUnfilled;
        entry.drawHandler = DrawHandlerOfKind(kKindUnfilled);
    }
    const uintptr_t cell = CellIndex(entry.x, entry.y);
    uint16_t *const grid = &cellHead[0][0];
    const uint16_t oldHead = grid[cell];
    grid[cell] = static_cast<uint16_t>(index);
    entry.prev = 0;
    entry.next = oldHead;
    if (oldHead != 0) {
        entries[oldHead].prev = static_cast<uint16_t>(index);
    }
}

/* 0x4A3600 (thiscall, one argument, ret 4): the inverse of LinkEntry: the entry leaves its cell chain */
void CEffects::UnlinkEntry(int32_t index)
{
    Entry &entry = entries[static_cast<uint32_t>(index)];
    const uint16_t prev = entry.prev;
    const uint16_t next = entry.next;
    if (prev != 0) {
        entries[prev].next = next;
    } else {
        uint16_t *const grid = &cellHead[0][0];
        grid[CellIndex(entry.x, entry.y)] = next;
    }
    if (next != 0) {
        entries[next].prev = prev;
    }
    entry.prev = 0;
    entry.next = 0;
}

/* vtable slot 3 (0x4A33A0, thiscall, no arguments, ret 0): deletes the object through its CBBObject base, the original's call
   of slot 0 with 1 on the pointer at +0x08. The null check of the original is in the thunk (S4R_CEffects_ReleaseMember). */
void CEffects::ReleaseMember()
{
    delete static_cast<util::CBBObject *>(this);
}

/* 0x4A3540 (thiscall, one argument, ret 4): puts the entry at the head of the free list */
void CEffects::FreeEntry(int32_t index)
{
    Entry &entry = entries[static_cast<uint32_t>(index)];
    entry.kind = kKindFree;
    const uint16_t head = FreeListHead();
    FreeListHead() = static_cast<uint16_t>(index);
    entry.next = head;
    entry.prev = 1;
    if (head != 0) {
        entries[head].prev = static_cast<uint16_t>(index);
    }
}

/* vtable slot 9 (0x4A39E0, thiscall, one argument, ret 4): ignores index 0, indices >= 0x1000 and free entries. A kind-8 entry
   gives up one count of its frame counter (not below 0). Then it is unlinked and freed. */
void CEffects::ReleaseEntry(int32_t index)
{
    const uint32_t i = static_cast<uint32_t>(index);
    if (i == 0 || i >= kEntryCount) {
        return;
    }
    const Entry &entry = entries[i];
    if (entry.kind == kKindFree) {
        return;
    }
    if (entry.kind == kKindFrame) {
        const uint32_t frame = entry.id;
        if (frame < kFrameCountersMax && frameCounts[frame] > 0) {
            frameCounts[frame] -= 1;
        }
    }
    UnlinkEntry(index);
    FreeEntry(index);
}

/* 0x4A3800 (see the header): with an empty free list the result is addedTicks; else the head is filled by 0x4A22C0 */
int32_t CEffects::FillFreeHeadSpan(uint32_t fillArgument1, uint32_t fillArgument2, uint32_t fillArgument3, uint32_t addedTicks,
                                   uint32_t fillArgument5, uint32_t fillArgument6)
{
    const uint32_t head = FreeListHead();
    if (head == 0) {
        return static_cast<int32_t>(addedTicks);
    }
    UnlinkEntry(static_cast<int32_t>(head));
    Entry &headEntry = entries[head];
    S4R_CEffects_Entry_FillFromRecord(&headEntry, /* 0x4A22C0 */ fillArgument1, fillArgument2, fillArgument3, addedTicks,
                                                           fillArgument5, fillArgument6);
    LinkEntry(static_cast<int32_t>(head));
    return AddTicks(headEntry.lifetime, static_cast<int32_t>(addedTicks));
}

/* 0x4A3C60 (see the header): the entry is unlinked, its SetTarget runs with (targetX, targetY, flag), and it is linked again */
int32_t CEffects::RefillEntry(int32_t index, int32_t targetX, int32_t targetY, uint32_t flag)
{
    if (index == 0) {
        return 0;
    }
    UnlinkEntry(index);
    const int32_t result = entries[static_cast<uint32_t>(index)].SetTarget(targetX, targetY, flag);
    LinkEntry(index);
    return result;
}

/* 0x4A3D60 (see the header): fills the free-list head from the source entry of index */
int32_t CEffects::FillFromFreeHead(uint32_t newId, uint32_t index, uint32_t flag)
{
    if (index == 0 || index >= kEntryCount) {
        return 0;
    }
    const Entry &source = entries[index];
    if (source.kind == kKindFree || source.kind == kKindPartnered) {
        return 0;
    }
    const uint32_t head = FreeListHead();
    if (head == 0) {
        return 0;
    }
    UnlinkEntry(static_cast<int32_t>(head));
    entries[head].FillFromSource(newId, index, &source, flag);
    LinkEntry(static_cast<int32_t>(head));
    return static_cast<int32_t>(head);
}

/* 0x4A3DE0 (see the header): for an index whose entry is kind 0xB, the pair values go to screenX and screenY */
void CEffects::SetPartnerPair(uint32_t index, int32_t pairScreenX, int32_t pairScreenY)
{
    if (index == 0 || index >= kEntryCount) {
        return;
    }
    Entry &entry = entries[index];
    if (entry.kind != kKindPartnered) {
        return;
    }
    entry.screenX = pairScreenX;
    entry.screenY = pairScreenY;
}

/* 0x4A3EA0 (see the header): for an index whose entry is kind 0xB, returns 1 when its flag byte was set; clears it */
uint8_t CEffects::TakePartnerFlag(uint32_t index)
{
    if (index == 0 || index >= kEntryCount) {
        return 0;
    }
    Entry &entry = entries[index];
    if (entry.kind != kKindPartnered) {
        return 0;
    }
    const uint8_t was = entry.PartnerFlag();
    entry.PartnerFlag() = 0;
    return was != 0 ? 1 : 0;
}

/* 0x4A3690 (see the header): the sweep of the entry table; rebuilds the free list */
void CEffects::SweepEntries()
{
    const int32_t now = static_cast<int32_t>(CGameClock::Instance().GetTick());
    sweepCursor = 0;
    sweepTick = now;
    FreeListHead() = 0;
    uint32_t prev = 1;
    for (uint32_t index = 2; index < kEntryCount; ++index) {
        Entry &entry = entries[index];
        if (entry.kind != kKindFree) {
            const int32_t elapsed = static_cast<int32_t>(static_cast<uint32_t>(now) - static_cast<uint32_t>(entry.startTick));
            if (elapsed < entry.lifetime) {
                continue;
            }
            UnlinkEntry(static_cast<int32_t>(index));
        }
        uint8_t *const bytes = reinterpret_cast<uint8_t *>(&entry);
        for (uint32_t k = 0; k < sizeof(Entry); ++k) {
            bytes[k] = 0;
        }
        entry.prev = static_cast<uint16_t>(prev);
        entries[prev].next = static_cast<uint16_t>(index);
        prev = index;
    }
}

/* 0x4A3E20 (see the header): refills a kind-0xB entry from its partner (kind other than 0 and 0xB) */
void CEffects::RefillFromPartner(uint32_t index)
{
    if (index == 0 || index >= kEntryCount) {
        return;
    }
    Entry &entry = entries[index];
    if (entry.kind != kKindPartnered) {
        return;
    }
    const uint32_t partner = static_cast<uint32_t>(entry.partnerOrScale);
    if (partner == 0 || partner >= kEntryCount) {
        return;
    }
    const Entry &partnerEntry = entries[partner];
    if (partnerEntry.kind == kKindFree || partnerEntry.kind == kKindPartnered) {
        return;
    }
    UnlinkEntry(static_cast<int32_t>(index));
    entry.CopyFrom(&partnerEntry);
    LinkEntry(static_cast<int32_t>(index));
}

/* 0x4A3EE0 (see the header): walks the grid cells from the sweep cursor and frees the expired entries of each cell */
void CEffects::SweepCellsFromCursor()
{
    const int32_t size = game::map::Landscape::Get().Size() >> kCellsPerBlockShift;
    const uint32_t now = tick;
    const uint32_t cursor = static_cast<uint32_t>(sweepCursor);
    int32_t x = static_cast<int32_t>(cursor & 0xFFFFu);
    int32_t y = static_cast<int32_t>(cursor) >> 16;
    const int32_t steps = (size * size + 31) / 32;
    uint16_t *const grid = &cellHead[0][0];
    for (int32_t step = 0; step < steps; ++step) {
        if (x >= size) {
            x = 0;
            ++y;
        }
        if (y >= size) {
            y = 0;
        }
        uint32_t head = grid[static_cast<uintptr_t>(y) * kCellsPerSide + static_cast<uintptr_t>(x)];
        while (head != 0) {
            Entry &entry = entries[head];
            const uint32_t next = entry.next;
            const int32_t elapsed = static_cast<int32_t>(now - static_cast<uint32_t>(entry.startTick));
            if (elapsed >= entry.lifetime) {
                UnlinkEntry(static_cast<int32_t>(head));
                FreeEntry(static_cast<int32_t>(head));
            }
            head = next;
        }
        ++x;
    }
    sweepCursor = static_cast<int32_t>((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x));
}

/* 0x4A3530 (see the header): a stub */
int32_t CEffects::ReturnZero(int32_t arg)
{
    (void)arg;
    return 0;
}

/* 0x4A3B50 (see the header): the id, and the position of the entry at the elapsed time */
void CEffects::SampleEntry(int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d)
{
    const Entry &entry = entries[static_cast<uint32_t>(index)];
    const uint32_t now = static_cast<uint32_t>(CGameClock::Instance().GetTick());
    const uint32_t start = static_cast<uint32_t>(entry.startTick);
    const int32_t elapsed = (now < start) ? 0 : static_cast<int32_t>(now - start);
    const int32_t span = static_cast<int32_t>(entry.spanOrLevel);

    *a = entry.id;
    if (elapsed >= span) {
        *b = static_cast<uint32_t>(entry.targetX);
        *c = static_cast<uint32_t>(entry.targetY);
    } else if (elapsed <= 0) {
        *b = static_cast<uint32_t>(entry.x);
        *c = static_cast<uint32_t>(entry.y);
    } else {
        const int32_t num = static_cast<int32_t>(static_cast<uint32_t>(entry.targetX - entry.x) * static_cast<uint32_t>(elapsed));
        *b = static_cast<uint32_t>(num / span + entry.x);
        const int32_t num2 = static_cast<int32_t>(static_cast<uint32_t>(entry.targetY - entry.y) * static_cast<uint32_t>(elapsed));
        *c = static_cast<uint32_t>(num2 / span + entry.y);
    }
    *d = entry.direction;
}

/* 0x4A3180 (see the header): the cells of the row of pos are walked when the row changed; expired entries are freed, pending
   sounds play, the others are queued in their ring group; then PopRing runs through the vtable */
uint32_t CEffects::UpdateCells(int32_t pos)
{
    const int32_t row = pos >> kCellsPerBlockShift;
    if (row != cursorRow) {
        int32_t colLo = limits[0] >> kCellsPerBlockShift;
        int32_t colHi = limits[4] >> kCellsPerBlockShift;
        if (colLo > 0) {
            colLo -= 1;
        }
        if (colHi < static_cast<int32_t>(kCellsPerSide - 1)) {
            colHi += 1;
        }
        cursorRow = row;
        /* the 32 dwords from +0x30 (ringCount and unnamed50) are cleared */
        uint32_t *const words = reinterpret_cast<uint32_t *>(&ringCount[0]);
        for (uint32_t i = 0; i < 0x20; ++i) {
            words[i] = 0;
        }
        if (colLo <= colHi) {
            const uintptr_t cell = (static_cast<uintptr_t>(static_cast<uint32_t>(row)) << 6) + static_cast<uintptr_t>(static_cast<uint32_t>(colLo));
            int32_t count = colHi - colLo + 1;
            uint16_t *cellWord = &cellHead[0][0] + cell;
            const uint32_t now = tick;
            do {
                uint32_t idx = *cellWord;
                while (idx != 0) {
                    Entry &entry = entries[idx];
                    const uint32_t next = entry.next;
                    const int32_t diff = static_cast<int32_t>(now - static_cast<uint32_t>(entry.startTick));
                    if (diff >= 0) {
                        if (diff >= entry.lifetime) {
                            UnlinkEntry(static_cast<int32_t>(idx));
                            FreeEntry(static_cast<int32_t>(idx));
                        } else {
                            if (entry.soundId != 0) {
                                const uint8_t flag = entry.soundId;
                                entry.soundId = 0;
                                if (diff == 0) {
                                    resources::CSoundManager *const sound = resources::CSoundManager::Current();
                                    sound->PlaySoundFXAt(flag, entry.x, entry.y, 0);
                                }
                            }
                            if (entry.id == 0) {
                                UnlinkEntry(static_cast<int32_t>(idx));
                                FreeEntry(static_cast<int32_t>(idx));
                            } else {
                                const uint32_t group = static_cast<uint32_t>(entry.y) & kRingGroupMask;
                                const uint32_t c = ringCount[group];
                                if (c < kRingGroupCapacity) {
                                    ringCount[group] = static_cast<uint16_t>(c + 1);
                                    ring[group][c] = static_cast<uint16_t>(idx);
                                }
                            }
                        }
                    }
                    idx = next;
                }
                ++cellWord;
                count -= 1;
            } while (count != 0);
        }
    }

    cursorPos = pos;
    ringPos = 0;
    return CallPopRing();
}

/* 0x4A3AB0 (see the header): moves a kind-8 entry to frame id 'frame' and updates the two frame counters */
void CEffects::SetEntryFrame(int32_t index, int32_t frame)
{
    if (index == 0 || static_cast<uint32_t>(frame) >= kFrameTableLimit) {
        return;
    }
    Entry &entry = entries[static_cast<uint32_t>(index)];
    if (entry.kind != kKindFrame) {
        return;
    }
    const uint32_t oldFrame = entry.id;
    if (oldFrame < kFrameCountersMax) {
        frameCounts[oldFrame] -= (frameCounts[oldFrame] > 0) ? 1 : 0;
    }
    frameCounts[frame] += 1;
    entry.id = static_cast<uint8_t>(frame);
    const uint32_t frames = ResourceFrameCount(static_cast<uint32_t>(frame));
    entry.frameTicks = 0;
    entry.frameCount = static_cast<uint8_t>(frames);
}

/* 0x4A3A50 (see the header): takes the free-list head as a frame at (x, y); the frame counter of frame rises */
uint32_t CEffects::AddEntry(uint32_t frame, int32_t x, int32_t y)
{
    const uint32_t index = FreeListHead();
    if (index != 0) {
        UnlinkEntry(static_cast<int32_t>(index));
        entries[index].FillFrame(frame, x, y);
        LinkEntry(static_cast<int32_t>(index));
        if (frame < kFrameCountersMax) {
            frameCounts[frame] += 1;
        }
    }
    return index;
}

/* 0x4A3750 (see the header): a resource effect when the position is inside the bound and the free list is not empty */
int32_t CEffects::PlaceResourceEntry(int32_t resource, int32_t soundIdArgument, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag)
{
    const uint32_t bound = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (static_cast<uint32_t>(x) < bound && static_cast<uint32_t>(y) < bound) {
        const uint32_t index = FreeListHead();
        if (index != 0) {
            UnlinkEntry(static_cast<int32_t>(index));
            Entry &entry = entries[index];
            entry.FillResource(resource, static_cast<uint8_t>(soundIdArgument), x, y, tickOffset, frameOverride, static_cast<uint8_t>(flag));
            LinkEntry(static_cast<int32_t>(index));
            return AddTicks(entry.lifetime, tickOffset);
        }
    }
    return tickOffset != 0 ? tickOffset : 1;
}

/* 0x4A3960 (see the header): a settler effect when the job is not 0 and the free list is not empty */
int32_t CEffects::PlaceSettlerEntry(int32_t job, int32_t soundIdArgument, int32_t x, int32_t y, int32_t record, int32_t tickOffset)
{
    const uint32_t index = FreeListHead();
    if (job != 0 && index != 0) {
        UnlinkEntry(static_cast<int32_t>(index));
        Entry &entry = entries[index];
        entry.FillSettler(job, static_cast<uint8_t>(soundIdArgument), x, y, record, tickOffset);
        LinkEntry(static_cast<int32_t>(index));
        return AddTicks(entry.lifetime, tickOffset);
    }
    return tickOffset;
}

/* 0x4A3870 (see the header): a move from 'from' to 'to'; the tick is that of a PlaceResourceEntry of resource 0x14 at 'from' */
int32_t CEffects::PlaceMoveEntry(uint32_t from, uint32_t to, int32_t tickOffset)
{
    const int32_t x = static_cast<int32_t>(from & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(from) >> 16;
    const int32_t result = PlaceResourceEntry(static_cast<int32_t>(kPlaceMoveResource), 0, x, y, tickOffset, 0, 0);
    const uint32_t index = FreeListHead();
    if (index == 0) {
        return result;
    }
    UnlinkEntry(static_cast<int32_t>(index));
    Entry &entry = entries[index];
    entry.FillMove(from, to, result);
    LinkEntry(static_cast<int32_t>(index));
    return AddTicks(entry.lifetime, result);
}

/* 0x4A30D0 (see the header): the five limits, and the tick as of now */
void CEffects::SetLimits(int32_t firstLimit, int32_t secondLimit, int32_t thirdLimit, int32_t fourthLimit, int32_t fifthLimit)
{
    limits[0] = ClampLimit(firstLimit);
    limits[1] = ClampLimit(secondLimit);
    limits[2] = ClampLimit(thirdLimit);
    limits[3] = ClampLimit(fourthLimit);
    limits[4] = ClampLimit(fifthLimit);
    tick = static_cast<uint32_t>(CGameClock::Instance().GetTick());
    cursorPos = -1;
    cursorRow = -1;
    ringPos = 0;
}

/* 0x4A32D0 (see the header): takes the next entry of the ring group and draws it through its handler. A kind-0xB entry draws
   its partner first. The drawn entry's x and y go to 0x789C28 and 0x789C2C; the result is the record 0x789968. */
uint32_t CEffects::PopRing()
{
    const uint32_t group = static_cast<uint32_t>(cursorPos) & kRingGroupMask;
    const int32_t limit = static_cast<int32_t>(ringCount[group]);
    if (ringPos >= limit) {
        return 0;
    }
    const uint32_t index = ring[group][ringPos];
    ringPos += 1;
    CEffects::PopFlag32() = 1;
    CEffects::PopFlag31() = 0;

    Entry &entry = entries[index];
    if (entry.kind == kKindPartnered) {
        const uint32_t sub = static_cast<uint32_t>(entry.partnerOrScale);
        if (sub == 0 || sub >= kEntryCount) {
            return 0;
        }
        Entry &other = entries[sub];
        if (other.kind == kKindFree || other.kind == kKindPartnered) {
            return 0;
        }
        const int32_t otherAge = static_cast<int32_t>(tick - static_cast<uint32_t>(other.startTick));
        reinterpret_cast<DrawFn>(other.drawHandler)(&other, static_cast<void *>(CEffects::Output().record), otherAge);
        const int32_t age = static_cast<int32_t>(tick - static_cast<uint32_t>(entry.startTick));
        reinterpret_cast<DrawFn>(entry.drawHandler)(&entry, static_cast<void *>(CEffects::Output().record), age);
    } else {
        const int32_t age = static_cast<int32_t>(tick - static_cast<uint32_t>(entry.startTick));
        reinterpret_cast<DrawFn>(entry.drawHandler)(&entry, static_cast<void *>(CEffects::Output().record), age);
    }
#if S4R_PLAYER_MANACOPTERS
    /* not in the original: the selection mark of the player's manacopters, with their health as for ships. The record is reused and
       the renderer queues both for every effect, so they are set for each entry. */
    simulation::DrawRecord &record = *reinterpret_cast<simulation::DrawRecord *>(CEffects::Output().record);
    uint8_t healthFrame = 0;
    const bool selected = cheats::PlayerManacopters::IsSelectedBody(index, healthFrame);
    record.selectionMark = selected ? simulation::SelectionMark::Ship : simulation::SelectionMark::None;
    record.frame = selected ? healthFrame : 0;
#endif
    CEffects::PopPosX() = static_cast<uint32_t>(entry.x);
    CEffects::PopPosY() = static_cast<uint32_t>(entry.y);
    return reinterpret_cast<uintptr_t>(CEffects::Output().record);
}

/* 0x4A38F0 (see the header): fills the free-list head with the animal effect (Entry::Fill) */
int32_t CEffects::PlaceEntry(int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset)
{
    const uint32_t index = FreeListHead();
    if (index == 0) {
        return tickOffset;
    }
    UnlinkEntry(static_cast<int32_t>(index));
    Entry &entry = entries[index];
    entry.Fill(animalType, soundIdArgument, mapX, mapY, directionArgument, tickOffset);
    LinkEntry(static_cast<int32_t>(index));
    return AddTicks(entry.lifetime, tickOffset);
}

/* 0x4A33B0 (see the header): the load. The stream reads are the CMemStream slots: 3 (tag), 1 (ranges), 2 (a dword), 0 (bytes). */
void CC_STDCALL CEffects::Load(io::stream::CMemStream &stream)
{
    /* zeroed from limits (+0x0C) up to the cell heads (+0x20B0): 0x20A4 bytes, as the original's 0x829 dwords */
    __builtin_memset(reinterpret_cast<uint8_t *>(this) + offsetof(CEffects, limits), 0,
                     offsetof(CEffects, cellHead) - offsetof(CEffects, limits));
    cursorPos = -1;
    cursorRow = -1;
    stream.ReadDwordExpect(0x93465693u);
    stream.ReadIndex(1, 1);
    stream.ReadIndex(kEntryCount, kEntryCount);
    stream.ReadIndex(static_cast<uint32_t>(sizeof(Entry)), static_cast<uint32_t>(sizeof(Entry)));
    (void)stream.ReadDword(); /* the byte size of the entries: read and not kept */
    stream.Read(cellHead, 0x2100u);
    stream.Read(entries, kEntryCount * static_cast<uint32_t>(sizeof(Entry)));
    sweepCursor = 0;
    sweepTick = 0;
    __builtin_memset(frameCounts, 0, sizeof(frameCounts));
    __builtin_memset(&Output(), 0, sizeof(PopOutput));
    /* the entries from index 2 on (index 0 and 1 are not in the loop) */
    for (uint32_t index = 2; index < kEntryCount; ++index) {
        Entry &entry = entries[index];
        uint32_t kind = entry.kind;
        if (kind > 0xBu) {
            kind = 1;
        }
        entry.kind = static_cast<uint8_t>(kind);
        entry.drawHandler = DrawHandlerOfKind(kind);
        if (kind == kKindFrame && entry.id < kFrameCounterCount) {
            ++frameCounts[entry.id];
        }
    }
    stream.ReadDwordExpect(0x56939346u);
}

/* 0x4A34A0 (see the header): the save. */
void CC_STDCALL CEffects::Save(io::stream::CMemStream &stream)
{
    const uint32_t now = static_cast<uint32_t>(CGameClock::Instance().GetTick());
    if (static_cast<uint32_t>(sweepTick) < now) {
        SweepEntries();
    }
    stream.WriteTag(0x93465693u);
    stream.WriteDword(1);
    stream.WriteDword(kEntryCount);
    stream.WriteDword(static_cast<uint32_t>(sizeof(Entry)));
    stream.WriteDword(kEntryCount * static_cast<uint32_t>(sizeof(Entry)));
    stream.WriteBytes(cellHead, 0x2100u);
    stream.WriteBytes(entries, kEntryCount * static_cast<uint32_t>(sizeof(Entry)));
    stream.WriteTag(0x56939346u);
}

/* 0x4A2EE0: the constructor. The engine call is its last store: SetEffectSystemInterfacePtr(this) on the engine (no null check
   in the original). The original's unwind action restores the base vtable, which the base destructor does. */
CEffects::CEffects()
{
    /* limits .. entryValues (0x0C .. 0x401B0) are cleared: the fields, cellHead, the 0x2100 bytes after it and the entries */
    __builtin_memset(reinterpret_cast<uint8_t *>(this) + offsetof(CEffects, limits), 0,
                     offsetof(CEffects, entryValues) - offsetof(CEffects, limits));
    cursorPos = -1;
    cursorRow = -1;
    for (int32_t &value : entryValues)
        value = -1;

    /* the entry free list: entry 1 is the sentinel, 2..0xFFF follow it; entry i links to i - 1 and i + 1, the last has next 0 */
    entries[1].prev = 0;
    entries[1].next = 2;
    entries[2].prev = 1;
    entries[2].next = 3;
    for (uint32_t index = 3; index < kEntryCount - 1; ++index) {
        entries[index].prev = static_cast<uint16_t>(index - 1);
        entries[index].next = static_cast<uint16_t>(index + 1);
    }
    entries[kEntryCount - 1].prev = static_cast<uint16_t>(kEntryCount - 2);
    entries[kEntryCount - 1].next = 0;

    sweepCursor = 0;
    sweepTick = 0;
    __builtin_memset(frameCounts, 0, sizeof(frameCounts));
    __builtin_memset(&Output(), 0, sizeof(PopOutput));

    engine::IGfxEngine::Current()->SetEffectSystemInterfacePtr(this);
}

/* 0x4A2E80 (cdecl, no arguments, plain ret): new CEffects. The block of sizeof(CEffects) (0x44388) bytes comes from operator new
   (0x5B0242); a null block gives null and the constructor does not run. The constructor 0x4A2EE0 returns its object in eax,
   which is the result. Its unwind action (0x5B61D0) frees the block when the constructor throws; UnwindGuard does that. */
CEffects *CEffects::Create()
{
    void *const block = game_new(sizeof(CEffects));
    if (block == nullptr)
        return nullptr;
    msvc6::UnwindGuard onThrow([&] { game_delete(block); });
    CEffects *const object = ::new (block) CEffects;
    onThrow.Dismiss();
    return object;
}

} /* namespace game */

/* ---- the hook thunks: each calls the member of the same name; the global scope keeps the names kHooks[] uses ---- */

game::CEffects *S4R_CEffects_Create(void)
{
    game::CEffects *const r = game::CEffects::Create();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4A2EE0 (thiscall, no arguments, ret 0; eax result: this): the constructor */
game::CEffects *CC_THISCALL S4R_CEffects_Construct(game::CEffects *self)
{
    game::CEffects *const result = ::new (self) game::CEffects;
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_ReadFrameCount(game::CEffects *self, int32_t index)
{
    const int32_t result = self->CEffects::ReadFrameCount(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_ReadEntryValue(game::CEffects *self, int32_t index)
{
    const int32_t result = self->CEffects::ReadEntryValue(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CEffects_WriteEntryValue(game::CEffects *self, int32_t index, int32_t value)
{
    self->CEffects::WriteEntryValue(index, value);
    S4R_NO_TAIL_JUMP();
}

uint8_t CC_THISCALL S4R_CEffects_GetEntryDirection(game::CEffects *self, int32_t index)
{
    const uint8_t result = self->CEffects::GetEntryDirection(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CEffects_SetEntryScale(game::CEffects *self, int32_t index, int32_t value)
{
    self->CEffects::SetEntryScale(index, value);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_SetEntryDirection(game::CEffects *self, int32_t index, int32_t value)
{
    self->CEffects::SetEntryDirection(index, value);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_LinkEntry(game::CEffects *self, int32_t index)
{
    self->LinkEntry(index);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_UnlinkEntry(game::CEffects *self, int32_t index)
{
    self->UnlinkEntry(index);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CEffects_RefillEntry(game::CEffects *self, int32_t index, int32_t targetX, int32_t targetY, uint32_t flag)
{
    const int32_t result = self->CEffects::RefillEntry(index, targetX, targetY, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_FillFromFreeHead(game::CEffects *self, uint32_t newId, uint32_t index, uint32_t flag)
{
    const int32_t result = self->CEffects::FillFromFreeHead(newId, index, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_FillFreeHeadSpan(game::CEffects *self, uint32_t fillArgument1, uint32_t fillArgument2, uint32_t fillArgument3, uint32_t addedTicks, uint32_t fillArgument5, uint32_t fillArgument6)
{
    const int32_t result = self->CEffects::FillFreeHeadSpan(fillArgument1, fillArgument2, fillArgument3, addedTicks, fillArgument5, fillArgument6);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CEffects_SetPartnerPair(game::CEffects *self, uint32_t index, int32_t pairScreenX, int32_t pairScreenY)
{
    self->CEffects::SetPartnerPair(index, pairScreenX, pairScreenY);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_RefillFromPartner(game::CEffects *self, uint32_t index)
{
    self->CEffects::RefillFromPartner(index);
    S4R_NO_TAIL_JUMP();
}

uint8_t CC_THISCALL S4R_CEffects_TakePartnerFlag(game::CEffects *self, uint32_t index)
{
    const uint8_t result = self->CEffects::TakePartnerFlag(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CEffects_SweepEntries(game::CEffects *self)
{
    self->SweepEntries();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_SweepCellsFromCursor(game::CEffects *self)
{
    self->CEffects::SweepCellsFromCursor();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_ReleaseMember(game::CEffects *self)
{
    if (self != nullptr) {
        self->CEffects::ReleaseMember();
    }
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_FreeEntry(game::CEffects *self, int32_t index)
{
    self->FreeEntry(index);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_ReleaseEntry(game::CEffects *self, int32_t index)
{
    self->CEffects::ReleaseEntry(index);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_Entry_Fill(game::CEffects::Entry *self, int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset)
{
    self->Fill(animalType, soundIdArgument, mapX, mapY, directionArgument, tickOffset);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_Entry_CopyFrom(game::CEffects::Entry *self, const game::CEffects::Entry *src)
{
    self->CopyFrom(src);
    S4R_NO_TAIL_JUMP();
}

void CC_FASTCALL S4R_CEffects_Entry_FillImageFrame(game::CEffects::Entry *self, void *out, uint32_t arg)
{
    self->FillImageFrame(out, arg);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_Entry_FillFromSource(game::CEffects::Entry *self, uint32_t id, uint32_t index, const game::CEffects::Entry *src, uint32_t flag)
{
    self->FillFromSource(id, index, src, flag);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_Entry_FillResource(game::CEffects::Entry *self, int32_t resource, uint8_t sound, int32_t mapX, int32_t mapY, int32_t tickOffset, int32_t frameOverride, uint8_t flag)
{
    self->FillResource(resource, sound, mapX, mapY, tickOffset, frameOverride, flag);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_Entry_FillSettler(game::CEffects::Entry *self, int32_t job, uint8_t sound, int32_t mapX, int32_t mapY, int32_t record, int32_t tickOffset)
{
    self->FillSettler(job, sound, mapX, mapY, record, tickOffset);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_Entry_FillMove(game::CEffects::Entry *self, uint32_t from, uint32_t to, int32_t tickOffset)
{
    self->FillMove(from, to, tickOffset);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CEffects_PlaceEntry(game::CEffects *self, int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset)
{
    const int32_t result = self->CEffects::PlaceEntry(animalType, soundIdArgument, mapX, mapY, directionArgument, tickOffset);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_PlaceResourceEntry(game::CEffects *self, int32_t resource, int32_t soundIdArgument, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag)
{
    const int32_t result = self->CEffects::PlaceResourceEntry(resource, soundIdArgument, x, y, tickOffset, frameOverride, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_PlaceSettlerEntry(game::CEffects *self, int32_t job, int32_t soundIdArgument, int32_t x, int32_t y, int32_t record, int32_t tickOffset)
{
    const int32_t result = self->CEffects::PlaceSettlerEntry(job, soundIdArgument, x, y, record, tickOffset);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_PlaceMoveEntry(game::CEffects *self, uint32_t from, uint32_t to, int32_t tickOffset)
{
    const int32_t result = self->CEffects::PlaceMoveEntry(from, to, tickOffset);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CEffects_SetLimits(game::CEffects *self, int32_t firstLimit, int32_t secondLimit, int32_t thirdLimit, int32_t fourthLimit, int32_t fifthLimit)
{
    self->CEffects::SetLimits(firstLimit, secondLimit, thirdLimit, fourthLimit, fifthLimit);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_CEffects_PopRing(game::CEffects *self)
{
    const uint32_t r = self->CEffects::PopRing();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

int32_t CC_THISCALL S4R_CEffects_ReturnZero(game::CEffects *self, int32_t arg)
{
    const int32_t r = self->CEffects::ReturnZero(arg);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CEffects_SampleEntry(game::CEffects *self, int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d)
{
    self->CEffects::SampleEntry(index, a, b, c, d);
    /* not a tail call: a jump at the end would hide this slot's ret 0x14 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_CEffects_UpdateCells(game::CEffects *self, int32_t pos)
{
    return self->CEffects::UpdateCells(pos);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_SetEntryFrame(game::CEffects *self, int32_t index, int32_t frame)
{
    self->CEffects::SetEntryFrame(index, frame);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEffects_Entry_FillFrame(game::CEffects::Entry *self, uint32_t frame, int32_t mapX, int32_t mapY)
{
    self->FillFrame(frame, mapX, mapY);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CEffects_Entry_SetTarget(game::CEffects::Entry *self, int32_t mapX, int32_t mapY, uint32_t flag)
{
    const int32_t result = self->SetTarget(mapX, mapY, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_STDCALL S4R_CEffects_Entry_DirectionCode(float a, float b)
{
    const uint32_t result = game::CEffects::Entry::DirectionCode(a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4A22C0 (thiscall, six stack arguments, ret 0x18; eax: the kind): thunk to Entry::FillFromRecord */
uint32_t CC_THISCALL S4R_CEffects_Entry_FillFromRecord(game::CEffects::Entry *self, uint32_t recordIndex, uint32_t fromPoint, uint32_t toPoint, int32_t tickOffset, int32_t offsetX, int32_t offsetY)
{
    const uint32_t result = self->FillFromRecord(recordIndex, fromPoint, toPoint, tickOffset, offsetX, offsetY);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_FASTCALL S4R_IntegerSqrt(uint32_t value)
{
    const uint32_t result = game::IntegerSqrt(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CEffects_AddEntry(game::CEffects *self, uint32_t frame, int32_t x, int32_t y)
{
    const uint32_t r = self->CEffects::AddEntry(frame, x, y);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4A3060 (the destructor body; thiscall on the CBBObject base, object + 8; ret 0): the graphics engine gives the object up
   (IGfxEngine::SetEffectSystemInterfacePtr, stdcall, the IAT slot 0x5C11F8, the engine as this and null as the argument).
   The original's EH frame is cleanup-only and is not reproduced. */
game::CEffects::~CEffects()
{
    engine::IGfxEngine *const engine = engine::IGfxEngine::Current();
    if (engine != nullptr)
        engine->SetEffectSystemInterfacePtr(nullptr);
}

void CC_THISCALL S4R_CEffects_DestroySecondaryBody(void *secondary)
{
    static_cast<game::CEffects *>(static_cast<util::CBBObject *>(secondary))->game::CEffects::~CEffects();
    S4R_NO_TAIL_JUMP();
}

/* 0x4A3030 (thiscall, one stack argument: the flags; ret 4): the scalar deleting destructor, entered with the CBBObject base
   (object + 8). The destructor body 0x4A3060 runs; with bit 0 of the flags the object is freed through 0x5AFEF6, and the
   object is returned. */
void *CC_THISCALL S4R_CEffects_SecondaryScalarDeleting(void *self, uint32_t flags)
{
    game::CEffects *const object = static_cast<game::CEffects *>(static_cast<util::CBBObject *>(self));
    object->game::CEffects::~CEffects();
    if ((flags & 1u) != 0)
        game_delete(object);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return object;
}

/* 0x4A33B0 (stdcall, the secondary base at object + 4 and the stream; ret 8): the listing's this is object + 4 */
void CC_STDCALL S4R_CEffects_SecondaryLoad(void *self, io::stream::CMemStream *stream)
{
    static_cast<game::CEffects *>(static_cast<io::ISaveChunkObject *>(self))->game::CEffects::Load(*stream);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4A34A0 (stdcall, the secondary base at object + 4 and the stream; ret 8) */
void CC_STDCALL S4R_CEffects_SecondarySave(void *self, io::stream::CMemStream *stream)
{
    static_cast<game::CEffects *>(static_cast<io::ISaveChunkObject *>(self))->game::CEffects::Save(*stream);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
