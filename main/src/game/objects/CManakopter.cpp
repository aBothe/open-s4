/**
 * @file CManakopter.cpp
 * @brief CManakopter
 * @details
 *   `src/game/objects/CManakopter.cpp` (with `CManakopter.hpp`)
 *   CManakopter::TakeDamage (0x46FE90, virtual slot 8 of 0x5CBBE4). Calls ObjectBase::SubHealth (0x4728D0, rebuilt).
 */
#include "game/ai/config/CAIConfigInt.hpp"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/cheats/PlayerManacopters.hpp"
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/CManakopter.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/objects/ObjectIdList.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "msvc6/MsvcListHead.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/CEffects.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "resources/CSoundManager.hpp"
#include "game/map/Landscape.hpp"
#include "util/ByteRanges.hpp"

namespace game::simulation {

/* the threshold global of the manakopter's damage (0x732C68; its name is not known yet) */
static int &ManakopterDamageThresholdGlobal() { return ::game::ai::config::CAIConfigInt::DTManakopterArmorVar().m_value; }

/* 0x46FE90: an amount above the threshold takes the excess from the health; otherwise 1 is taken */
void CManakopter::TakeDamage(int amount)
{
    if (amount <= 0) {
        return;
    }
    int threshold = ManakopterDamageThresholdGlobal();
    if (amount > threshold) {
        SubHealth(amount - threshold);
    } else {
        SubHealth(1);
    }
}

/* 0x46F830 (no arguments; ret): virtual slot 0 of CManakopter. Returns the dword at 0x0062C650, which the game sets at start-up
   (it reads 0xFFFFFFFF until then). The global is not named yet, so the method is named after the slot's result. */
uint32_t CManakopter::TypeId()
{
    return reinterpret_cast<const uint32_t &>(::game::persistence::PersistentClassIds::manakopter);
}

/* 0x46F860 (thiscall, no arguments; ret 0): the destructor body. The passenger list (+0x64) is freed and cleared (the word
   +0x6C, its end, too); the walker list, the events and ObjectBase::Destruct follow in the base destructors. The original's EH
   frame (fs:[0], handler 0x5B44C8; FuncInfo at 0x610F48 with no try block) is not reproduced. */
CManakopter::~CManakopter()
{
    passengers.Destroy();
}

}

