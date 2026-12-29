/**
 * @file CAIDarkTribeSectorAI.cpp
 * @brief CAIDarkTribeSectorAI (namespace game::ai): vtable 0x5F7178, derives from CAISectorAI; Load, Save and slots 0, 1, 4, 7 to 10 rebuilt.
 * @details
 *   Load (slot 5, 0x5116B0) and Save (slot 6, 0x511780), both stdcall (object, stream), ret 8. Each calls the CAISectorAI Load or Save
 *   on the same object (0x5101D0, 0x510270), then eight embedded sub-objects at +0x108, +0x14C, +0x174, +0x19C, +0x1C4, +0x214, +0x1EC,
 *   +0x240: Load through vtable slot 3, Save through slot 4. Tags 0xA5921000, 0xA5920002, 0xA5921001. The inheritance is inferred.
 *   Slot 0 (0x510410, static: it does not use this): a non-null object gets vtable slot 4 called with the argument 1.
 *   Slot 1 (0x511A90, stdcall, ret 4): calls 0x510480 on the object (thiscall, no arguments), then vtable slot 1 of the pointer at +0x414,
 *   with the vtable in ecx and the pointer as the one stack argument. The object is dereferenced: an early version that used the field
 *   address as the object crashed dark-test.
 *   Slot 4 (ScalarDtor, 0x511540, thiscall, ret 4): runs DtorBody (0x511560): the vptr, the part pointed to at +0x414 through its vtable
 *   slot 0, the RawVector at +0x404 released by 0x50A140 (rebuilt as RawVector::Release and hooked), 5 sub-objects by 0x514720, 8 by
 *   0x5030F0, then the base body 0x5104F0; then frees the object when bit 0 is set. The SEH frame of the original is not kept.
 *   Slot 7 (0x511880, thiscall, ret 0x10): inserts one 16-byte record at the end of the vector at +0x10 (through 0x511D70), then at the end
 *   of the vector at +0x404 (Entries16::PushBack, the MSVC6 push_back that reallocates). Not hit by the seed runs; verified by reading only.
 *   Slot 8 (0x511520, thiscall, ret 0): a plain return. Slot 9 (0x511530, thiscall, ret 0): returns false.
 *   Slot 10 (0x511AB0, thiscall, ret 4): dispatch on the record's first dword. 0x14 calls 0x510440 on this with record[2]. 0x1B calls
 *   0x5027A0 on the object at +0x108 (first argument 1 << record[2] >> 1 when record[2] is above zero, else 0; then record[3] and 1).
 *   0x1D calls vtable slot 6 of the pointer at +0x414 (ecx and its first stack argument are that pointer; then record[1], record[2],
 *   and record[3] != 0). Other types return false.
 *   Slots 2 (0x5104C0) and 3 (0x5104E0) are inherited from CAISectorAI, where they are rebuilt.
 */

/*
 * CAIDarkTribeSectorAI.cpp - the dark tribe AI of one sector (CAIDarkTribeSectorAI.hpp). Rebuilt: Load and Save. Calls kept as
 * calls to the original CAISectorAI code (0x5101D0 Load, 0x510270 Save; the hooks of CAISectorAI.cpp redirect them). The
 * stream is a io::stream::CMemStream.
 */
#include "s4.h"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeAttack.hpp"
#include "game/ai/darktribe/CAIDarkTribe.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeDarkGardeners.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeMushroomFarms.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeRecruitment.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeShamans.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeManakopters.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeSquadManager.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeManakopterHalls.hpp"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceReservoir.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/CAIEventQueue.hpp"
#include "game/map/CellIndex.hpp"

using game::ai::sectors::CAIDarkTribeSectorAI;

namespace {

const uint32_t kTagBegin = 0xA5921000;
const uint32_t kTagBase = 0xA5920002;
const uint32_t kTagEnd = 0xA5921001;

/* the sub-objects, in the order of the original code */
const uint32_t kParts[] = {0x108, 0x14C, 0x174, 0x19C, 0x1C4, 0x214, 0x1EC, 0x240};

} /* namespace */

namespace game::ai::sectors {

/* 0x5116B0 (ret 8): slot 5, Load. The tag, a check (1, 1; not used), the base's Load, the tag 2, the eight sub-objects
   (slot 3), the end tag. */
void CAIDarkTribeSectorAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    stream.ReadIndex(1, 1);
    CAISectorAI::Load(stream);
    stream.ReadDwordExpect(kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kParts) {
        void *part = base + off;
        static_cast<game::ai::agents::CAIAgent *>(part)->Load(stream);
    }

