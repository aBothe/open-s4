/**
 * @file CShip.cpp
 * @brief CShip: the shared ship step (0x467600).
 *
 * Calls the helpers 0x470E50 (when one of the two flags is set) and 0x46A020, both at their original addresses (not rebuilt).
 * Then, by the byte at +0x65 of the ship: a non-zero byte calls virtual slot 46 (the byte at +0xB8 of the vtable); a zero
 * byte draws the ship's sprite through the graphics object (rebuilt GfxGetImage30, the type data of the ship at +0x60 gives the
 * job and the second job) and sets the globals. The type data is read without a null check, as in the original.
 */
#include "game/objects/CShip.hpp"
#include "resources/CGfxManager.hpp"
#include "game/EntityLoad.hpp"
#include "game/movement/ship/CShipSearch.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/WalkRegistry.hpp"
#include "game/CTextMsgHandler.hpp"

namespace game::simulation {

/* the two flags of the step (bytes): either one runs the helper 0x470E50 (their names are not known) */
#define SHIP_FLAG_A               0x00794C02u
#define SHIP_FLAG_B               0x00794BCCu
/* the helpers of the step (thiscall, no arguments; not rebuilt) */
#define SHIP_HELPER_470E50        0x00470E50u
#define SHIP_HELPER_46A020        0x0046A020u
/* the graphics object (the global CGfxManager) and the result buffer that the sprite is written to */
#define SHIP_GFX_OBJECT           0x00A32A1Cu
#define SHIP_RESULT_ADDR          0x00732C98u
/* the globals that the step sets */
#define SHIP_TABLE_ADDR           0x007D19C4u   /* 48-byte records; the byte at +0 by the high nibble of the byte at +0x20 */
#define SHIP_GLOBAL_F60           0x00732F60u   /* set to 2 */
#define SHIP_GLOBAL_F62           0x00732F62u   /* 1 when (state & 0x80100) == 0x100, else 0 */
#define SHIP_GLOBAL_F63           0x00732F63u   /* the record byte */
#define SHIP_GLOBAL_F64           0x00732F64u   /* the byte at +0x45 */
#define SHIP_GLOBAL_F65           0x00732F65u   /* the byte at +0x44 */
#define SHIP_KIND_BYTE            0x00732CAEu   /* 0x1B when state bit 9 is set, 0x59 when bit 10 is set (else unchanged) */
#define SHIP_FRAME_BYTE           0x00732CACu   /* cleared by the step */
#define SHIP_DWORD_F4             0x00732CF4u   /* 0xFFFE minus the product of two words, unless state bit 25 is set */
/* the fields of the ship */
#define SHIP_OFF_STATE            0x14u         /* state dword (bit 9 and bit 10 select the kind byte, bits 7, 8, 25 are read) */
#define SHIP_OFF_FLAGS20          0x20u         /* byte: low nibble is the frame index, high nibble the record of the table */
#define SHIP_OFF_FLAGS24          0x24u         /* byte: frame2 of the sprite */
#define SHIP_OFF_FLAGS26          0x26u         /* word: the job of the sprite (compared to the type's +0x18) */
#define SHIP_OFF_DIR44            0x44u         /* signed byte: the direction of the sprite (also byte 0x732F65 unsigned) */
#define SHIP_OFF_BYTE45           0x45u         /* byte: copied to 0x732F64 */
#define SHIP_OFF_FLAG64           0x64u         /* byte: bit 3 selects the second sprite path */
#define SHIP_OFF_SPEED65          0x65u         /* byte: non-zero runs virtual slot 46 instead of the sprite */
#define SHIP_OFF_TYPE             0x60u         /* the type data pointer (the job words at +0x18 and +0x1C) */
#define SHIP_OFF_WORD78           0x78u         /* word: factor of the product */
#define SHIP_OFF_WORD7C           0x7Cu         /* word: factor of the product */
#define SHIP_VSLOT_SPRITE         46            /* virtual slot of the speed branch (vtable +0xB8) */

/* the base destructor (CVehicle, 0x469250; thiscall, ret 0; not rebuilt) */
#define SHIP_BASE_DTOR_ADDR       0x00469250u
/* the base load (CVehicle, 0x469300; thiscall, one argument: the stream, ret 4; not rebuilt) */
#define SHIP_BASE_LOAD_ADDR       0x00469300u
/* the ship's vtable (CShip) and the one int of the save at +0xA4 */
#define SHIP_VTBL                 ((void *)0x005CA4E4)
#define SHIP_OFF_LOAD_INT         0xA4u
/* the base writer (CVehicle, 0x469610; thiscall, one argument: the stream; not rebuilt) */
#define SHIP_BASE_WRITE_ADDR      0x00469610u

CShip::~CShip()
{
    ((void (CC_THISCALL *)(void *))(uintptr_t)SHIP_BASE_DTOR_ADDR)(this);
}

/* 0x467510: the load constructor (see CShip.hpp). The vtable is stored after the base load, as the original does. */
CShip *CShip::ConstructForLoad(msvc6::IStream &stream)
{
    ((void (CC_THISCALL *)(void *, msvc6::IStream *))(uintptr_t)SHIP_BASE_LOAD_ADDR)(this, &stream);
    *(void **)this = SHIP_VTBL;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::simulation::ThrowInvalidEntityVersion();
    stream >> ((int *)((uint8_t *)this + SHIP_OFF_LOAD_INT));
    return this;
}

/* 0x4675A0: the save side (see CShip.hpp). The base writer is called at its original address (a CVehicle function). */
void CShip::Write(msvc6::OStream &stream)
{
    ((void (CC_THISCALL *)(void *, msvc6::OStream *))(uintptr_t)SHIP_BASE_WRITE_ADDR)(this, &stream);
    /* each value is ' ' value ' ': two spaces between the 1 and the int, as the original writes them */
    stream << ' ' << 1u << ' ' << ' ' << *(int *)((uint8_t *)this + SHIP_OFF_LOAD_INT) << ' ';
}

void *CShip::Step()
{
    /* the flags: either one runs the helper 0x470E50 */
    if (GAME_VAR(uint8_t, SHIP_FLAG_A) != 0 || GAME_VAR(uint8_t, SHIP_FLAG_B) != 0) {
        ((void(CC_THISCALL *)(void *))(uintptr_t)SHIP_HELPER_470E50)(this);
    }
    ((void(CC_THISCALL *)(void *))(uintptr_t)SHIP_HELPER_46A020)(this);

    if (GAME_VAR(uint8_t, (uintptr_t)this + SHIP_OFF_SPEED65) != 0) {
        ((void(CC_THISCALL *)(void *))VFUNC(this, SHIP_VSLOT_SPRITE))(this);
    } else {
        const uint8_t *type = (const uint8_t *)GAME_VAR(void *, (uintptr_t)this + SHIP_OFF_TYPE);
        const uint8_t a = (uint8_t)(GAME_VAR(uint8_t, (uintptr_t)this + SHIP_OFF_FLAGS20) & 0x0Fu);
        const uint32_t typeJob18 = *(const uint32_t *)(type + 0x18);
        const uint32_t typeJob1C = *(const uint32_t *)(type + 0x1C);
        const int32_t dir = (int8_t)GAME_VAR(uint8_t, (uintptr_t)this + SHIP_OFF_DIR44);
        const uint16_t word26 = GAME_VAR(uint16_t, (uintptr_t)this + SHIP_OFF_FLAGS26);
        resources::CGfxManager *gfx = static_cast<resources::CGfxManager *>(GAME_VAR(void *, SHIP_GFX_OBJECT));
        uintptr_t *out = (uintptr_t *)(uintptr_t)SHIP_RESULT_ADDR;

        if (GAME_VAR(uint8_t, (uintptr_t)this + SHIP_OFF_FLAG64) & 8) {
            /* the second path: the job is the type's +0x1C when the word at +0x26 equals the type's +0x18 */
            const uint32_t job = (word26 == typeJob18) ? typeJob1C : word26;
            S4R_GfxGetImage30(gfx, out, a, job, (unsigned)dir, 0, 0, 0);
        } else {
            const uint8_t frame2 = GAME_VAR(uint8_t, (uintptr_t)this + SHIP_OFF_FLAGS24);
            S4R_GfxGetImage30(gfx, out, a, typeJob1C, (unsigned)dir, 0, typeJob18, frame2);
        }
    }

    /* the common tail: the sprite's record and the globals */
    const uint8_t high = (uint8_t)(GAME_VAR(uint8_t, (uintptr_t)this + SHIP_OFF_FLAGS20) >> 4);
    const uint8_t *record = (const uint8_t *)(uintptr_t)(SHIP_TABLE_ADDR + 48u * high);
    GAME_VAR(uint8_t, SHIP_GLOBAL_F63) = record[0];
    GAME_VAR(uint8_t, SHIP_GLOBAL_F65) = GAME_VAR(uint8_t, (uintptr_t)this + SHIP_OFF_DIR44);
    GAME_VAR(uint8_t, SHIP_GLOBAL_F64) = GAME_VAR(uint8_t, (uintptr_t)this + SHIP_OFF_BYTE45);
    GAME_VAR(uint8_t, SHIP_GLOBAL_F60) = 2;
    const uint32_t state = GAME_VAR(uint32_t, (uintptr_t)this + SHIP_OFF_STATE);
    GAME_VAR(uint8_t, SHIP_GLOBAL_F62) = (uint8_t)(((state & 0x00080100u) == 0x100u) ? 1 : 0);
    if (state & 0x00000200u) {
        GAME_VAR(uint8_t, SHIP_KIND_BYTE) = 0x1B;
    } else if (state & 0x00000400u) {
        GAME_VAR(uint8_t, SHIP_KIND_BYTE) = 0x59;
    }
    GAME_VAR(uint8_t, SHIP_FRAME_BYTE) = 0;
    if ((state & 0x02000000u) == 0) {
        const uint32_t product = (uint32_t)GAME_VAR(uint16_t, (uintptr_t)this + SHIP_OFF_WORD7C)
                               * (uint32_t)GAME_VAR(uint16_t, (uintptr_t)this + SHIP_OFF_WORD78);
        GAME_VAR(uint32_t, SHIP_DWORD_F4) = 0x0000FFFEu - product;
    }
    return (void *)(uintptr_t)SHIP_RESULT_ADDR;
}

}