void CC_THISCALL S4R_CManakopter_AddToWalkerList(game::simulation::CManakopter *self, uint32_t id)
{
    self->IFlyingEntity::AddToWalkerList(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x46EC70 (thiscall, one argument: the id; ret 4): RemoveIdAndNotify on the walker list at +0x54 */
void CC_THISCALL S4R_CManakopter_RemoveFromWalkerList(game::simulation::CManakopter *self, uint32_t id)
{
    self->Walkers().RemoveIdAndNotify(id);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CManakopter_Slot16(game::simulation::CManakopter *self, uint32_t arg)
{
    self->IFlyingEntity::EntitySlot16(static_cast<int>(arg));
    S4R_NO_TAIL_JUMP();
}

/* 0x470570 (thiscall, one argument; ret 4): virtual slot 28. The word at +0x50 loses bit 1 and gains bit 2 (the original's low-byte
   and/or does the same to the word); then the base's slot 28 (0x46EC20) gets the argument. */
void game::simulation::CManakopter::AddToWalkerList(uint32_t walkerId)
{
    flags = static_cast<uint16_t>((flags & ~0x0002u) | 0x0004u);
    IFlyingEntity::AddToWalkerList(walkerId);
}

void CC_THISCALL S4R_CManakopter_Slot28(game::simulation::CManakopter *self, uint32_t arg)
{
    self->CManakopter::AddToWalkerList(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x46F840 (thiscall, one argument, flags; ret 4): virtual slot 2, the scalar deleting destructor. The destructor body runs
   first; bit 0 of flags frees the object with operator delete (0x5AFEF6, cdecl). */
game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_DeletingDestructor(game::simulation::CManakopter *self, unsigned flags)
{
    self->CManakopter::~CManakopter();
    if (flags & 1u)
        game::simulation::CManakopter::operator delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

void CC_THISCALL S4R_CManakopter_DestructBody(game::simulation::CManakopter *self)
{
    self->CManakopter::~CManakopter();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CManakopter_Slot30(game::simulation::CManakopter *self, uint32_t arg)
{
    self->IFlyingEntity::Slot30(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x46EC60 (thiscall, one argument; ret 4): virtual slot 29 */
void CC_THISCALL S4R_CManakopter_NotifyWalkers(game::simulation::CManakopter *self, uint32_t arg)
{
    self->IFlyingEntity::NotifyWalkers(arg);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CManakopter_ReturnZero(game::simulation::CManakopter *self)
{
    /* 0x470590 (virtual slot 5): no draw record, returns 0 */
    const int result = reinterpret_cast<int>(self->CManakopter::UpdateImage());
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CManakopter_TypeId(game::simulation::CManakopter *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CManakopter_TakeDamage(game::simulation::CManakopter *self, int amount)
{
    self->CManakopter::TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}

/* the hook entry of Construct (0x46F6C0, see the member) */
game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_Construct(game::simulation::CManakopter *self, int id, uint32_t lo, uint32_t hi,
                                                                     uint32_t owner)
{
    game::simulation::CManakopter *const result = ::new (self) game::simulation::CManakopter(id, lo, hi, owner);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook entry of ConstructForLoad (0x46F940, see the member) */
game::simulation::CManakopter *CC_THISCALL S4R_CManakopter_ConstructForLoad(game::simulation::CManakopter *self, void *stream)
{
    game::simulation::CManakopter *const result = ::new (self) game::simulation::CManakopter(*static_cast<io::stream::TextReader *>(stream));
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

namespace game::simulation {

/* the event sender: the object at +0x24 of the CLogic at 0xA32A28 (the event manager; CVehicle.cpp uses the same offset) */
/* the effects of the event manager (CLogic +0x24) */
static game::CEffects *EventEffects()
{
    return CLogic::Current()->effects;
}

/* 0x46F940 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (see the header). The
   original's unwind actions: the base's destructor (~IFlyingEntity here) and the passenger list's free body (0x4705A0 in the
   exe). The allocator byte of the list is the stream slot's low byte in the original: stored as 0 here (uninitialized). */
CManakopter::CManakopter(io::stream::TextReader &stream)
    : IFlyingEntity(stream)
{
    passengers.alloc = 0;
    passengers.first = nullptr;
    passengers.last = nullptr;
    passengers.end = nullptr;
    msvc6::UnwindGuard onListThrow([this] { passengers.Destroy(); });

    unsigned version = 0;
    stream >> (&version);
    if (version != 2)
        game::persistence::ThrowInvalidEntityVersion();

    unsigned settlerCount = 0;
    stream >> (&settlerCount);
    for (unsigned i = 0; i < settlerCount; ++i) {
        int serial = 0;
        int id = 0;
        int kindWord = 0;
        stream >> (&serial);
        stream >> (&id);
        stream >> (&kindWord);
        const FlyingPassenger entry = {static_cast<uint32_t>(serial), static_cast<uint32_t>(id), static_cast<uint32_t>(kindWord)};
        passengers.PushBack(entry);
    }

    stream >> (&eventValue70);
    stream >> (&eventValue74);
    /* +0x78 to +0x90 are read as ints (the original's int reads) */
    int value = 0;
    stream >> (&value);
    field78 = static_cast<uint32_t>(value);
    stream >> (&value);
    field7C = static_cast<uint32_t>(value);
    stream >> (&value);
    field80 = static_cast<uint32_t>(value);
    stream >> (&spriteOffsetX);
    stream >> (&spriteOffsetY);
    stream >> (&value);
    soundHandle8C = static_cast<uint32_t>(value);
    stream >> (&value);
    soundHandle90 = static_cast<uint32_t>(value);

    RegisterIfFlag25(); /* 0x472A70 */
    onListThrow.Dismiss();
}

/* 0x46F6C0 (thiscall, four stack arguments: id, lo, hi, owner; ret 0x10; eax = this). See the header. The base constructor 0x46E880 is
   the IFlyingEntity::ConstructBase member (rebuilt). The EH frame of this constructor is not
   reproduced: it only guards the construction. The sender's slots: 20 (0x50) with (0x6F, effectEntry, 0) and (0x6D, effectEntry, 1),
   21 (0x54) with (eventValue74, -10.0f, -50.0f) and (eventValue70, -10.0f, -50.0f), 14 (0x38) with (effectEntry, 0x3C). The float
   arguments are passed as their bit patterns (0xC1200000, 0xC2480000), as the original pushes them. */
CManakopter::CManakopter(int newId, uint32_t lo, uint32_t hi, uint32_t owner)
    : IFlyingEntity(newId, 0x6Eu, lo, hi)
{
    constexpr uint32_t kMinusTen = 0xC1200000u;   /* -10.0f */
    constexpr uint32_t kMinusFifty = 0xC2480000u; /* -50.0f */

    /* the list fields: the byte at +0x60 is the low byte of hi, the three dwords after it are zero */
    passengers.alloc = static_cast<uint8_t>(hi);
    passengers.first = nullptr;
    passengers.last = nullptr;
    passengers.end = nullptr;
    playerAndRace = static_cast<uint8_t>((owner << 4) | 3u);

    eventValue74 = static_cast<uint32_t>(EventEffects()->CallFillFromFreeHead(0x6Fu, effectEntry, 0u));
    eventValue70 = static_cast<uint32_t>(EventEffects()->CallFillFromFreeHead(0x6Du, effectEntry, 1u));
    EventEffects()->CallSetPartnerPair(eventValue74, kMinusTen, kMinusFifty);
    EventEffects()->CallSetPartnerPair(eventValue70, kMinusTen, kMinusFifty);
    EventEffects()->CallSetEntryScale(effectEntry, 0x3C);

    field78 = 999;
    field7C = 3;
    field80 = 999;
    spriteOffsetX = -10;
    spriteOffsetY = -50;
    type = 1;

    /* the health takes the global 0x732C78 when it is below 256 (signed), else 250 */
    const int32_t global = HealthSource();
    health = static_cast<uint8_t>(global < 0x100 ? global : 0xFA);

    ObjectBase::flags = static_cast<ObjectFlags>(static_cast<uint32_t>(ObjectBase::flags) | 0x02020109u);
    pos = game::map::MapPosition(static_cast<int>((hi << 16) + lo));
    soundHandle8C = 0xFFFFFFFFu;
    soundHandle90 = 0xFFFFFFFFu;

    RegisterIfFlag25();
    RegisterForLogicUpdate(10);
}


/* 0x46FD40 (thiscall, no arguments; ret 0): virtual slot 4 of CManakopter (see the header; the name is a guess). The trace
   0x62C69C, then the settler list is walked from its last entry (0x4708E0 and 0x4705D0 are called by address; 0x4705D0 is a
   bare ret 8). The end is re-read after each kill, as the original does. */
void CManakopter::Delete()
{

    S4R_Trace("Manakopter: Delete for %i called!", static_cast<int>(id));
#if S4R_PLAYER_MANACOPTERS
    game::cheats::PlayerManacopters::OnDelete(*this); /* not in the original */
#endif
    while (passengers.first != nullptr && passengers.last - passengers.first != 0)
    {
        FlyingPassenger *last = passengers.last - 1;
        const uint32_t serial = last->serial;
        const uint32_t settlerId = last->id;
        ObjectBase *settler = CObjectList::Instance()[settlerId];
        if (settler != nullptr && settler->kind == ObjectKind::Settler && static_cast<uint32_t>(settler->serial) == serial)
            CMapObjectMgr::Current()->Kill(settlerId, 0);

        FlyingPassenger *end = passengers.last;
        last = end - 1;
        util::CopyTriples(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(end)), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(end)),
                          static_cast<uint32_t>(reinterpret_cast<uintptr_t>(last)));
        /* 0x4705D0 (thiscall, three dwords; ret 8) is a bare ret 8 (3 bytes): it does nothing, so no call is made */
        passengers.last = last;
    }

    /* the list is emptied: 0x4708E0 (end, end, begin) gives the new end (begin, as first == last); 0x4705D0 (a bare ret 8) does nothing */
    const uintptr_t begin = reinterpret_cast<uintptr_t>(passengers.first);
    const uintptr_t end = reinterpret_cast<uintptr_t>(passengers.last);
    const uintptr_t kept = util::CopyTriples(static_cast<uint32_t>(end), static_cast<uint32_t>(end), static_cast<uint32_t>(begin));
    passengers.last = reinterpret_cast<FlyingPassenger *>(kept);

    /* the event sender gets slot 9 three times: effectEntry, eventValue70, eventValue74 */
    EventEffects()->CallReleaseEntry(effectEntry);
    EventEffects()->CallReleaseEntry(eventValue70);
    EventEffects()->CallReleaseEntry(eventValue74);

    /* the sound manager stops the two sounds, each time reading the global (null: nothing) */
    if (resources::CSoundManager::Current() != nullptr)
    {
        resources::CSoundManager::Current()->StopSample(soundHandle90);
        resources::CSoundManager::Current()->StopSample(soundHandle8C);
    }

    /* the sender's slot 4 with seven arguments (the callee takes them off the stack, as the original's caller does not) */
    const int lo = static_cast<int>(pos.x);
    const int hi = static_cast<int16_t>(pos.y);
    EventEffects()->CallPlaceResourceEntry(0x72, 0x65, lo, hi, 0, 0, 0);

    /* 0x46EC80: the flying entity's slot 4; the manakopter has the fields it reads (+0x08, +0x25, +0x54) */
    DetachAllObservers();
}

/* the byte global that the cell flag 4 copies into the health (0x732C78; its name is not known yet) */
static const uint8_t &ManakopterHealthByteGlobal() { return reinterpret_cast<const uint8_t &>(::game::ai::config::CAIConfigInt::DTManakopterHitpointsVar().m_value); }

/* 0x46FEC0 (thiscall, no arguments; ret 0): virtual slot 25 of CManakopter 0x5CBBE4 (the name is a guess). The x87 code is
   translated one for one: the floats are the int fields converted with fild and rounded with fstp dword.
   The frame has no EH (no fs:[0] in the listing). The calls, in the original's order:
     - the event sender (CLogic::Current()->+0x24, read again before each call, as the original does):
       slot 13 (effectEntry, and the pointers to two unused outputs, x and y), then slot 15, 21, 22, 23
     - ObjectBase::RegisterForLogicUpdate (0x470C70, rebuilt) with 10, 1 or the slot-15 result
     - the old position goes to 0x526060 (cdecl: the object, the old position; called by address, not rebuilt)
     - CSoundManager (0x4F4B00 IsRunning, 0x4F44D0 StopSample, 0x4F35F0 PlaySoundFXAt, all rebuilt) with the handles
       +0x8C and +0x90 and the sound ids 0x63 and 0x64
   The locals x and y are the slot-13 outputs; the sound block at the end reads them, so the step uses nx and ny. */
void CManakopter::Slot25()
{

    if (HasFlag(ObjectFlags::OutOfAction))
        return;

    /* the slot-13 call: the output at +0x24 and at +0x20 are not read; x (+0x14) and y (+0x10) are */
    uint32_t unusedA = 0;
    uint32_t unusedB = 0;
    int32_t x = 0;
    int32_t y = 0;
    EventEffects()->CallSampleEntry(effectEntry, &unusedA, reinterpret_cast<uint32_t *>(&x), reinterpret_cast<uint32_t *>(&y), &unusedB);

    /* the new position is y << 16 + x (the word of +0x18 is written, the old one is kept for 0x526060) */
    const uint32_t packed = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    const uint32_t oldPos = static_cast<uint32_t>(static_cast<int>(pos));
    pos = game::map::MapPosition(static_cast<int>(packed));
    S4R_CWalking_UpdateRegistration(reinterpret_cast<game::movement::CWalking *>(this), static_cast<int>(oldPos)); /* 0x526060 */

    const int32_t goalX = static_cast<int32_t>(targetX);
    const int32_t goalY = static_cast<int32_t>(targetY);

    if (x == goalX && y == goalY)
    {
        /* the position is the target cell */
        if (spriteOffsetX < -10 || spriteOffsetY < -50)
        {
            /* +5 on spriteOffsetY, then the sender's slot 21 twice (with the words +0x74 and +0x70) */
            spriteOffsetY += 5;
            const float spriteOffsetXFloat = static_cast<float>(spriteOffsetX);
            const float spriteOffsetYFloat = static_cast<float>(spriteOffsetY);
            game::CEffects *sender = EventEffects();
            sender->SetPartnerPair(eventValue74, __builtin_bit_cast(int32_t, spriteOffsetXFloat),
                __builtin_bit_cast(int32_t, spriteOffsetYFloat)); /* slot 21: the floats go by their bits */
            sender = EventEffects();
            sender->SetPartnerPair(eventValue70, __builtin_bit_cast(int32_t, spriteOffsetXFloat),
                __builtin_bit_cast(int32_t, spriteOffsetYFloat)); /* slot 21: the floats go by their bits */
            RegisterForLogicUpdate(1);
            flags = static_cast<uint16_t>(flags & ~0x0001u);
            goto afterSteps;
        }
        RegisterForLogicUpdate(10);
#if S4R_PLAYER_MANACOPTERS
        game::cheats::PlayerManacopters::OnLanded(*this); /* not in the original */
#endif
        /* the cell at the new position: when its flag 4 is set, the health takes the byte at 0x732C78 */
        {
            const uint32_t cellX = packed & 0xFFFFu;
            const int32_t rowY = static_cast<int32_t>(packed) >> 16;
            const int32_t width = game::map::Landscape::Get().Size();
            const uintptr_t cellAddr = reinterpret_cast<uintptr_t>(game::map::Landscape::Get().CellFlags())
                                       + (static_cast<uint32_t>(rowY) * static_cast<uint32_t>(width)) + cellX;
            if ((*reinterpret_cast<const uint8_t *>(cellAddr) & 4u) != 0)
                health = ManakopterHealthByteGlobal();
        }
        goto afterSteps;
    }

    if (spriteOffsetX > -10 || spriteOffsetY > -200)
    {
        /* -5 on spriteOffsetY, then the sender's slot 21 twice (with the words +0x74 and +0x70) */
        spriteOffsetY -= 5;
        const float spriteOffsetXFloat = static_cast<float>(spriteOffsetX);
        const float spriteOffsetYFloat = static_cast<float>(spriteOffsetY);
        game::CEffects *sender = EventEffects();
        sender->SetPartnerPair(eventValue74, __builtin_bit_cast(int32_t, spriteOffsetXFloat),
            __builtin_bit_cast(int32_t, spriteOffsetYFloat)); /* slot 21: the floats go by their bits */
        sender = EventEffects();
        sender->SetPartnerPair(eventValue70, __builtin_bit_cast(int32_t, spriteOffsetXFloat),
            __builtin_bit_cast(int32_t, spriteOffsetYFloat)); /* slot 21: the floats go by their bits */
        RegisterForLogicUpdate(1);
        goto afterSteps;
    }

    /* the position is not the target: one cell towards it in each axis (dx, dy = 1 when the position is not above the
       target, -1 when it is; 0 when equal) */
    {
        int32_t dy = 0;
        int32_t dx = 0;
        if (y != goalY)
            dy = (y <= goalY) ? 1 : -1;
        if (x != goalX)
            dx = (x <= goalX) ? 1 : -1;
        const int32_t nx = x + dx;
        const int32_t ny = y + dy;
        const uint32_t result = static_cast<uint32_t>(EventEffects()->CallRefillEntry(effectEntry, nx, ny, 0));
        EventEffects()->CallRefillFromPartner(eventValue74);
        EventEffects()->CallRefillFromPartner(eventValue70);
        if (result != 0)
            RegisterForLogicUpdate(static_cast<int>(result));
    }

afterSteps:
    /* the sender's slot 23 answers whether the step is done; the sounds follow */
    const bool busy = EventEffects()->TakePartnerFlag(eventValue70) != 0; /* slot 23 */
    auto *sound = resources::CSoundManager::Current();

    if (!busy)
    {
        if (sound->IsRunning(soundHandle8C))
        {
            sound->StopSample(soundHandle8C);
            soundHandle8C = 0xFFFFFFFFu;
        }
        if (sound->IsRunning(soundHandle90))
        {
            sound->StopSample(soundHandle90);
            soundHandle90 = 0xFFFFFFFFu;
        }
        return;
    }

    if ((flags & 1u) != 0)
    {
        /* the sound 0x63 (not looping) plays at the position unless the one in +0x90 still runs */
        if (!sound->IsRunning(soundHandle90))
        {
            sound->StopSample(soundHandle8C);
            soundHandle8C = 0xFFFFFFFFu;
            soundHandle90 = sound->PlaySoundFXAt(0x63u, x, y, 0);
        }
        return;
    }

    /* the sound 0x64 (looping) plays at the position unless the one in +0x8C still runs */
    if (sound->IsRunning(soundHandle8C))
        return;
    sound->StopSample(soundHandle90);
    soundHandle90 = 0xFFFFFFFFu;
    soundHandle8C = sound->PlaySoundFXAt(0x64u, x, y, 1);
}

}

CC_THISCALL void S4R_CManakopter_Delete(game::simulation::CManakopter *self)
{
    self->Delete();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CManakopter_Slot25(game::simulation::CManakopter *self)
{
    self->Slot25();
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

static_assert(sizeof(FlyingPassenger) == 12, "the settler list entries are 12 bytes");

/* 0x46FAF0 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (see CManakopter.hpp). The writes are
   the original's operator<< calls, each item as ' ' value ' '. The count is the number of settler entries (signed division of
   the list's byte span by 12) and is written unsigned; the entries are written as int. */
void CManakopter::Dump(io::stream::TextWriter &os)
{
    IFlyingEntity::Dump(os);
    os << ' ' << 2u << ' ';
    const int entryCount = passengers.first ? static_cast<int>(passengers.last - passengers.first) : 0;
    os << ' ' << static_cast<unsigned>(entryCount) << ' ';
    for (int i = 0; i < entryCount; ++i) {
        const FlyingPassenger &entry = passengers.first[i];
        os << ' ' << static_cast<int>(entry.serial) << ' ';
        os << ' ' << static_cast<int>(entry.id) << ' ';
        os << ' ' << static_cast<int>(entry.kindWord) << ' ';
    }
    os << ' ' << eventValue70 << ' ';
    os << ' ' << eventValue74 << ' ';
    os << ' ' << static_cast<int>(field78) << ' ';
    os << ' ' << static_cast<int>(field7C) << ' ';
    os << ' ' << static_cast<int>(field80) << ' ';
    os << ' ' << static_cast<int>(spriteOffsetX) << ' ';
    os << ' ' << static_cast<int>(spriteOffsetY) << ' ';
    os << ' ' << static_cast<int>(soundHandle8C) << ' ';
    os << ' ' << static_cast<int>(soundHandle90) << ' ';
}

} /* namespace game::simulation */

/* the hook entry of CManakopter::Dump (0x46FAF0, thiscall, one argument; ret 4; virtual slot 1) */
void CC_THISCALL S4R_CManakopter_Dump(game::simulation::CManakopter *self, io::stream::TextWriter *stream)
{
    self->Dump(*stream);
    S4R_NO_TAIL_JUMP();
}