    stream.ReadDwordExpect(kTagEnd);
}

/* 0x511780 (ret 8): slot 6, Save. The tag, the dword 1, the base's Save, the tag 2, the eight sub-objects (slot 4), the end
   tag. */
void CAIDarkTribeSectorAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 1;
    CAISectorAI::Save(stream);
    stream.WriteTag(kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kParts) {
        void *part = base + off;
        static_cast<game::ai::agents::CAIAgent *>(part)->Save(stream);
    }

    stream.WriteTag(kTagEnd);
}

/* 0x50A140: the Entries16 release (thiscall, no argument, ret 0): frees the storage at begin, then zeroes begin, end and the storage end. */
void CAIDarkTribeSectorAI::Entries16::Release()
{
    msvc6::OperatorDelete(begin);
    begin = nullptr;
    end = nullptr;
    cap = nullptr;
}

/* 0x511560: the destructor's body (thiscall, no argument, ret 0). The original's SEH frame is not kept.
   The CAIDarkTribe at +0x414 is released (its slot 0), then the pointer is zeroed. The calls after it are the original's, in order: the Entries16 at +0x404, 5 sub-objects by
   0x514720 (0x3AC down to 0x26C), 8 by 0x5030F0 (0x240 down to 0x108), then the base body 0x5104F0 last. */
CAIDarkTribeSectorAI::~CAIDarkTribeSectorAI()
{
    char *base = reinterpret_cast<char *>(this);
    if (part414 != nullptr) {
        part414->Release();
        part414 = nullptr;
    }
    reinterpret_cast<Entries16 *>(base + kPart404)->Release();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart3AC)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart35C)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart30C)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart2BC)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart26C)->DtorBody();
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPart240));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPart214));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPart1EC));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPart1C4));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPart19C));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPart174));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPart14C));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPart108));
}

/* the inline push_back of Slot7 (MSVC6 _Insert_n with n = 1 at the end): in place when there is room for one more element, otherwise
   the storage grows to size + max(size, 1) elements, the old elements are copied, the element is written after them, and the old
   storage is freed (game_delete). */
void CAIDarkTribeSectorAI::Entries16::PushBack(const Entry16 &e)
{
    if (reinterpret_cast<char *>(cap) - reinterpret_cast<char *>(end) >= 16) {
        *end = e;
        end += 1;
        return;
    }
    const int32_t size = begin != nullptr ? static_cast<int32_t>(end - begin) : 0;
    const int32_t grow = (begin != nullptr && size > 1) ? size : 1;
    const int32_t newCount = size + grow;
    Entry16 *buffer = reinterpret_cast<Entry16 *>(msvc6::OperatorNew(static_cast<uint32_t>(newCount) * 16u));
    for (int32_t i = 0; i < size; ++i) {
        buffer[i] = begin[i];
    }
    buffer[size] = e;
    msvc6::OperatorDelete(begin);
    cap = buffer + newCount;
    begin = buffer;
    end = buffer + (size + 1);
}

/* 0x511880 (slot 7): the record (four dwords) goes to the end of the vector at +0x10 (through 0x511D70, one element), then to the end
   of the vector at +0x404 (PushBack). */
void CAIDarkTribeSectorAI::Slot7(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    const Entry16 record = {a, b, c, d};
    char *base = reinterpret_cast<char *>(this);
    Entries16 *own = reinterpret_cast<Entries16 *>(base + kEntries10);
    own->Insert(own->end, 1u, &record);
    reinterpret_cast<Entries16 *>(base + kPart404)->PushBack(record);
}

/* 0x511D70 (thiscall, three stack arguments, ret 0xC): MSVC6 vector<16-byte record>::insert(pos, count, value). The callers do
   not read eax. */
