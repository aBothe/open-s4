/**
 * @file CEffectsDraw.cpp
 * @brief The draw handlers of the CEffects kinds (the table at 0x650070; PopRing calls them with ecx = the entry, edx = the
 *        record 0x789968 and one stack argument, the age; each ends with ret 4).
 *
 * Every handler is the original at its address (named in its comment). The record's floats are kept as float bit patterns
 * in the entry (screenX, screenY, targetScreenX, partnerOrScale are read as floats where the original does so). The original
 * computes in the x87 extended format; here the sums are done in double and rounded once to float, which can differ in the
 * last bit (display only).
 */

#include "msvc6.h"
#include "game/CEffects.hpp"
#include "resources/CGfxManager.hpp"

namespace game {

namespace {

/* the graphics manager object (the global at 0xA32A1C, read before each call as the original does) */
resources::CGfxManager *GfxManager()
{
    return resources::CGfxManager::Current();
}

/* a dword of an entry that the original reads as a float (the bit pattern) */
float AsFloat(int32_t bits)
{
    union {
        int32_t i;
        float f;
    } u;
    u.i = bits;
    return u.f;
}

/* the frame of the age: age % frameCount (the original's div by the byte at +6; frameCount is at least 1) */
uint32_t FrameOf(const CEffects::Entry &e, uint32_t age)
{
    return age % static_cast<uint32_t>(e.frameCount);
}

/* the screen position of a moving record: x = age * screenX + targetX, y = age * screenY + targetY (floats) */
void StoreLinearPosition(const CEffects::Entry &e, CEffects::PopOutput *o, int32_t age)
{
    const double t = static_cast<double>(age);
    reinterpret_cast<float &>(o->screenX) = static_cast<float>(t * AsFloat(e.screenX) + AsFloat(e.targetX));
    reinterpret_cast<float &>(o->screenY) = static_cast<float>(t * AsFloat(e.screenY) + AsFloat(e.targetY));
}

/* the screen offsets of an image, copied as they are (the integers targetX and targetY) */
void StoreTargetPosition(const CEffects::Entry &e, CEffects::PopOutput *o)
{
    o->screenX = e.targetX;
    o->screenY = e.targetY;
}

/* the arc of kinds 0x2BA0, 0x2CD0 and 0x2C70 (the kind is not named yet): x = age * screenX + targetX;
   y = age * age * k + age * screenY + targetY, where k is the float bit pattern of partnerOrScale (+0x30) */
void StoreArcPosition(const CEffects::Entry &e, CEffects::PopOutput *o, int32_t age)
{
    const double t = static_cast<double>(age);
    const double k = static_cast<double>(AsFloat(e.partnerOrScale));
    reinterpret_cast<float &>(o->screenX) = static_cast<float>(t * AsFloat(e.screenX) + AsFloat(e.targetX));
    const double y = t * t * k + t * AsFloat(e.screenY);
    reinterpret_cast<float &>(o->screenY) = static_cast<float>(y + AsFloat(e.targetY));
}

/* 0x4A29E0 (kind 6, move): the frame of the age is drawn by GfxGetResourceImage (the resource id, the direction, the frame);
   flag 0x80; the position is the moving one (StoreLinearPosition). */
void DrawMove(CEffects::Entry &e, CEffects::PopOutput *o, uint32_t age)
{
    S4R_GfxGetResourceImage(GfxManager(), reinterpret_cast<uintptr_t *>(o), e.id, e.direction, FrameOf(e, age));
    o->unknown2C8 = 0x80;
    StoreLinearPosition(e, o, static_cast<int32_t>(age));
}

/* 0x4A2A40 (kind 7, animal): GfxGetAnimalImage (the job is the id); flag 0x80; the target position is copied. */
void DrawAnimal(CEffects::Entry &e, CEffects::PopOutput *o, uint32_t age)
{
    S4R_GfxGetAnimalImage(GfxManager(), reinterpret_cast<uintptr_t *>(o), e.id, e.direction, FrameOf(e, age));
    o->unknown2C8 = 0x80;
    StoreTargetPosition(e, o);
}

/* 0x4A2B50 (kind 9, flagged image): GfxGetResourceImage with direction 0; flag 0x80, the target position, and the byte 0xC0
   at +0x2C9. */
void DrawFlaggedImage(CEffects::Entry &e, CEffects::PopOutput *o, uint32_t age)
{
    S4R_GfxGetResourceImage(GfxManager(), reinterpret_cast<uintptr_t *>(o), e.id, 0, FrameOf(e, age));
    o->unknown2C8 = 0x80;
    StoreTargetPosition(e, o);
    o->flag31 = 0xC0;
}

/* 0x4A2D40 (kind 0xB, partnered): the entry's flag byte is set to 1 (its low targetX byte); GfxGetResourceImage with the frame of
   the age; flag 0x80; the record's position is the entry's screen offset added to the position the image gave; byte 0xC0 at
   +0x2C9. */
void DrawPartnered(CEffects::Entry &e, CEffects::PopOutput *o, uint32_t age)
{
    e.PartnerFlag() = 1;
    S4R_GfxGetResourceImage(GfxManager(), reinterpret_cast<uintptr_t *>(o), e.id, e.direction, FrameOf(e, age));
    o->unknown2C8 = 0x80;
    reinterpret_cast<float &>(o->screenX) = AsFloat(e.screenX) + reinterpret_cast<float &>(o->screenX);
    reinterpret_cast<float &>(o->screenY) = AsFloat(e.screenY) + reinterpret_cast<float &>(o->screenY);
    o->flag31 = 0xC0;
}

/* 0x4A2C10 (kind 3, settler): GfxGetSettlerImage(out, race = directionCount, job = the job id's table value at 0x5D6E04,
   frame = age % frameCount, dir = 2); flag 1; the byte of the direction at +0x2CB; the target position is copied. */
void DrawSettler(CEffects::Entry &e, CEffects::PopOutput *o, uint32_t age)
{
    S4R_GfxGetSettlerImage(GfxManager(), reinterpret_cast<uintptr_t *>(o), e.directionCount, CEffects::JobIdAt(e.id),
                           FrameOf(e, age), 2);
    o->unknown2C8 = 1;
    o->unknown2CB[0] = e.direction;
    StoreTargetPosition(e, o);
}

/* 0x4A2BA0 and 0x4A2CD0 (the same body up to the flag; kind not named yet): the frame of the age by GfxGetResourceImage; flag 0x40;
   the arc. 0x4A2BA0 also writes 0xC0 at +0x2C9 (DrawArc); 0x4A2CD0 does not. */
void DrawArcFrame(CEffects::Entry &e, CEffects::PopOutput *o, uint32_t age)
{
    S4R_GfxGetResourceImage(GfxManager(), reinterpret_cast<uintptr_t *>(o), e.id, e.direction, FrameOf(e, age));
    o->unknown2C8 = 0x40;
    StoreArcPosition(e, o, static_cast<int32_t>(age));
}

/* 0x4A2BA0 (kind not named yet): DrawArcFrame, then the byte 0xC0 at +0x2C9. */
void DrawArc(CEffects::Entry &e, CEffects::PopOutput *o, uint32_t age)
{
    DrawArcFrame(e, o, age);
    o->flag31 = 0xC0;
}

/* 0x4A2C70 (the kind not named yet): as DrawArcFrame, but the frame is the entry's frameTicks (+7) without the modulo of the age. */
void DrawArcTicks(CEffects::Entry &e, CEffects::PopOutput *o, uint32_t age)
{
    S4R_GfxGetResourceImage(GfxManager(), reinterpret_cast<uintptr_t *>(o), e.id, e.direction, e.frameTicks);
    o->unknown2C8 = 0x40;
    StoreArcPosition(e, o, static_cast<int32_t>(age));
}

} /* namespace */

} /* namespace game */