/* 0x4677B0 (see CShip.hpp): the record at the index byte +0x6C (1-based, in the 24-byte table whose first entry is at +0x8C)
   goes to ApplyRecord; then, by the kind byte +0x67 (6..36), the record is walked to its position or the flag is cleared. */
void game::simulation::CShip::ApplyCurrentRecord()
{
    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    uint8_t *first = *reinterpret_cast<uint8_t **>(self + 0x8C);
    uint8_t *rec = nullptr;
    if (self[0x6C] != 0) {
        rec = first + 24 * self[0x6C] - 24;
    }
    ApplyRecord(rec);
    if (rec == nullptr) {
        /* no record: only the virtual slot 36 of this runs (0x46787D) */
        ((void (CC_THISCALL *)(void *))VFUNC(this, 36))(this);
        return;
    }

    /* the switch on the kind byte minus 6 (0x467801..0x467889); kinds outside 6..36 take the default */
    static const uint8_t kKindCase[31] = {0, 0, 1, 4, 4, 4, 4, 4, 4, 4, 4, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3};
    const uint32_t index = static_cast<uint32_t>(self[0x67]) - 6u;
    const uint8_t kase = index <= 0x1E ? kKindCase[index] : 4;
    switch (kase) {
    case 1: {
        /* 0x467801 (kind 8): when a word of the record's position is negative, the position of this (low word x, high word
           y) goes into the record, then the walk below */
        int16_t &wx = *reinterpret_cast<int16_t *>(rec + 0xA);
        int16_t &wy = *reinterpret_cast<int16_t *>(rec + 0xC);
        if (wx < 0 || wy < 0) {
            const int32_t p = *reinterpret_cast<int32_t *>(self + 0x18);
            wx = static_cast<int16_t>(p & 0xFFFF);
            wy = static_cast<int16_t>(p >> 16);
        }
        [[fallthrough]];
    }
    case 0: {
        /* 0x467829 (kinds 6 and 7, and the fall-through of kind 8): the kind byte from the type's +0x24, the walker's slot 2
           is given the packed position (y << 16) + x and flags 0, then slot 36 */
        const int16_t wx = *reinterpret_cast<int16_t *>(rec + 0xA);
        const int16_t wy = *reinterpret_cast<int16_t *>(rec + 0xC);
        const int32_t pos = (static_cast<int32_t>(wy) << 16) + static_cast<int32_t>(wx);
        self[0x67] = *(static_cast<uint8_t *>(typeData) + 0x24);
        game::movement::CWalking *w = walker;
        ((void (CC_THISCALL *)(void *, int, int))VFUNC(w, 2))(w, pos, 0);
        ((void (CC_THISCALL *)(void *))VFUNC(this, 36))(this);
        return;
    }
    case 2:
        /* 0x46787D (kind 17): only slot 36 */
        ((void (CC_THISCALL *)(void *))VFUNC(this, 36))(this);
        return;
    case 3: {
        /* 0x467857 (kind 36): clears the flag 0x100 of field14, then 0x46C350 with the id, its object at 0x731EF8 (the address) */
        field14 &= ~0x100;
        ((void (CC_THISCALL *)(void *, unsigned))0x0046C350)(reinterpret_cast<void *>(0x00731EF8), static_cast<unsigned>(id));
        return;
    }
    default:
        /* 0x467874: the record is applied as none, then slot 36 */
        ApplyRecord(nullptr);
        ((void (CC_THISCALL *)(void *))VFUNC(this, 36))(this);
        return;
    }
}

