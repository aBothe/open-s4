/**
 * @file CTransportShip.cpp
 * @brief CTransportShip: virtual slot 5 (0x468E20), the ship step and the health frame of the transport ship.
 *
 * The ship step 0x467600 is called at its original address (not rebuilt yet). The state word at +0x14 is read after
 * the step, as in the original. The frame byte goes to 0x732CAC; the returned address is 0x732C98.
 */
#include "game/objects/CTransportShip.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/CGameClock.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/ObjectByteFields.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/ObjectTaskDispatch.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "engine/IEventEngine.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/info/CVehicleLoadInfo.hpp"
#include "game/objects/DrawRecordConstants.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

/* the state word at +0x14 and its bit that selects the frame store (test ah, 4 = mask 0x400) */
#define TRANSPORT_STATE_OFFSET    0x14u
#define TRANSPORT_FRAME_FLAG      0x00000400u
/* the frame byte of the transport ship and the address of the returned result */

void *CTransportShip::StepAndDraw()
{
    Step();
    const uint32_t state = *(const uint32_t *)((const uint8_t *)this + TRANSPORT_STATE_OFFSET);
    if (state & TRANSPORT_FRAME_FLAG) {
        GAME_VAR(uint8_t, draw::kFrameByte) = (uint8_t)HealthFrame();
    }
    return (void *)(uintptr_t)draw::kRecordBlock;
}

}

void *CC_THISCALL S4R_CTransportShip_StepAndDraw(game::simulation::CTransportShip *self)
{
    void *result = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x467ED0 (slot 0): mov eax, [0x62C30C]; ret. The argument is not used. */
uint32_t game::simulation::CTransportShip::ReadGlobal62C30C()
{
    return GAME_VAR(uint32_t, 0x0062C30Cu);
}

uint32_t CC_THISCALL S4R_CTransportShip_ReadGlobal62C30C(game::simulation::CTransportShip *self)
{
    (void)self;
    auto r = game::simulation::CTransportShip::ReadGlobal62C30C();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x467EE0 (slot 2): the deleting destructor. Sets the vtable to 0x5CA698 (as 0x467F00 does), then the ship destructor,
   then frees through 0x468510 when bit 0 is set. */
game::simulation::CTransportShip *game::simulation::CTransportShip::DeletingDestructor(unsigned flags)
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005CA698u));
    this->CShip::~CShip();
    if (flags & 1u) {
        ((void(CC_CDECL *)(void *))(uintptr_t)0x00468510u)(this);
    }
    return this;
}

game::simulation::CTransportShip *CC_THISCALL S4R_CTransportShip_DeletingDestructor(game::simulation::CTransportShip *self, unsigned flags)
{
    auto r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4682C0 (slot 1): the save side. See CTransportShip.hpp for the field order. Each field is ' ' value ' '. */
void game::simulation::CTransportShip::Write(msvc6::OStream &stream)
{
    CShip::Write(stream);

    auto field = [this](uintptr_t off) { return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(this) + off); };
    auto byteField = [this](uintptr_t off) { return *(reinterpret_cast<uint8_t *>(this) + off); };

    stream << ' ' << 4u << ' ';
    stream << ' ' << field(0xA8) << ' ';
    stream << ' ' << field(0xAC) << ' ';
    stream << ' ' << field(0xB0) << ' ';
    stream << ' ';
    stream.OutBoolByte(byteField(0xB4));
    stream << ' ';
    stream << ' ';
    stream.OutBoolByte(byteField(0xB5));
    stream << ' ';
    stream << ' ' << field(0xB8) << ' ';
    stream << ' ' << static_cast<int>(byteField(0xBC)) << ' ';

    for (uintptr_t base = 0xC0; base < 0xC0 + 8 * 0xC; base += 0xC) {
        stream << ' ' << field(base + 4) << ' ';
        stream << ' ' << field(base + 8) << ' ';
        stream << ' ' << field(base + 0) << ' ';
    }

    stream << ' ';
    stream.OutBoolByte(byteField(0xBD));
    stream << ' ';
    stream << ' ' << field(0x120) << ' ';
    stream << ' ';
    stream.OutBoolByte(byteField(0x124));
    stream << ' ';
}

