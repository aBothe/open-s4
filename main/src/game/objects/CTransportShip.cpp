/**
 * @file CTransportShip.cpp
 * @brief CTransportShip: virtual slot 5 (0x468E20), the ship step and the health frame of the transport ship.
 *
 * The ship step 0x467600 is called at its original address (not rebuilt yet). The state word at +0x14 is read after
 * the step, as in the original. The frame byte goes to 0x732CAC; the returned address is 0x732C98.
 */
#include "game/objects/CTransportShip.hpp"

namespace game::simulation {

/* the state word at +0x14 and its bit that selects the frame store (test ah, 4 = mask 0x400) */
#define TRANSPORT_STATE_OFFSET    0x14u
#define TRANSPORT_FRAME_FLAG      0x00000400u
/* the frame byte of the transport ship and the address of the returned result */
#define TRANSPORT_FRAME_BYTE      ((uint8_t *)(uintptr_t)0x00732CACu)
#define TRANSPORT_RESULT_ADDR     0x00732C98u

void *CTransportShip::StepAndSetFrame()
{
    Step();
    const uint32_t state = *(const uint32_t *)((const uint8_t *)this + TRANSPORT_STATE_OFFSET);
    if (state & TRANSPORT_FRAME_FLAG) {
        *TRANSPORT_FRAME_BYTE = (uint8_t)HealthFrame();
    }
    return (void *)(uintptr_t)TRANSPORT_RESULT_ADDR;
}

}

void *CC_THISCALL S4R_CTransportShip_StepAndSetFrame(game::simulation::CTransportShip *self)
{
    void *result = self->StepAndSetFrame();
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