void CC_THISCALL S4R_CShip_ApplyCurrentRecord(game::simulation::CShip *self)
{
    self->ApplyCurrentRecord();
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_CShip_Step(game::simulation::CShip *self)
{
    void *result = self->Step();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::simulation::CShip *CC_THISCALL S4R_CShip_ConstructForLoad(game::simulation::CShip *self, msvc6::IStream *stream)
{
    self->ConstructForLoad(*stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

void CC_THISCALL S4R_CShip_Write(game::simulation::CShip *self, msvc6::OStream *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CShip_Dtor(game::simulation::CShip *self)
{
    self->~CShip();
    S4R_NO_TAIL_JUMP();
}

game::simulation::CShip *CC_THISCALL S4R_CShip_DeletingDtor(game::simulation::CShip *self, int flags)
{
    self->~CShip();
    if (flags & 1) {
        operator delete(self);
    }
    return self;
}

/* 0x467730 (thiscall, no arguments; ret 0; CShip vtable slot 36). The clock is the dword at +0x20 of the object at 0xA32A04.
   When the timer (the int at +0xA4) plus 20 is below the clock (unsigned), the vehicle's FindNearbyMarkedObject runs, a found id
   goes to AddHealthStep (the original pushes it to 0x467D00), and the timer becomes the clock. Then the kind byte (+0x67):
   6 calls the walker's slot 3 with the position (+0x18) and AdvanceWalkResult(result, 0); 0x11 calls the walker's slot 4 with the
   position and 0, then AdvanceWalkResult(result, 0); 0x1B runs StepRecordRing; other kinds do nothing. The walker is the
   MovingEntity field at +0x54 and is used without a null check, as in the original. */
void game::simulation::CShip::StepTimerAndWalker()
{
    uint8_t *self8 = reinterpret_cast<uint8_t *>(this);
    const uint8_t *clockObj = *reinterpret_cast<const uint8_t *const *>(0x00A32A04);
    const uint32_t clock = *reinterpret_cast<const uint32_t *>(clockObj + 0x20);
    const uint32_t timer = *reinterpret_cast<const uint32_t *>(self8 + 0xA4);
    if (timer + 0x14u < clock) {
        const uint32_t id = FindNearbyMarkedObject();
        if (id != 0) {
            AddHealthStep(id);
        }
        *reinterpret_cast<uint32_t *>(self8 + 0xA4) = clock;
    }
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(self8 + 0x18);
    const uint8_t kind = kindByte;
    if (kind == 6) {
        const uint32_t result = ((uint32_t(CC_THISCALL *)(void *, uint32_t))VFUNC(walker, 3))(walker, pos);
        AdvanceWalkResult(result, 0);
    } else if (kind == 0x11) {
        const uint32_t result = ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t))VFUNC(walker, 4))(walker, pos, 0);
        AdvanceWalkResult(result, 0);
    } else if (kind == 0x1B) {
        StepRecordRing();
    }
}

void CC_THISCALL S4R_CShip_StepTimerAndWalker(game::simulation::CShip *self)
{
    self->StepTimerAndWalker();
    S4R_NO_TAIL_JUMP();
}

/* 0x4674C0 (slot 37): ret 4, the argument is dropped */
void game::simulation::CShip::NoOp37(uint32_t arg)
{
    (void)arg;
}

/* 0x4674D0 (slot 38): a bare ret */
void game::simulation::CShip::NoOp38()
{
}

void CC_THISCALL S4R_CShip_NoOp37(game::simulation::CShip *self, uint32_t arg)
{
    self->NoOp37(arg);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CShip_NoOp38(game::simulation::CShip *self)
{
    self->NoOp38();
    S4R_NO_TAIL_JUMP();
}

/* 0x46A520: the helper that the ship events call. It is thiscall: it reads its object from ecx (mov esi, ecx at its entry), takes
   three stack arguments and pops them (ret 0xC), and returns a byte bool. Not rebuilt; the call goes to its address. */
#define SHIP_EVENT_HELPER ((uint8_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))(uintptr_t)0x0046A520u)
/* the global bool 0x731EF4, the same byte CVehicle reads after its events (VEHICLE_GLOBAL_WRITE_BOOL in CVehicle.cpp) */
#define SHIP_EVENT_FLAG GAME_VAR(uint8_t, 0x00731EF4)

/* 0x46A8F0 (slot 27): see CShip.hpp. Event 0xD passes (data1, data2, data0); event 0x11 of type 0xD passes (x, y, data0). */
void game::simulation::CShip::HandleEvent(const CEntityEvent *ev)
{
    if (ev->event == 0xD) {
        const uint8_t r = SHIP_EVENT_HELPER(this, static_cast<uint32_t>(ev->data1), static_cast<uint32_t>(ev->data2),
                                            static_cast<uint32_t>(ev->data0));
        SHIP_EVENT_FLAG |= r;
        return;
    }
    if (ev->event == 0x11 && ev->type == 0xD) {
        const uint32_t x = static_cast<uint32_t>(ev->data1) & 0xFFFFu;
        const uint32_t y = static_cast<uint32_t>(ev->data1 >> 16); /* sar: the high word is signed */
        const uint8_t r = SHIP_EVENT_HELPER(this, x, y, static_cast<uint32_t>(ev->data0));
        SHIP_EVENT_FLAG |= r;
    }
}

void CC_THISCALL S4R_CShip_HandleEvent(game::simulation::CShip *self, const game::simulation::CEntityEvent *ev)
{
    self->HandleEvent(ev);
    S4R_NO_TAIL_JUMP();
}

/* the map width in cells (the row stride of the cell index) and the cell's id table (one word per cell, indexed y * width + x) */
#define SHIP_MAP_WIDTH GAME_VAR(int32_t, 0x006829A8)
#define SHIP_CELL_IDS  GAME_VAR(uint16_t *, 0x00681E08)
/* the six packed steps (y << 16 | x) of the directions, read by MoveToNeighbour */
#define SHIP_STEP_TABLE ((int32_t *)0x005F7FC8)

/* 0x467BC0 (slot 49): see CShip.hpp. The index and the id word are taken before the registration, as the original does. */
void game::simulation::CShip::RegisterCellAndSetId(uint32_t pos)
{
    const uint16_t objectId = id;
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    const int32_t index = y * SHIP_MAP_WIDTH + static_cast<int32_t>(pos & 0xFFFFu);
    game::movement::ship::CShipSearch::RegisterAndMark(game::map::MapPosition(static_cast<int>(pos)));
    SHIP_CELL_IDS[index] = objectId;
}

void CC_THISCALL S4R_CShip_RegisterCellAndSetId(game::simulation::CShip *self, uint32_t pos)
{
    self->RegisterCellAndSetId(pos);
    S4R_NO_TAIL_JUMP();
}

/* the local player's number (the global at 0x7D2080, the same as ROLE_PLAYER) and the text message shown when the object is removed */
#define SHIP_LOCAL_PLAYER GAME_VAR(int, 0x007D2080)
#define SHIP_REMOVED_TEXT 0x9A7

/* 0x467C00 (slot 50): see CShip.hpp. The index is taken before the removal; the message uses the object's own position (+0x18). */
void game::simulation::CShip::UnregisterCellAndClearId(uint32_t pos)
{
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    const int32_t index = y * SHIP_MAP_WIDTH + static_cast<int32_t>(pos & 0xFFFFu);
    game::movement::ship::CShipSearch::RemoveAndRecompute(game::map::MapPosition(static_cast<int>(pos)));
    SHIP_CELL_IDS[index] = 0;
    const int player = static_cast<int>(byte20 >> 4);
    if (player == SHIP_LOCAL_PLAYER) {
        const int packed = static_cast<int>(this->pos);
        game::CTextMsgHandler::ShowMessageAt(SHIP_REMOVED_TEXT, player, packed & 0xFFFF, packed >> 16);
    }
}

/* 0x4678C0 (thiscall, one argument; ret 4): see the header. The order of the writes is the original's: the old cell id is
   cleared, the new one set, the heading turned, the position stored, the step byte cleared (MovingEntity::ClearByte, 0x47A030,
   sets stepRemaining to 0xFF), then the registry is updated with the old position. */
void game::simulation::CShip::MoveToNeighbour(uint32_t arg)
{
    const int dir = static_cast<int>(arg & 0xFu);
    if (dir >= 6) {
        pad64[0] = static_cast<uint8_t>(arg);
        return;
    }
    const game::map::MapPosition oldPos = pos;
    const unsigned oldCell = this->CellIndex();
    const int32_t target = SHIP_STEP_TABLE[dir] + static_cast<int32_t>(static_cast<int>(oldPos));
    const unsigned newCell = static_cast<unsigned>(((target >> 16) * SHIP_MAP_WIDTH) + (target & 0xFFFF));

    game::movement::CWalking *w = walker;
    if (!((uint8_t(CC_THISCALL *)(void *, int))VFUNC(w, 5))(w, static_cast<int>(newCell))) {
        pad64[0] = static_cast<uint8_t>(arg);
        return;
    }
    if (!((uint8_t(CC_THISCALL *)(void *, int))VFUNC(w, 6))(w, static_cast<int>(newCell))) {
        pad64[0] = static_cast<uint8_t>(arg);
        return;
    }
    if (!game::movement::ship::CShipSearch::RemoveAndRegister(game::map::MapPosition(target), oldPos)) {
        pad64[0] = static_cast<uint8_t>((arg | 0x88u) & 0xFFu);
        return;
    }
    SHIP_CELL_IDS[oldCell] = 0;
    SHIP_CELL_IDS[newCell] = id;
    if (dir != static_cast<int8_t>(heading))
        TurnToHeading(dir);
    pos = game::map::MapPosition(target);
    stepRemaining = 0xFF;
    game::movement::WalkRegistry::UpdateRegistration(hdr, oldPos);
    pad64[0] = static_cast<uint8_t>(arg);
}

void CC_THISCALL S4R_CShip_MoveToNeighbour(game::simulation::CShip *self, uint32_t arg)
{
    self->MoveToNeighbour(arg);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CShip_UnregisterCellAndClearId(game::simulation::CShip *self, uint32_t pos)
{
    self->UnregisterCellAndClearId(pos);
    S4R_NO_TAIL_JUMP();
}
