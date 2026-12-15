/*
 * CAIMain_Save.cpp - the save (vtable slot 1, 0x50B320) and the load (vtable slot 0, 0x50B240) of the AI manager
 * (CAIMain.hpp). Both are stdcall with `ret 8`: the first stack argument is the manager (this), the second the
 * stream (io::stream::CMemStream).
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
#include "game/ai/CAIAreaTable.hpp"
#include "game/ai/CAIEvaluationTable.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "io/stream/CMemStream.hpp"

using game::ai::CAIMain;
using io::stream::CMemStream;

#define g_aiSaveValue  GAME_VAR(uint32_t, 0x007D8940)  /* the value written by the save after the version (read by the load, not traced) */
#define g_aiSaveCount  GAME_VAR(int, 0x008076D0)       /* the number of players the save writes (the loop runs 1..count) */


#define AI_SAVE_VERSION_NONE   0xA5901000u   /* the version id of an empty AI part: nothing more is read */
#define AI_SAVE_VERSION        0xA5901002u   /* the version id this save writes */
#define AI_SAVE_TAG_PLAYERS    0xA5901030u   /* written before the player count */
#define AI_SAVE_TAG_END        0xA5901001u   /* the end tag of the part */

#define AI_EXC_INFO            ((const void *)0x0060C650)  /* CBBException's throw info */

/* original helpers (addresses; the stack cleanup from tools\rets.py) */
#define ORIG_EXC_CONSTRUCT       ((void (CC_THISCALL *)(void *))0x00404200)               /* ret 0: builds the exception object */
#define ORIG_EXC_THROW           ((void (CC_CDECL *)(void *, const void *))0x005B0280)     /* _CxxThrowException */

/* the overflow-style error of the original: the exception object is built by 0x404200 and thrown with CBBException's
   throw info (0x60C650); the same pattern as io/stream/CMemStream.cpp */
static __attribute__((noinline)) void ThrowAiLoadError()
{
    unsigned char ex[0x100];
    ORIG_EXC_CONSTRUCT(ex);
    ORIG_EXC_THROW(ex, AI_EXC_INFO);
}

namespace game::ai {

/* 0x50B240 (ret 8): slot 0, the load. Start (slot 3) runs before the version is read, as the original does. */
void CAIMain::Load(CMemStream &stream)
{
    ((void (CC_THISCALL *)(void *))VFUNC(this, 3))(this);      /* Start, through the vtable (slot 3) */
    CAIEvaluationTable::Instance().EvaluateAll();

    uint32_t version = stream.ReadDword();
    if (version != AI_SAVE_VERSION_NONE) {
        if (version != AI_SAVE_VERSION)
            ThrowAiLoadError();
        if (stream.ReadIndex(1, 1) >= 1)
            g_aiSaveValue = stream.ReadDword();
    }

    CAIAreaTable::Instance().Load(stream);
    CAIPlayerSlotTable::Instance().Load(stream);
    stream.ReadDwordExpect(AI_SAVE_TAG_PLAYERS);

    int count = g_aiSaveCount;
    stream.ReadIndex((uint32_t)count, (uint32_t)count);   /* the player count, checked against the game */
    int player = (int)stream.ReadIndex(1, (uint32_t)count + 1);
    while (player <= count) {
        CreatePlayer(player, &stream);
        player = (int)stream.ReadIndex((uint32_t)player + 1, (uint32_t)count + 1);
    }
    stream.ReadDwordExpect(AI_SAVE_TAG_END);
}

/* 0x50B320 (ret 8): slot 1, the save. The order and the tags are those of the original (see the file comment). */
void CAIMain::Save(CMemStream &stream)
{
    stream.WriteTag(AI_SAVE_VERSION);
    stream << 1;
    stream << g_aiSaveValue;
    CAIAreaTable::Instance().Save(stream);
    CAIPlayerSlotTable::Instance().Save(stream);
    stream.WriteTag(AI_SAVE_TAG_PLAYERS);

    int count = g_aiSaveCount;
    stream << (uint32_t)count;
    for (int player = 1; player <= count; player++) {
        void *obj = this->players[player];
        if (!obj)
            continue;
        stream << (uint32_t)player;
        /* the player object's save: slot 1 of its sub-object at +4, stdcall (the sub-object, the stream) */
        void *sub = (char *)obj + 4;
        ((void (CC_STDCALL *)(void *, CMemStream *))VFUNC(sub, 1))(sub, &stream);
    }
    stream << (uint32_t)count + 1;
    stream.WriteTag(AI_SAVE_TAG_END);
}

} /* namespace game::ai */

/* 0x50B240: thunk to CAIMain::Load */
void CC_STDCALL S4R_CAIMain_Load(CAIMain *self, CMemStream *stream)
{
    self->Load(*stream);
}

/* 0x50B320: thunk to CAIMain::Save */
void CC_STDCALL S4R_CAIMain_Save(CAIMain *self, CMemStream *stream)
{
    self->Save(*stream);
}
