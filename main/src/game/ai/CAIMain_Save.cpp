/*
 * CAIMain_Save.cpp - the save (vtable slot 1, 0x50B320) and the load (vtable slot 0, 0x50B240) of the AI manager
 * (CAIMain.hpp). Both are stdcall with `ret 8`: the first stack argument is the manager (this), the second the
 * stream (io::stream::CMemStream, its vtable slots: 2 ReadDword, 1 ReadIndex, 3 ReadDwordExpect, 5 and 6 WriteDword).
 *
 * The text of the format, in order (the save keeps this exactly):
 *   save: 0xA5901002, 1, the value g_aiSaveValue, the sub-object 0x7D8C90 (0x50ACA0), the object 0x805F48 (0x50F630),
 *         0xA5901030, the player count g_aiSaveCount, then for each player 1..count with an AI object: its index and
 *         the player object's save (its sub-object at +4, slot 1), then count + 1 and 0xA5901001.
 *   load: Start (slot 3) first, the 0x7D8978 part (0x50AAA0), the version id (0xA5901000: nothing more; 0xA5901002:
 *         a count of one and the value g_aiSaveValue; anything else throws CBBException), the 0x7D8C90 part (0x50AC50)
 *         and the 0x805F48 part (0x50F5B0), then the player indices (the creator 0x50AF80 for each) up to count + 1,
 *         and the 0xA5901001 end tag.
 * Both sides use the same call order as the original, so the bytes of the save do not change.
 */
#include "s4.h"
#include "game/ai/CAIMain.hpp"

using game::ai::CAIMain;

#define g_aiSaveValue  GAME_VAR(uint32_t, 0x007D8940)  /* the value written by the save after the version (read by the load, not traced) */
#define g_aiSaveCount  GAME_VAR(int, 0x008076D0)       /* the number of players the save writes (the loop runs 1..count) */

#define AI_OBJ_7D8978 ((void *)0x007D8978)
#define AI_OBJ_7D8C90 ((void *)0x007D8C90)
#define AI_OBJ_805F48 ((void *)0x00805F48)

#define AI_SAVE_VERSION_NONE   0xA5901000u   /* the version id of an empty AI part: nothing more is read */
#define AI_SAVE_VERSION        0xA5901002u   /* the version id this save writes */
#define AI_SAVE_TAG_PLAYERS    0xA5901030u   /* written before the player count */
#define AI_SAVE_TAG_END        0xA5901001u   /* the end tag of the part */

#define AI_EXC_INFO            ((const void *)0x0060C650)  /* CBBException's throw info */

/* original helpers (addresses; the stack cleanup from tools\rets.py) */
#define FUN_0050AAA0_Init7D8978  ((void (CC_THISCALL *)(void *))0x0050AAA0)              /* ret 0 (the load's first part) */
#define FUN_0050ACA0_Save7D8C90  ((void (CC_THISCALL *)(void *, void *))0x0050ACA0)      /* ret 4: (object, stream) */
#define FUN_0050AC50_Load7D8C90  ((void (CC_THISCALL *)(void *, void *))0x0050AC50)      /* ret 4: (object, stream) */
#define FUN_0050F630_Save805F48  ((void (CC_THISCALL *)(void *, void *))0x0050F630)      /* ret 4: (object, stream) */
#define FUN_0050F5B0_Load805F48  ((void (CC_THISCALL *)(void *, void *))0x0050F5B0)      /* ret 4: (object, stream) */
#define ORIG_EXC_CONSTRUCT       ((void (CC_THISCALL *)(void *))0x00404200)               /* ret 0: builds the exception object */
#define ORIG_EXC_THROW           ((void (CC_CDECL *)(void *, const void *))0x005B0280)     /* _CxxThrowException */

/* the stream's virtual slots (CMemStream: io/stream/CMemStream.hpp) */
static inline uint32_t StreamReadDword(void *s)
{
    return ((uint32_t (CC_STDCALL *)(void *))VFUNC(s, 2))(s);
}

