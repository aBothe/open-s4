/* game/simulation/ObjectIdList.hpp - two walks over a VC6 std::list of object ids (msvc6_list.h layout: head sentinel at +4, size at +8; a node
   holds next at +0, prev at +4 and the object id word at +8). The owner class is not named yet, so the list is taken as void *. */
#pragma once

#include "msvc6.h"
#include "io/stream/TextWriter.hpp"

namespace game::simulation {

/* 0x47A240 (thiscall, one argument; ret 4): for each node in order, the object of its id (CObjectList) gets its virtual slot 20
   (+0x50) called with the argument. There is no null check on the object (the original dereferences it). */
void NotifyObjectIdsSlot20(void *list, uint32_t arg);

/* 0x47A160 (thiscall, no arguments; ret 0): for each node in order, the object of its id (zero when the id is not positive)
   gets its virtual slot 17 (+0x44) called with (0, 0) when the object is not null; then every node is unlinked and freed
   (game_delete) and the size is decremented per node. */
void NotifyObjectIdsAndClear(void *list);

/* 0x47A480 (thiscall, one argument: the stream; ret 4): ' ' 1 ' ', then ' ' size ' ' (the list's size, unsigned), then ' ' id ' ' for
   each node in order (the id is the word +8 of the node). */
void WriteObjectIds(void *list, io::stream::TextWriter &stream);

}

CC_THISCALL void S4R_NotifyObjectIdsSlot20(void *self, uint32_t arg);
CC_THISCALL void S4R_NotifyObjectIdsAndClear(void *self);
CC_THISCALL void S4R_WriteObjectIds(void *self, io::stream::TextWriter *stream);