void CAIDarkTribeSectorAI::Entries16::Insert(Entry16 *pos, uint32_t count, const Entry16 *value)
{
    if (static_cast<uint32_t>(cap - end) < count) {
        /* the new storage: the old size plus the larger of the size and the count */
        const uint32_t size = begin != nullptr ? static_cast<uint32_t>(end - begin) : 0;
        const uint32_t grow = (begin != nullptr && count < size) ? size : count;
        const int32_t newCount = static_cast<int32_t>(size + grow);
        Entry16 *const buffer = static_cast<Entry16 *>(msvc6::OperatorNew(
            static_cast<uint32_t>(newCount < 0 ? 0 : newCount) << 4));
        Entry16 *out = buffer;
        for (const Entry16 *in = begin; in != pos; ++in, ++out)
            *out = *in;
        Entry16 *fill = out;
        for (uint32_t i = 0; i < count; ++i, ++fill)
            *fill = *value;
        Entry16 *tail = out + count;
        for (const Entry16 *in = pos; in != end; ++in, ++tail)
            *tail = *in;
        msvc6::OperatorDelete(begin);
        cap = buffer + newCount;
        const uint32_t oldSize = begin != nullptr ? static_cast<uint32_t>(end - begin) : 0;
        end = buffer + oldSize + count;
        begin = buffer;
        return;
    }
    if (static_cast<uint32_t>(end - pos) < count) {
        /* the tail moves beyond the new records; the rest of them is filled past the old end first */
        Entry16 *out = pos + count;
        for (const Entry16 *in = pos; in != end; ++in, ++out)
            *out = *in;
        Entry16 *fill = end;
        for (uint32_t i = count - static_cast<uint32_t>(end - pos); i != 0; --i, ++fill)
            *fill = *value;
        for (Entry16 *at = pos; at != end; ++at)
            *at = *value;
        end += count;
        return;
    }
    if (count > 0) {
        Entry16 *out = end;
        for (const Entry16 *in = end - count; in != end; ++in, ++out)
            *out = *in;
        Entry16 *back = end;
        for (const Entry16 *in = end - count; in != pos;)
            *--back = *--in;
        for (Entry16 *at = pos; at != pos + count; ++at)
            *at = *value;
        end += count;
    }
}

/* 0x511850 (thiscall, four stack arguments: the agent, number, a, b; ret 0x10): RegisterAgent. The order is the original's: the
   agent's owner is set first (CAIAgent::SetOwner, 0x504630: thiscall on the agent, one stack argument, ret 4), then the scheduler at the
   player's +0x1C takes the agent (CAIScheduler::Init, 0x503240, rebuilt as S4R_CAIScheduler_Init). Same as CAINormalSectorAI. */
void CAIDarkTribeSectorAI::RegisterAgent(void *agent, uint32_t number, uint32_t a, uint32_t b)
{
    reinterpret_cast<game::ai::agents::CAIAgent *>(agent)->SetOwner(this);
    char *scheduler = reinterpret_cast<char *>(player) + 0x1C;
    S4R_CAIScheduler_Init(reinterpret_cast<game::ai::agents::CAIScheduler *>(scheduler),
                          reinterpret_cast<game::ai::agents::CAIAgent *>(agent), number, a, b);
}

/* 0x511040 (thiscall, two stack arguments, ret 8; returns this). The original's exception frame (it destroys the parts built
   so far when a later constructor throws) is not reproduced. The base constructor is CAISectorAI::Construct (0x510130). */