/* 0x468550 (thiscall, one argument; ret 4). See CTransportShip.hpp. The name is a guess. */
uint32_t game::simulation::CTransportShip::SumCountsForKey(uint32_t key)
{
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(this);
    uint32_t sum = 0;
    for (uintptr_t base = 0xC0; base < 0xC0 + 8 * 0xC; base += 0xC)
    {
        if (*reinterpret_cast<const uint32_t *>(bytes + base) == key)
            sum += *reinterpret_cast<const uint32_t *>(bytes + base + 4);
    }
    return sum;
}

uint32_t CC_THISCALL S4R_CTransportShip_SumCountsForKey(game::simulation::CTransportShip *self, uint32_t key)
{
    const uint32_t r = self->SumCountsForKey(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x468610 (thiscall, two arguments; ret 8). See CTransportShip.hpp. The name is a guess. */
uint32_t game::simulation::CTransportShip::ConsumeCountForKey(uint32_t key, uint32_t amount)
{
    uint8_t *bytes = reinterpret_cast<uint8_t *>(this);
    int32_t remaining = static_cast<int32_t>(amount);
    for (uintptr_t base = 0xC0; base < 0xC0 + 8 * 0xC; base += 0xC)
    {
        if (*reinterpret_cast<uint32_t *>(bytes + base) != key)
            continue;
        int32_t count = static_cast<int32_t>(*reinterpret_cast<uint32_t *>(bytes + base + 4));
        const int32_t taken = count < remaining ? count : remaining;
        count -= taken;
        *reinterpret_cast<uint32_t *>(bytes + base + 4) = static_cast<uint32_t>(count);
        if (count == 0)
            *reinterpret_cast<uint32_t *>(bytes + base) = 0;
        remaining -= taken;
    }
    if ((*reinterpret_cast<uint32_t *>(bytes + 0x14) & 0x400u) != 0)
        ((void (CC_THISCALL *)(void *, int))VFUNC(this, 37))(this, 1);
    return static_cast<uint32_t>(remaining);
}

/* 0x468780 (thiscall, no arguments; returns bool). See CTransportShip.hpp. The name is a guess. */
bool game::simulation::CTransportShip::HasAnyCount()
{
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(this);
    for (uintptr_t base = 0xC4; base < 0xC4 + 8 * 0xC; base += 0xC)
    {
        if (*reinterpret_cast<const uint32_t *>(bytes + base) != 0)
            return true;
    }
    return false;
}

uint32_t CC_THISCALL S4R_CTransportShip_ConsumeCountForKey(game::simulation::CTransportShip *self, uint32_t key, uint32_t amount)
{
    const uint32_t r = self->ConsumeCountForKey(key, amount);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CTransportShip_HasAnyCount(game::simulation::CTransportShip *self)
{
    const bool r = self->HasAnyCount();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x468A60 (thiscall, no arguments; ret 0). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::DrainAllKeys()
{
    for (uint32_t key = 0; key < 0x2B; ++key)
    {
        const uint32_t total = SumCountsForKey(key);
        if (total != 0)
            ConsumeCountForKey(key, total);
    }
    uint8_t *bytes = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<uint32_t *>(bytes + 0x14) &= 0xFFFCFFFFu;
}

/* 0x468A40 (thiscall, no arguments; ret 0). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::DrainIfAnyCount()
{
    if (HasAnyCount())
        DrainAllKeys();
}

void CC_THISCALL S4R_CTransportShip_DrainAllKeys(game::simulation::CTransportShip *self)
{
    self->DrainAllKeys();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTransportShip_DrainIfAnyCount(game::simulation::CTransportShip *self)
{
    self->DrainIfAnyCount();
    S4R_NO_TAIL_JUMP();
}

/* 0x468D60 (virtual slot 37, ret 4). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::SendCargoEvent(bool alt)
{
    game::info::CVehicleLoadInfo &info = game::info::CVehicleLoadInfo::Instance();
    uint8_t *record = reinterpret_cast<uint8_t *>(&info);
    /* 0x794389: the byte at record +0xF9, cleared first (its name is not known) */
    record[0xF9] = 0;
    info.firstDword = 0x16;
    const uint8_t *self8 = reinterpret_cast<const uint8_t *>(this);
    for (uint32_t k = 0; k < 8; ++k)
    {
        *reinterpret_cast<uint32_t *>(record + 0x08 + 12 * k) = *reinterpret_cast<const uint32_t *>(self8 + 0xC0 + 12 * k);
        *reinterpret_cast<uint32_t *>(record + 0x0C + 12 * k) = *reinterpret_cast<const uint32_t *>(self8 + 0xC4 + 12 * k);
    }
    engine::IEventEngine *events = engine::IEventEngine::Current();
    engine::CEvn_Event ev(alt ? 0x25Cu : 0x25Au, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&info)));
    events->SendAMessage(ev);
}

void CC_THISCALL S4R_CTransportShip_SendCargoEvent(game::simulation::CTransportShip *self, bool alt)
{
    self->SendCargoEvent(alt);
    S4R_NO_TAIL_JUMP();
}

static game::simulation::ObjectBase *TransportObjectOfId(uint32_t id);

/* 0x4687F0 (thiscall, no arguments; ret 0). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::RunSecondaryDispatch()
{
    typedef void(CC_THISCALL *Fn0)(void *);
    typedef void(CC_THISCALL *Fn1)(void *, uint32_t);
    typedef void(CC_THISCALL *Fn2)(void *, uint32_t, uint32_t);
    typedef void(CC_THISCALL *Fn3)(void *, uint32_t, uint32_t, uint32_t);

    uint8_t *self8 = reinterpret_cast<uint8_t *>(this);
    const uint32_t id = *reinterpret_cast<uint16_t *>(self8 + 0x08);

    if (*reinterpret_cast<uint32_t *>(self8 + 0xA8) != 0) {
        game::simulation::ObjectBase *obj = TransportObjectOfId(*reinterpret_cast<uint32_t *>(self8 + 0xA8));
        if (obj != nullptr && obj->kind != game::simulation::ObjectKind::Building)
            obj = nullptr;
        /* with a null object this reads the role (+0x58) as the original does (a fault on Windows) */
        void *target = static_cast<game::simulation::CBuilding *>(obj)->role;
        reinterpret_cast<Fn2>(static_cast<uintptr_t>(0x0043D230u))(target, id, 1u);
    }
    reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x004687D0u))(this, 0u);

    const uint32_t idB = *reinterpret_cast<uint32_t *>(self8 + 0xAC);
    if (idB != 0) {
        game::simulation::ObjectBase *objB = TransportObjectOfId(idB);
        if (objB != nullptr && objB->kind == game::simulation::ObjectKind::Building) {
            reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x004688A0u))(this, 0u);
            reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x004687D0u))(this, idB);
            void *target = static_cast<game::simulation::CBuilding *>(objB)->role;
            reinterpret_cast<Fn3>(static_cast<uintptr_t>(0x0043CFC0u))(target, id, 1u, static_cast<uint32_t>(self8[0xBD]));
            reinterpret_cast<Fn0>(static_cast<uintptr_t>(0x004689F0u))(this);
            return;
        }
        DrainIfAnyCount();
    }
    reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x00468BC0u))(this, 0u);
    reinterpret_cast<Fn0>(static_cast<uintptr_t>(0x00468AC0u))(this);
}

