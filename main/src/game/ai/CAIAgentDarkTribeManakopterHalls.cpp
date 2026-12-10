/*
 * CAIAgentDarkTribeManakopterHalls.cpp - CAIAgentDarkTribeManakopterHalls (CAIAgentDarkTribeManakopterHalls.hpp), the
 * manakopter halls agent of the Dark Tribe's AI (vtable 0x5F71A8). Rebuilt: the deleting destructor (0x5114F0), the body
 * (0x511510), Load (slot 3, 0x505320) and Save (slot 4, 0x505370). The constructor is inline in 0x511040 (original).
 */
#include "s4.h"
#include "game/ai/AIStreamCalls.hpp"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentDarkTribeManakopterHalls.hpp"

using game::ai::CAIAgent;
using game::ai::CAIAgentDarkTribeManakopterHalls;
using game::ai::stream::StreamReadDword;
using game::ai::stream::StreamReadIndex;
using game::ai::stream::StreamReadDwordExpect;
using game::ai::stream::StreamWriteDword;
using game::ai::stream::StreamWriteTag;

/* the tags of the halls part, after the base's part (the original's values) */
#define AI_DT_HALLS_TAG_BEGIN  0xA59F1003u   /* before the version (1) */
#define AI_DT_HALLS_TAG_VALUE  0xA59F1005u   /* before the one dword */
#define AI_DT_HALLS_TAG_END    0xA59F1004u   /* the end of the part */

/* 0x511510 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_DtorBody(CAIAgentDarkTribeManakopterHalls *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x5114F0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeManakopterHalls *CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_DeletingDtor(CAIAgentDarkTribeManakopterHalls *self, uint32_t flags)
{
    S4R_CAIAgentDarkTribeManakopterHalls_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}

/* 0x505320 (ret 8): slot 3, the load (stdcall: the agent, the stream). The original reads the tag 0xA59F1003, the version
   (1, min 1, max 1), the base's part (0x503110), the tag 0xA59F1005, one dword into +0x28 and the tag 0xA59F1004. */
void CC_STDCALL S4R_CAIAgentDarkTribeManakopterHalls_Load(CAIAgentDarkTribeManakopterHalls *self, void *stream)
{
    StreamReadDwordExpect(stream, AI_DT_HALLS_TAG_BEGIN);
    StreamReadIndex(stream, 1, 1);
    S4R_CAIAgent_Load(self, stream);
    StreamReadDwordExpect(stream, AI_DT_HALLS_TAG_VALUE);
    self->value = StreamReadDword(stream);
    StreamReadDwordExpect(stream, AI_DT_HALLS_TAG_END);
}

/* 0x505370 (ret 8): slot 4, the save (stdcall: the agent, the stream). Writes the tag 0xA59F1003, the version 1, the base's
   part (0x503160), the tag 0xA59F1005, the dword of +0x28 and the tag 0xA59F1004. */
void CC_STDCALL S4R_CAIAgentDarkTribeManakopterHalls_Save(CAIAgentDarkTribeManakopterHalls *self, void *stream)
{
    StreamWriteTag(stream, AI_DT_HALLS_TAG_BEGIN);
    StreamWriteDword(stream, 1);
    S4R_CAIAgent_Save(self, stream);
    StreamWriteTag(stream, AI_DT_HALLS_TAG_VALUE);
    StreamWriteDword(stream, self->value);
    StreamWriteTag(stream, AI_DT_HALLS_TAG_END);
}