CAIDarkTribeSectorAI::CAIDarkTribeSectorAI(void *secondary, int32_t id)
    : CAISectorAI(static_cast<uint8_t *>(secondary))
{
    char *const base = reinterpret_cast<char *>(this);
    ::new (static_cast<void *>(base + kPart108)) game::ai::darktribe::CAIAgentDarkTribeAttack();

    /* the agents: each is built by its class's constructor (the name of the original; the owner and the words after it are zeroed there) */
    ::new (static_cast<void *>(base + kPart14C)) game::ai::darktribe::CAIAgentDarkTribeDarkGardeners("dark gardeners");
    ::new (static_cast<void *>(base + kPart174)) game::ai::darktribe::CAIAgentDarkTribeMushroomFarms("mushroom farms");
    ::new (static_cast<void *>(base + kPart19C)) game::ai::darktribe::CAIAgentDarkTribeRecruitment("dark tribe recruitment");
    ::new (static_cast<void *>(base + kPart1C4)) game::ai::darktribe::CAIAgentDarkTribeShamans("shamans");
    ::new (static_cast<void *>(base + kPart1EC)) game::ai::darktribe::CAIAgentDarkTribeManakopters("manakopters");
    ::new (static_cast<void *>(base + kPart214)) game::ai::darktribe::CAIAgentDarkTribeSquadManager("dark tribe squad manager");
    ::new (static_cast<void *>(base + kPart240)) game::ai::darktribe::CAIAgentDarkTribeManakopterHalls("manakopterhalls");

    /* five task forces; the player index is read from the secondary base for each one */
    auto force = [base, secondary](uint32_t offset) {
        game::ai::taskforce::CAITaskForce *const force = ::new (static_cast<void *>(base + offset))
            game::ai::taskforce::CAITaskForceReservoir();
        force->Construct(
            *reinterpret_cast<const uint32_t *>(static_cast<const char *>(secondary) + 0xC), 1, 1, 0x80000000u);
    };
    force(kPart26C);
    force(kPart2BC);
    force(kPart30C);
    force(kPart35C);
    force(kPart3AC);
    reinterpret_cast<game::ai::CAIEventQueue *>(base + kPart3FC)->Construct();

    /* the agents are registered in the original's order (RegisterAgent, 0x511850: the agent, 0x64, 0x100, 8) */
    const uint32_t order[8] = {kPart19C, kPart14C, kPart1C4, kPart1EC, kPart214, kPart174, kPart108, kPart240};
    for (uint32_t i = 0; i < 8; ++i)
        RegisterAgent(base + order[i], 0x64, 0x100, 8);

    items[3] = reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart26C);
    items[7] = reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart2BC);
    items[2] = reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart3AC);
    items[4] = reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart30C);
    items[9] = reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart35C);

    if (id > 0) {
        word0E8 = static_cast<uint32_t>(id);
        keyObjectId = static_cast<uint32_t>(id);
        const uint32_t at = static_cast<uint32_t>(static_cast<int>(game::ai::ObjectPackedPosition(static_cast<uint32_t>(id))));
        startX = at & 0xFFFFu;
        startY = static_cast<uint32_t>(static_cast<int32_t>(at) >> 16);
        const uint32_t pos = S4R_AIObjectTable_Dword4C_508AB0(static_cast<uint32_t>(id));
        posX = pos & 0xFFFFu;
        posY = static_cast<uint32_t>(static_cast<int32_t>(pos) >> 16);
        cell = posY * game::map::CellStride() + posX;
        sectorNumber = game::ai::MapCellRecordLow(static_cast<game::map::CellIndex>(cell));

        /* the factory (0x501460) of the Dark Tribe object kept at +0x414, from {player, id} */
        uint32_t key[2] = {*reinterpret_cast<const uint32_t *>(static_cast<const char *>(secondary) + 0xC),
                           static_cast<uint32_t>(id)};
        part414 = game::ai::darktribe::CAIDarkTribe::Create(key);
    }
}

} /* namespace game::ai::sectors */