void CC_THISCALL S4R_CTransportShip_RunSecondaryDispatch(game::simulation::CTransportShip *self)
{
    self->RunSecondaryDispatch();
    S4R_NO_TAIL_JUMP();
}

/* 0x4688C0 (thiscall, no arguments; ret 0). See CTransportShip.hpp. The name is a guess. */
void game::simulation::CTransportShip::ClearSecondaryIdAndDispatch()
{
    typedef void(CC_THISCALL *Fn0)(void *);
    typedef void(CC_THISCALL *Fn1)(void *, uint32_t);
    typedef void(CC_THISCALL *Fn2)(void *, uint32_t, uint32_t);

    uint8_t *self8 = reinterpret_cast<uint8_t *>(this);
    const uint32_t id = *reinterpret_cast<uint32_t *>(self8 + 0xAC);
    reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x004688A0u))(this, 0u);
    if (self8[0xB4] == 0)
        return;

    /* the table entry is read without the zero check of TransportObjectOfId, as the original does */
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
    if (obj != nullptr && obj->kind != game::simulation::ObjectKind::Building)
        obj = nullptr;
    /* with a null object this reads the role (+0x58) as the original does (a fault on Windows) */
    void *target = static_cast<game::simulation::CBuilding *>(obj)->role;
    const uint32_t idWord = *reinterpret_cast<uint16_t *>(self8 + 0x08);
    reinterpret_cast<Fn2>(static_cast<uintptr_t>(0x0043D230u))(target, idWord, 1u);
    reinterpret_cast<Fn1>(static_cast<uintptr_t>(0x00468BC0u))(this, 0u);
    reinterpret_cast<Fn0>(static_cast<uintptr_t>(0x00468AC0u))(this);
}

