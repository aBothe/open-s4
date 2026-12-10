/*
 * CAIAgentGlobalSuicideMission.cpp - CAIAgentGlobalSuicideMission (CAIAgentGlobalSuicideMission.hpp), the global suicide
 * mission agent (vtable 0x5F6940). Rebuilt: the deleting destructor (0x50CAC0), the body (0x50CAE0, a jump to the base
 * body), Load (slot 3, 0x506BE0) and Save (slot 4, 0x506C20). The constructor is inline in the owner's constructor
 * (0x50CA5D, original) and the tick (slot 1, 0x506A00) is not rebuilt yet.
 */
#include "s4.h"
#include "game/ai/AIStreamCalls.hpp"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentGlobalSuicideMission.hpp"

using game::ai::CAIAgent;
using game::ai::CAIAgentGlobalSuicideMission;
using game::ai::stream::StreamReadIndex;
using game::ai::stream::StreamReadDwordExpect;
using game::ai::stream::StreamWriteDword;
using game::ai::stream::StreamWriteTag;

/* the tags of the part (the original's values; the part has no field of its own) */
#define AI_GSUICIDE_TAG_BEGIN  0xA59F8000u   /* before the one-value index */
#define AI_GSUICIDE_TAG_MID    0xA59F8002u   /* after the base's part */
#define AI_GSUICIDE_TAG_END    0xA59F8001u   /* the end of the part */

/* 0x50CAE0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CC_THISCALL S4R_CAIAgentGlobalSuicideMission_DtorBody(CAIAgentGlobalSuicideMission *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x50CAC0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentGlobalSuicideMission *CC_THISCALL S4R_CAIAgentGlobalSuicideMission_DeletingDtor(CAIAgentGlobalSuicideMission *self, uint32_t flags)
{
    S4R_CAIAgentGlobalSuicideMission_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}

/* 0x506BE0 (ret 8): slot 3, the load (stdcall: the agent, the stream). The tag 0xA59F8000, the index (1, min 1, max 1),
   the base's part (0x503110), the tag 0xA59F8002 and the tag 0xA59F8001. */
void CC_STDCALL S4R_CAIAgentGlobalSuicideMission_Load(CAIAgentGlobalSuicideMission *self, void *stream)
{
    StreamReadDwordExpect(stream, AI_GSUICIDE_TAG_BEGIN);
    StreamReadIndex(stream, 1, 1);
    S4R_CAIAgent_Load(self, stream);
    StreamReadDwordExpect(stream, AI_GSUICIDE_TAG_MID);
    StreamReadDwordExpect(stream, AI_GSUICIDE_TAG_END);
}

/* 0x506C20 (ret 8): slot 4, the save (stdcall: the agent, the stream). The tag 0xA59F8000, the value 1, the base's part
   (0x503160), the tag 0xA59F8002 and the tag 0xA59F8001. */
void CC_STDCALL S4R_CAIAgentGlobalSuicideMission_Save(CAIAgentGlobalSuicideMission *self, void *stream)
{
    StreamWriteTag(stream, AI_GSUICIDE_TAG_BEGIN);
    StreamWriteDword(stream, 1);
    S4R_CAIAgent_Save(self, stream);
    StreamWriteTag(stream, AI_GSUICIDE_TAG_MID);
    StreamWriteTag(stream, AI_GSUICIDE_TAG_END);
}
