/* game/objects/ObjectIdList.hpp - a list of object ids: the walker of MovingEntity (this+0x54) and CCart (this+0x98) hold one.
   Layout: +4 the sentinel node, +8 the count (dword). A node: +0 next, +4 prev, +8 the id (word). The list has no class of its
   own in the original; the name is a guess from its job. */
#ifndef S4R_OBJECTIDLIST_HPP
#define S4R_OBJECTIDLIST_HPP

#include "msvc6.h"
#include "io/stream/TextReader.hpp"

namespace game::simulation {

class ObjectIdList {
public:
    struct Node {
        Node *next;  /* +0 */
        Node *prev;  /* +4 */
        uint16_t id; /* +8 */
    };

    uint32_t unused0; /* +0: not read by the list code */
    Node *sentinel;   /* +4 */
    uint32_t count;   /* +8 */

    /* 0x47A2F0 (thiscall, one argument: the id; ret 4): unlinks the first node with the id, frees it (0x5AFEF6, cdecl) and
       lowers the count. Always returns true (al = 1). */
    bool RemoveId(uint32_t id);

    /* 0x47A140 (thiscall, one argument: the id; ret 4): RemoveId(id), then virtual slot 17 (+0x44) of the object in the object
       table CObjectList[id] with two zero arguments. Called by the walker helper 0x46EC70 and by CCart::Step-side code. */
    void RemoveIdAndNotify(uint32_t id);

    /* 0x47A240 (thiscall, one argument: the value; ret 4): walks the list from the first node to the sentinel. For each node the
       object of its id (CObjectList) gets virtual slot 20 (+0x50) with the value as its one argument. Called by
       CManakopter::NotifyWalkers (the walker list at +0x54). The name is a guess from the walk. */
    void NotifyEach(uint32_t arg);

    /* 0x47A0E0 (thiscall, two stack arguments: the value, then the id; ret 8): appends a node with the id (the word +8) at
       the tail (the count goes up by one), then virtual slot 17 (+0x44) of the object at CObjectList[id] with (0, value). */
    void AppendIdAndNotify(uint32_t value, uint32_t id);

    /* 0x47A270 (thiscall, two stack arguments: the value, then the filter; ret 8): walks the list. For each node the object of
       its id (CObjectList) is passed to the filter's virtual slot 0 (thiscall, the object as its argument). When that returns
       true, the object's virtual slot 20 gets the value. The name is a guess from the walk. */
    void NotifyWhere(uint32_t value, void *filter);

    /* 0x47A1D0 (thiscall, no arguments; ret 0; no caller reads eax): walks the list from the first node to the sentinel (the
       sentinel is re-read on every step). The object of a node's id (id 0 gives none) that is not a pile (kind 0x10) gets virtual
       slot 17 with (0, 0); then the node is unlinked, freed (0x5AFEF6) and the count goes down by one. Nodes of piles and of
       missing objects stay. The name is a guess from the walk. */
    void RemoveNotPilesAndNotify();

    /* 0x47A340 (thiscall, one argument: the stream; ret 4; returns this): the load constructor of a list from a save. The
       byte +0 takes the low byte of the stream pointer (the allocator byte), a self-linked head node is allocated, then the
       version (a dword, must be 1, else the invalid-map exception), the count (a dword) and one word per node, appended at the
       tail. No caller reads eax. */
    ObjectIdList *Load(io::stream::TextReader &stream);
};

}

/* the hook entries (thiscall; ret 4) */
bool CC_THISCALL S4R_ObjectIdList_RemoveId(game::simulation::ObjectIdList *self, uint32_t id);
void CC_THISCALL S4R_ObjectIdList_RemoveIdAndNotify(game::simulation::ObjectIdList *self, uint32_t id);
void CC_THISCALL S4R_ObjectIdList_NotifyEach(game::simulation::ObjectIdList *self, uint32_t arg);
void CC_THISCALL S4R_ObjectIdList_AppendIdAndNotify(game::simulation::ObjectIdList *self, uint32_t value, uint32_t id);
void CC_THISCALL S4R_ObjectIdList_NotifyWhere(game::simulation::ObjectIdList *self, uint32_t value, void *filter);

CC_THISCALL void S4R_ObjectIdList_RemoveNotPilesAndNotify(game::simulation::ObjectIdList *self); /* 0x47A1D0 */
game::simulation::ObjectIdList *CC_THISCALL S4R_ObjectIdList_Load(game::simulation::ObjectIdList *self, void *stream); /* 0x47A340 (ret 4) */

#endif