void CC_THISCALL S4R_CTransportShip_ClearSecondaryIdAndDispatch(game::simulation::CTransportShip *self)
{
    self->ClearSecondaryIdAndDispatch();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTransportShip_Write(game::simulation::CTransportShip *self, msvc6::OStream *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x468D40 (slot 47): CShip::ApplyCurrentRecord at its address (0x4677B0), then the kind byte +0x67 goes to +0xBC. */
void game::simulation::CTransportShip::ApplyCurrentRecordAndCopyKind()
{
    CShip::ApplyCurrentRecord();
    *(reinterpret_cast<uint8_t *>(this) + 0xBC) = *(reinterpret_cast<uint8_t *>(this) + 0x67);
}

void CC_THISCALL S4R_CTransportShip_ApplyCurrentRecordAndCopyKind(game::simulation::CTransportShip *self)
{
    self->ApplyCurrentRecordAndCopyKind();
    S4R_NO_TAIL_JUMP();
}

/* the two helpers of the event (not rebuilt): thiscall, no arguments, called at their addresses as the original does */
#define TRANSPORT_EVENT_HELPER_A ((void(CC_THISCALL *)(void *))(uintptr_t)0x004687F0u)
#define TRANSPORT_EVENT_HELPER_B ((void(CC_THISCALL *)(void *))(uintptr_t)0x004688C0u)

/* 0x468CF0 (slot 27): see CTransportShip.hpp. The int at +0xAC is read after the first helper has run, as the original does. */
void game::simulation::CTransportShip::HandleEvent(const CEntityEvent *ev)
{
    if (ev->event == 9 || ev->event == 7) {
        const int32_t a = *reinterpret_cast<const int32_t *>(reinterpret_cast<const uint8_t *>(this) + 0xA8);
        if (ev->data0 == a) {
            TRANSPORT_EVENT_HELPER_A(this);
        }
        const int32_t b = *reinterpret_cast<const int32_t *>(reinterpret_cast<const uint8_t *>(this) + 0xAC);
        if (ev->data0 == b) {
            TRANSPORT_EVENT_HELPER_B(this);
        }
    }
    CShip::HandleEvent(ev);
}

void CC_THISCALL S4R_CTransportShip_HandleEvent(game::simulation::CTransportShip *self, const game::simulation::CEntityEvent *ev)
{
    self->HandleEvent(ev);
    S4R_NO_TAIL_JUMP();
}

/* the kind helper of the transport (not rebuilt): thiscall, no arguments, called at its address as the original does */
#define TRANSPORT_KIND_HELPER_468930 ((void(CC_THISCALL *)(void *))(uintptr_t)0x00468930u)

/* 0x468C00 (slot 36): see CTransportShip.hpp. The clock and the interval are read as the original reads them; the kind byte is
   read again after the walk, because the walk can change it (AdvanceWalkResult). */
void game::simulation::CTransportShip::StepTimerAndWalker()
{
    uint8_t *self8 = reinterpret_cast<uint8_t *>(this);
    const uint32_t clock = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t timer = *reinterpret_cast<const uint32_t *>(self8 + 0xA4);
    const uint32_t interval = *reinterpret_cast<const uint32_t *>(0x005CA4DCu);
    if (timer + interval < clock) {
        const uint32_t id = FindNearbyMarkedObject();
        if (id != 0) {
            AddHealthStep(id);
        }
        *reinterpret_cast<uint32_t *>(self8 + 0xA4) = clock;
    }

    if (*reinterpret_cast<const uint32_t *>(self8 + 0x14) & 0x400u) {
        ((void(CC_THISCALL *)(void *, uint32_t))VFUNC(this, 37))(this, 1u);
    }

    const uint8_t kind = kindByte;
    if (kind == 6) {
        self8[0xBC] = 6;
        StepWalk();
    } else if (kind == 0x11) {
        const uint32_t acc = game::simulation::GetDwordB8(this);
        if (acc != 3 && acc != 4) {
            StepWalk();
        }
    } else if (kind == 0x1B) {
        StepRecordRing();
    }

    const uint8_t bc = self8[0xBC];
    if (kindByte != bc && bc == 6) {
        TRANSPORT_KIND_HELPER_468930(this);
    }
    if (self8[0x64] & 0x40) {
        TRANSPORT_EVENT_HELPER_A(this);
    }
    self8[0xBC] = kindByte;
}

void CC_THISCALL S4R_CTransportShip_StepTimerAndWalker(game::simulation::CTransportShip *self)
{
    self->StepTimerAndWalker();
    S4R_NO_TAIL_JUMP();
}


/* the object of an id: CObjectList has one pointer per id (4 bytes each); an id of 0 gives no object */
static game::simulation::ObjectBase *TransportObjectOfId(uint32_t id)
{
    if (id == 0) {
        return nullptr;
    }
    return game::simulation::CObjectList::Instance()[id];
}

/* 0x468930 (see CTransportShip.hpp): the three task dispatches and the flag helper. The objects are the table entries of the
   three ids; the dispatch takes the object's pointer at +0x58 and the id word at +0x08. */
void game::simulation::CTransportShip::DispatchPendingTasks()
{
    uint8_t *self8 = reinterpret_cast<uint8_t *>(this);
    const uint32_t id = *reinterpret_cast<const uint16_t *>(self8 + 0x08);

    if (self8[0xB4] != 0) {
        game::simulation::ObjectBase *obj = TransportObjectOfId(*reinterpret_cast<const uint32_t *>(self8 + 0xAC));
        if (obj != nullptr && obj->kind == game::simulation::ObjectKind::Building) {
            DispatchTaskKindA(static_cast<game::simulation::CBuilding *>(obj)->role, id, 1u);
        }
    }
    if (self8[0xB5] != 0) {
        game::simulation::ObjectBase *objA = TransportObjectOfId(*reinterpret_cast<const uint32_t *>(self8 + 0xA8));
        if (objA != nullptr && objA->kind == game::simulation::ObjectKind::Building) {
            DispatchTaskKindA(static_cast<game::simulation::CBuilding *>(objA)->role, id, 1u);
        }
        game::simulation::ObjectBase *objB = TransportObjectOfId(*reinterpret_cast<const uint32_t *>(self8 + 0xAC));
        if (objB != nullptr && objB->kind == game::simulation::ObjectKind::Building) {
            DispatchTaskKindB(static_cast<game::simulation::CBuilding *>(objB)->role, id, 1u);
        }
    }
    if (self8[0x124] != 0) {
        self8[0x124] = 0;
        DrainIfAnyCount();
    }
}

void CC_THISCALL S4R_CTransportShip_DispatchPendingTasks(game::simulation::CTransportShip *self)
{
    self->DispatchPendingTasks();
    S4R_NO_TAIL_JUMP();
}

/* 0x4687D0 (direct call; thiscall, one argument; ret 4): mov eax, [esp+4]; mov [ecx+0xA8], eax. The id is stored as it is. */
void game::simulation::CTransportShip::SetIdA8(uint32_t value)
{
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xA8u) = value;
}

void CC_THISCALL S4R_CTransportShip_SetIdA8(game::simulation::CTransportShip *self, uint32_t value)
{
    self->SetIdA8(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x4688A0 (direct call; thiscall, one argument; ret 4): mov eax, [esp+4]; mov [ecx+0xAC], eax. The id is stored as it is. */
void game::simulation::CTransportShip::SetIdAC(uint32_t value)
{
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xACu) = value;
}

void CC_THISCALL S4R_CTransportShip_SetIdAC(game::simulation::CTransportShip *self, uint32_t value)
{
    self->SetIdAC(value);
    S4R_NO_TAIL_JUMP();
}