/* 0x511D70: thunk to CAIDarkTribeSectorAI::Entries16::Insert (thiscall, three stack arguments, ret 0xC) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Entries16_Insert(game::ai::sectors::CAIDarkTribeSectorAI::Entries16 *self, game::ai::sectors::CAIDarkTribeSectorAI::Entry16 *pos, uint32_t count, const game::ai::sectors::CAIDarkTribeSectorAI::Entry16 *value)
{
    self->Insert(pos, count, value);
    S4R_NO_TAIL_JUMP();
}

/* 0x511040: thunk to CAIDarkTribeSectorAI::Construct (thiscall, two stack arguments, ret 8; returns this) */
game::ai::sectors::CAIDarkTribeSectorAI *CC_THISCALL S4R_CAIDarkTribeSectorAI_Construct(game::ai::sectors::CAIDarkTribeSectorAI *self, void *secondary, int32_t id)
{
    game::ai::sectors::CAIDarkTribeSectorAI *const result =
        ::new (static_cast<void *>(self)) game::ai::sectors::CAIDarkTribeSectorAI(secondary, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x511AB0 (slot 10): the record's first dword picks the case: 0x14 calls 0x510440 on this with record[2]; 0x1B calls 0x5027A0 on the
 * embedded object at +0x108 (the first argument is 1 << record[2] >> 1 when record[2] is above zero, else 0; then record[3] and 1);
 * 0x1D calls vtable slot 6 of the object at +0x414 (ecx = the object, which is also its first stack argument; then record[1],
 * record[2] and record[3] != 0). Any other type returns false. */
bool game::ai::sectors::CAIDarkTribeSectorAI::Slot10(const uint32_t *record)
{
    const uint32_t type = record[0];
    if (type == 0x14) {
        NotifyItemOfKind(record[2]);
        return true;
    }
    if (type == 0x1B) {
        const int32_t a = static_cast<int32_t>(record[2]);
        const uint32_t b = record[3];
        /* the shift count is masked to 5 bits, as the x86 shl does */
        const uint32_t first = a <= 0 ? 0u : static_cast<uint32_t>(static_cast<int32_t>(1u << (a & 31)) >> 1);
        S4R_CAIAgentDarkTribeAttack_SetCandidate(reinterpret_cast<game::ai::darktribe::CAIAgentDarkTribeAttack *>(reinterpret_cast<char *>(this) + kPart108), first, b, 1u);
        return true;
    }
    if (type == 0x1D) {
        const uint32_t flag = record[3] != 0 ? 1u : 0u;
        part414->Slot6(static_cast<int32_t>(record[1]), static_cast<int32_t>(record[2]), flag);
        return true;
    }
    return false;
}

void game::ai::sectors::CAIDarkTribeSectorAI::Slot8()
{
    /* 0x511520: a plain return */
}

bool game::ai::sectors::CAIDarkTribeSectorAI::Slot9()
{
    /* 0x511530: returns false */
    return false;
}

void game::ai::sectors::CAIDarkTribeSectorAI::Update()
{
    DrainEvents();
    part414->Update();
}

/* 0x5116B0: thunk to CAIDarkTribeSectorAI::Load */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Load(CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream)
{
    self->CAIDarkTribeSectorAI::Load(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x511780: thunk to CAIDarkTribeSectorAI::Save */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Save(CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream)
{
    self->CAIDarkTribeSectorAI::Save(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x511A90 (slot 1): thunk to CAIDarkTribeSectorAI::Update (stdcall, the object first, ret 4) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Slot1(CAIDarkTribeSectorAI *self)
{
    self->CAIDarkTribeSectorAI::Update();
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x511880 (slot 7, ret 0x10): thunk to CAIDarkTribeSectorAI::Slot7 (thiscall, four stack arguments) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot7(CAIDarkTribeSectorAI *self, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    self->CAIDarkTribeSectorAI::Slot7(a, b, c, d);
    /* not a tail call: a jump at the end would hide this slot's ret 0x10 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x511540 (slot 4): the deleting destructor (thiscall, one stack argument, ret 4) */
CAIDarkTribeSectorAI *CC_THISCALL S4R_CAIDarkTribeSectorAI_ScalarDtor(CAIDarkTribeSectorAI *self, uint32_t flags)
{
    self->CAIDarkTribeSectorAI::~CAIDarkTribeSectorAI();
    if ((flags & 1u) != 0)
        msvc6::OperatorDelete(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x511560: thunk to CAIDarkTribeSectorAI::~CAIDarkTribeSectorAI (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_DtorBody(CAIDarkTribeSectorAI *self)
{
    self->CAIDarkTribeSectorAI::~CAIDarkTribeSectorAI();
    /* not a tail call: a jump at the end would hide this ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x50A140: thunk to CAIDarkTribeSectorAI::Entries16::Release (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Entries16_Release(CAIDarkTribeSectorAI::Entries16 *self)
{
    self->Release();
    /* not a tail call: a jump at the end would hide this thunk's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x511520 to CAIDarkTribeSectorAI::Slot8 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot8(CAIDarkTribeSectorAI *self)
{
    self->CAIDarkTribeSectorAI::Slot8();
    S4R_NO_TAIL_JUMP();
}

/* 0x511530 (slot 9): thunk to CAIDarkTribeSectorAI::Slot9 (thiscall, ret 0) */
bool CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot9(CAIDarkTribeSectorAI *self)
{
    const bool result = self->CAIDarkTribeSectorAI::Slot9();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x511AB0 (slot 10): thunk to CAIDarkTribeSectorAI::Slot10 (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot10(CAIDarkTribeSectorAI *self, const uint32_t *record)
{
    const bool result = self->CAIDarkTribeSectorAI::Slot10(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x511850: thunk to CAIDarkTribeSectorAI::RegisterAgent (thiscall, four stack arguments, ret 0x10) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_RegisterAgent(CAIDarkTribeSectorAI *self, void *agent, uint32_t number, uint32_t a, uint32_t b)
{
    self->RegisterAgent(agent, number, a, b);
    /* not a tail call: a jump at the end would hide this function's ret 0x10 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