/* The thunks of the draw handlers. The entry is in ecx, the record in edx, the age is the stack argument (the handler's ret 4).
   Each thunk has the address of the original in its comment. */

/* 0x4A29E0 */
void CC_FASTCALL S4R_CEffects_Draw_Move(game::CEffects::Entry *self, void *out, uint32_t age)
{
    game::DrawMove(*self, static_cast<game::CEffects::PopOutput *>(out), age);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2A40 */
void CC_FASTCALL S4R_CEffects_Draw_Animal(game::CEffects::Entry *self, void *out, uint32_t age)
{
    game::DrawAnimal(*self, static_cast<game::CEffects::PopOutput *>(out), age);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2B50 */
void CC_FASTCALL S4R_CEffects_Draw_FlaggedImage(game::CEffects::Entry *self, void *out, uint32_t age)
{
    game::DrawFlaggedImage(*self, static_cast<game::CEffects::PopOutput *>(out), age);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2D40 */
void CC_FASTCALL S4R_CEffects_Draw_Partnered(game::CEffects::Entry *self, void *out, uint32_t age)
{
    game::DrawPartnered(*self, static_cast<game::CEffects::PopOutput *>(out), age);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2C10 */
void CC_FASTCALL S4R_CEffects_Draw_Settler(game::CEffects::Entry *self, void *out, uint32_t age)
{
    game::DrawSettler(*self, static_cast<game::CEffects::PopOutput *>(out), age);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2BA0 */
void CC_FASTCALL S4R_CEffects_Draw_Arc(game::CEffects::Entry *self, void *out, uint32_t age)
{
    game::DrawArc(*self, static_cast<game::CEffects::PopOutput *>(out), age);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2CD0 (the same body as 0x4A2BA0) */
void CC_FASTCALL S4R_CEffects_Draw_ArcCopy(game::CEffects::Entry *self, void *out, uint32_t age)
{
    game::DrawArcFrame(*self, static_cast<game::CEffects::PopOutput *>(out), age);
    S4R_NO_TAIL_JUMP();
}

/* 0x4A2C70 */
void CC_FASTCALL S4R_CEffects_Draw_ArcTicks(game::CEffects::Entry *self, void *out, uint32_t age)
{
    game::DrawArcTicks(*self, static_cast<game::CEffects::PopOutput *>(out), age);
    S4R_NO_TAIL_JUMP();
}