static inline uint32_t StreamReadIndex(void *s, uint32_t minValue, uint32_t maxValue)
{
    return ((uint32_t (CC_STDCALL *)(void *, uint32_t, uint32_t))VFUNC(s, 1))(s, minValue, maxValue);
}

static inline void StreamReadDwordExpect(void *s, uint32_t expected)
{
    ((void (CC_STDCALL *)(void *, uint32_t))VFUNC(s, 3))(s, expected);
}

static inline void StreamWriteDword(void *s, uint32_t v)
{
    ((void (CC_STDCALL *)(void *, uint32_t))VFUNC(s, 5))(s, v);
}

static inline void StreamWriteTag(void *s, uint32_t v)
{
    ((void (CC_STDCALL *)(void *, uint32_t))VFUNC(s, 6))(s, v);
}

/* the overflow-style error of the original: the exception object is built by 0x404200 and thrown with CBBException's
   throw info (0x60C650); the same pattern as io/stream/CMemStream.cpp */
static __attribute__((noinline)) void ThrowAiLoadError()
{
    unsigned char ex[0x100];
    ORIG_EXC_CONSTRUCT(ex);
    ORIG_EXC_THROW(ex, AI_EXC_INFO);
}

/* 0x50B240 (ret 8): slot 0, the load. Start (slot 3) runs before the version is read, as the original does. */
void CC_STDCALL S4R_CAIMain_Load(CAIMain *self, void *stream)
{
    ((void (CC_THISCALL *)(void *))VFUNC(self, 3))(self);      /* Start, through the vtable (slot 3) */
    FUN_0050AAA0_Init7D8978(AI_OBJ_7D8978);

    uint32_t version = StreamReadDword(stream);
    if (version != AI_SAVE_VERSION_NONE) {
        if (version != AI_SAVE_VERSION)
            ThrowAiLoadError();
        if (StreamReadIndex(stream, 1, 1) >= 1)
            g_aiSaveValue = StreamReadDword(stream);
    }

    FUN_0050AC50_Load7D8C90(AI_OBJ_7D8C90, stream);
    FUN_0050F5B0_Load805F48(AI_OBJ_805F48, stream);
    StreamReadDwordExpect(stream, AI_SAVE_TAG_PLAYERS);

    int count = g_aiSaveCount;
    StreamReadIndex(stream, (uint32_t)count, (uint32_t)count);   /* the player count, checked against the game */
    int player = (int)StreamReadIndex(stream, 1, (uint32_t)count + 1);
    while (player <= count) {
        S4R_CAIMain_CreatePlayer(self, player, stream);
        player = (int)StreamReadIndex(stream, (uint32_t)player + 1, (uint32_t)count + 1);
    }
    StreamReadDwordExpect(stream, AI_SAVE_TAG_END);
}

/* 0x50B320 (ret 8): slot 1, the save. The order and the tags are those of the original (see the file comment). */
void CC_STDCALL S4R_CAIMain_Save(CAIMain *self, void *stream)
{
    StreamWriteTag(stream, AI_SAVE_VERSION);
    StreamWriteDword(stream, 1);
    StreamWriteDword(stream, g_aiSaveValue);
    FUN_0050ACA0_Save7D8C90(AI_OBJ_7D8C90, stream);
    FUN_0050F630_Save805F48(AI_OBJ_805F48, stream);
    StreamWriteTag(stream, AI_SAVE_TAG_PLAYERS);

    int count = g_aiSaveCount;
    StreamWriteDword(stream, (uint32_t)count);
    for (int player = 1; player <= count; player++) {
        void *obj = self->players[player];
        if (!obj)
            continue;
        StreamWriteDword(stream, (uint32_t)player);
        /* the player object's save: slot 1 of its sub-object at +4, stdcall (the sub-object, the stream) */
        void *sub = (char *)obj + 4;
        ((void (CC_STDCALL *)(void *, void *))VFUNC(sub, 1))(sub, stream);
    }
    StreamWriteDword(stream, (uint32_t)count + 1);
    StreamWriteTag(stream, AI_SAVE_TAG_END);
}
