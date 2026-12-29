/* CBarrackRole.cpp - CBarrackRole (CBarrackRole.hpp): 0x41E030 (slot 5), 0x41D6E0 (slot 2, the scalar deleting destructor), 0x41D700 (its body),
   0x41D6A0 (slot 0), 0x41D6B0 (slot 10), 0x41D6C0 (slot 11), 0x41D680 (slot 17), 0x41DAF0 (slot 19), 0x41E3B0 (slot 20),
   0x41D6D0 (slot 23), 0x41D690 (slot 28), 0x41D920 (slot 7, the footprint lookup), 0x41D850 (slot 1, the dump),
   0x41D960 (slot 6, the start with the piles), 0x41E220 (slot 22, the event), 0x41DB60 (slot 3, the step). */
#include "game/info/CBarracksInfo.hpp"
#include "game/map/TileRecord.hpp"
#include "game/ecosector/KeySlot.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/buildings/BuildingFootprintTable.hpp"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameType.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"

/* game globals and original functions */
#define BARRACK_FOOTPRINT_SIZE 0x350u                                   /* the size of a footprint record */
#define BARRACK_FOOTPRINT_KIND 83u                                      /* the index step of the object's kind (byte +0x20 & 0xF) */
#define BARRACK_SLOT28_VALUE   11                                       /* the value of slot 28 */

namespace game {
namespace roles {
namespace buildings {

/* 0x41D700 (thiscall, no arguments; ret 0): the destructor body */
void CBarrackRole::DestructorBody()
{
    CALL_OPERATOR_DELETE((void *)ids);
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x41D6E0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CBarrackRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
    return this;
}

/* 0x41D850 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump (0x429070, IBuildingRole::Dump),
   then " 3 ", " mode " (the byte at +0x17C as an int), " count " (the number of ids; 0 when the vector is empty), then
   " id " for each id (16-bit values). */
void CBarrackRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(3) << (char)(' ');
    s << (char)(' ') << (int)mode << (char)(' ');
    uint8_t count = ids ? (uint8_t)(idsEnd - ids) : 0;
    s << (char)(' ') << (int)count << (char)(' ');
    for (int i = 0; i < count; i++)
        s << (char)(' ') << (unsigned short)ids[i] << (char)(' ');
}

/* 0x41D6A0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CBarrackRole::TypeId()
{
    return CBarrackRole::GlobalTypeId();
}

/* 0x41D6B0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CBarrackRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x41D6C0 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CBarrackRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x41D680 (thiscall, one argument; ret 4): virtual slot 17 */
void CBarrackRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x41DAF0 (thiscall, two arguments; ret 8): virtual slot 19 */
bool CBarrackRole::ReturnTrueSlot19(int a, int b)
{
    (void)a;
    (void)b;
    return true;
}

/* 0x41E3B0 (thiscall, one argument; ret 4): virtual slot 20 */
void CBarrackRole::NoOpSlot20(int unused)
{
    (void)unused;
}

/* 0x41D6D0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CBarrackRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x41D690 (thiscall, no arguments; ret 0): virtual slot 28 */
int CBarrackRole::ReturnConstSlot28()
{
    return BARRACK_SLOT28_VALUE;
}

/* 0x41D920 (thiscall, one argument: the object; ret 4): virtual slot 7. The index is 83 * (byte +0x20 & 0xF) + the word at
   +0xC of the object; the record is 848 (0x350) bytes. */
void CBarrackRole::SelectFootprint(game::simulation::ObjectBase *obj)
{
    const game::RaceKind kind = obj->Race();
    uint16_t word0C = obj->type;
    uint32_t index = BARRACK_FOOTPRINT_KIND * static_cast<unsigned>(kind) + word0C;
    footprint = BuildingFootprintTable::Records() + BARRACK_FOOTPRINT_SIZE * index;
}

}
}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

CC_THISCALL game::roles::IBuildingRole *S4R_CBarrackRole_ScalarDeleting(game::roles::buildings::CBarrackRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CBarrackRole_DestructorBody(game::roles::buildings::CBarrackRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CBarrackRole_TypeId(game::roles::buildings::CBarrackRole *self)
{
    int r = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot10(game::roles::buildings::CBarrackRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot11(game::roles::buildings::CBarrackRole *self)
{
    bool r = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot17(game::roles::buildings::CBarrackRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBarrackRole_ReturnTrueSlot19(game::roles::buildings::CBarrackRole *self, int a, int b)
{
    bool r = self->ReturnTrueSlot19(a, b);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CBarrackRole_Dump(game::roles::buildings::CBarrackRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot20(game::roles::buildings::CBarrackRole *self, int unused)
{
    self->NoOpSlot20(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBarrackRole_NoOpSlot23(game::roles::buildings::CBarrackRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

/* 0x41DB00 (thiscall, one argument: the key; ret 4): virtual slot 13 (see the header) */
uint32_t game::roles::buildings::CBarrackRole::FindIdWhereValue(int key)
{
    if (ids == nullptr)
        return 0;
    const uint32_t count = static_cast<uint32_t>(idsEnd - ids);
    for (uint32_t i = 0; i < count; ++i) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[ids[i]];
        void **vt = *reinterpret_cast<void ***>(object);
        if (((int32_t (CC_THISCALL *)(void *))vt[15])(object) == key)
            return ids[i];
    }
    return 0;
}

CC_THISCALL uint32_t S4R_CBarrackRole_FindIdWhereValue(game::roles::buildings::CBarrackRole *self, int key)
{
    auto result = self->FindIdWhereValue(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CBarrackRole_ReturnConstSlot28(game::roles::buildings::CBarrackRole *self)
{
    int r = self->ReturnConstSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CBarrackRole_SelectFootprint(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj)
{
    self->SelectFootprint(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x41E030 (thiscall, two arguments: the object, the out block; ret 8): virtual slot 5 (see the header) */
void game::roles::buildings::CBarrackRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddListedRecords(ids, idsEnd, next);
}

CC_THISCALL void S4R_CBarrackRole_StepAndDraw(game::roles::buildings::CBarrackRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

/* 0x41D960 (thiscall, one argument: the object; ret 4): virtual slot 6 (see the header). The original's EH frame (0x5B2158)
   only guards the local object of the flag 0x1000 branch; it has no catch block, so it is not reproduced. */
void game::roles::buildings::CBarrackRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                                                      /* 0x42A160 */
    mode = 2;
    for (int i = 0; i < static_cast<int8_t>(footprint[0x39]); ++i) {
        const int recX = static_cast<int8_t>(footprint[0x3C + 0x10 * i]);
        const int recY = static_cast<int8_t>(footprint[0x3D + 0x10 * i]);
        const int recKind = static_cast<int8_t>(footprint[0x3E + 0x10 * i]);
        const int recRole = static_cast<int8_t>(footprint[0x3F + 0x10 * i]);
        const int x = recX + obj->pos.X();
        const int y = recY + obj->pos.Y();
        const uint32_t pile = static_cast<uint32_t>(game::simulation::CPileManager::Instance()->Create(
            x, y, static_cast<uint8_t>(recKind), 0, static_cast<unsigned>(recRole), 0, 0, 0, 0));
        GivePileToOwner(game::simulation::CObjectList::Instance()[pile], obj->id);   /* 0x41A400 */
        /* the cell word of the pile's cell (the table at 0x6829A4, the row stride at 0x6829A8) goes to 0x402DB0 when nonzero */
        const int32_t width = game::map::Landscape::Get().Size();
        const uint16_t cellWord = game::map::Landscape::Get().ObjectStore()[y * width + x];
        if (cellWord != 0)
            game::simulation::CPile::IdIfPile(cellWord);                            /* the result is not used */
        InsertOneWord(reinterpret_cast<uint8_t *>(this) + 0x180, idsEnd, static_cast<int>(pile));
    }
    if (obj->HasFlag(game::simulation::ObjectFlags::Selected))
        CallSlot22(obj, 0);
    if (obj->HasFlag(game::simulation::ObjectFlags::Working)) {
        /* the local object of the original: vptr 0x5C2524, 8, 0, the owner id, 0, 0 (its type is not known) */
        struct {
            void    *vtable;
            uint32_t cap;
            uint32_t zero08;
            uint32_t ownerId;
            uint32_t zero10;
            uint32_t zero14;
        } local;
        local.vtable = reinterpret_cast<void *>(0x005C2524u);
        local.cap = 8;
        local.zero08 = 0;
        local.ownerId = ownerId;
        local.zero10 = 0;
        local.zero14 = 0;
        ((void (CC_THISCALL *)(void *, void *))VFUNC(obj, 31))(obj, &local);
    }
    obj->RegisterForLogicUpdate(0x1F);
}

/* 0x41E220 (thiscall, two arguments: the object and the flag; ret 8; returns the event engine's answer in al): virtual slot 22
   (see the header). The original's EH frame (0x5B21B9) has no catch block and no unwind action on the normal path; it is not
   reproduced. */
uint8_t game::roles::buildings::CBarrackRole::Slot22(game::simulation::ObjectBase *obj, int flag)
{
    game::roles::buildings::CBarrackRole::StatKind() = 7;
    game::roles::buildings::CBarrackRole::StatRace() = static_cast<uint8_t>(obj->Race());
    game::roles::buildings::CBarrackRole::StatTypeLow() = static_cast<uint8_t>(obj->type);
    game::roles::buildings::CBarrackRole::StatByteB() = 1;
    game::roles::buildings::CBarrackRole::StatWorking() = obj->HasFlag(game::simulation::ObjectFlags::Working) ? 1 : 0;
    game::roles::buildings::CBarrackRole::StatByteD() = 0;
    const int player = static_cast<int>(obj->Player());
    game::roles::buildings::CBarrackRole::StatCount0() = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 0));
    game::roles::buildings::CBarrackRole::StatCount1() = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 1));
    game::roles::buildings::CBarrackRole::StatByteA() = hasTarget;
    if (hasTarget != 0)
        game::roles::buildings::CBarrackRole::StatFootprint() = footprint[0x1DE];
    /* the ids: slot 10 and slot 15 of each id's object (the bytes go two apart, the first at 0x794245, the second at 0x794244) */
    for (uint32_t i = 0; ids != nullptr; ++i) {
        if (i >= static_cast<uint32_t>(idsEnd - ids))
            break;
        game::simulation::ObjectBase *first = game::simulation::CObjectList::Instance()[ids[i]];
        reinterpret_cast<uint8_t *>((reinterpret_cast<uintptr_t>(&::game::info::CBarracksInfo::Instance()) + 0x15u))[2 * i] =
            static_cast<uint8_t>(first->CallGetHealth());
        game::simulation::ObjectBase *second = game::simulation::CObjectList::Instance()[ids[i]];
        reinterpret_cast<uint8_t *>((reinterpret_cast<uintptr_t>(&::game::info::CBarracksInfo::Instance()) + 0x14u))[2 * i] =
            static_cast<uint8_t>(second->CallSlot15());
    }
    /* the event: a CEvn_Event of the original's stack layout (0x24 bytes: the 0x18 of CEvn_Event, then the dword at +0x20) */
    struct {
        void    *vtable;
        uint32_t type;
        uint32_t wParam;
        uint32_t lParam;
        uint32_t extra;
        uint8_t  handled;
        uint8_t  pad15[0x0B];
        uint32_t tail20;
    } ev;
    engine::IEventEngine *events = engine::IEventEngine::Current();
    ev.vtable = CEvn_Event_vftable;
    ev.type = (static_cast<uint8_t>(flag) != 0) ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    ev.wParam = 0;
    ev.lParam = reinterpret_cast<uintptr_t>(&::game::info::CBarracksInfo::Instance());
    /* extra: the first word of the event engine's current handle, 0 when there is none (the same as the inline constructor) */
    void **target = events != nullptr ? events->CurrentHandle() : nullptr;
    ev.extra = target != nullptr ? static_cast<uint32_t>(reinterpret_cast<uintptr_t>(*target)) : 0;
    ev.handled = 0;
    ev.tail20 = 0;
    const bool sent = events->SendAMessage(*reinterpret_cast<engine::CEvn_Event *>(&ev));
    return sent ? 1 : 0;
}

namespace game {
namespace roles {
namespace buildings {

/* 0x41D610 (cdecl, one argument: the kind; plain ret; static). The kind's class byte at 0x72E0B4 gives the rank: 2 gives 0, 3
   gives 1, 4 gives 2. Any other class gives -1 (the listing's compare, neg, sbb and and steps give -1 for every other byte). */
int32_t CBarrackRole::RankOfKind(int32_t kind)
{
    const uint8_t klass = game::simulation::TypeByteTable::Entries()[kind];
    if (klass == static_cast<uint8_t>(game::simulation::ObjectClass::Swordsman))
        return 0;
    if (klass == static_cast<uint8_t>(game::simulation::ObjectClass::Bowman))
        return 1;
    if (klass == static_cast<uint8_t>(game::simulation::ObjectClass::SpecialUnit))
        return 2;
    return -1;
}

/* 0x41D5A0 (cdecl, one argument: the kind; plain ret; static). The index kind - 0x1D (unsigned) selects a class byte in the
   table below; the class gives an entry of the result table: classes 0, 1, 2, 3, 4 give 1, 2, 3, 4, 0. An index above 0x22
   gives 0 (the listing's ja to the xor eax). */
int32_t CBarrackRole::StepPriority(int32_t kind)
{
    static const uint8_t kClassOfIndex[35] = {
        0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 3,
        4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
        0, 1, 2 };
    static const int32_t kResultOfClass[5] = { 1, 2, 3, 4, 0 };
    const uint32_t index = static_cast<uint32_t>(kind) - 0x1Du;
    if (index > 0x22u)
        return 0;
    return kResultOfClass[kClassOfIndex[index]];
}

namespace {

/* the calls of the step into the original (none of them is rebuilt); the calling conventions are those of the disassembly:
   the others are thiscall (the object in ecx) */

/* 0x41A910 (thiscall, three arguments: the id, the amount, the flag; ret 0xC) on a pile */
void StepPileCall(game::simulation::ObjectBase *pile, int32_t id, int32_t amount, int32_t flag)
{
    static_cast<game::simulation::CPile *>(static_cast<void *>(pile))->AddEntry(id, amount, flag);
}

/* 0x454770 and 0x454780 (thiscall, no arguments; ret 0): the settler's calls with the flag 3 and 4 */
void StepSettlerCall(game::simulation::ObjectBase *settler, uintptr_t address)
{
    ((void(CC_THISCALL *)(void *))address)(settler);
}

/* the byte of the sector (game::ecosector::CEcoSector::bytes358 at +0x358, indexed by the slot; signed) */
int8_t &StepSectorByte(void *sector, int32_t slot)
{
    return reinterpret_cast<int8_t *>(sector)[0x358 + slot];
}

/* the byte at +0x45 (the capacity) or +0x46 (the count) of an object of the list */
int32_t StepFreeCount(const game::simulation::ObjectBase *object)
{
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(object);
    return static_cast<int32_t>(bytes[0x45]) - static_cast<int32_t>(bytes[0x46]);
}

/* the slot-14 call of the barrack (virtual slot 14, thiscall, one argument; the result is an index) */
int32_t StepSlot14(game::roles::buildings::CBarrackRole *self, int32_t arg)
{
    return static_cast<int32_t>(self->CallSlot14(arg));
}

/* the part of 0x41DB60 under the flag 0x1000, from 0x41DB98 to the tail: returns where the original goes to its tail */
void StepUnderFlag(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj)
{
    /* the race (byte +0x20 & 0xF) selects a block of ten records; the cell's word gives the kind word, whose record (20 bytes at
       0x9040FC) has the sector id in its high word (the listing: shr 16) */
    const int32_t race = static_cast<int32_t>(obj->Race());
    const int32_t cell = static_cast<game::simulation::CBuilding *>(obj)->CellOfPoint4C();
    const uint16_t kindWord = game::map::Landscape::Get().TileIds()[cell];
    const game::map::TileRecord &record = game::map::TileRecord::At(kindWord);
    const uint32_t sectorId = record.EcoSectorIndex();
    void *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorId);

    /* the pile of slot 14 with the argument 14: its free count is the limit of the third pile */
    const int32_t pileEIndex = StepSlot14(self, 14);
    game::simulation::ObjectBase *pileE = game::simulation::CObjectList::Instance()[pileEIndex];
    const int32_t freeE = StepFreeCount(pileE);
    /* the rank modulus: the barrack's mode (byte +0x17C) mod 3, plus 3 */
    const int32_t modulus = static_cast<int32_t>(self->mode % 3) + 3;

    const game::ecosector::KeySlot *pairs = game::ecosector::KeySlot::Table();
    game::roles::buildings::CBarrackRole::StepEntry *entries =
        reinterpret_cast<game::roles::buildings::CBarrackRole::StepEntry *>(0x00627B48u + 240u * static_cast<uint32_t>(race));

    bool none = true;                       /* [S+0x13]: no record reached the sector test */
    int32_t bestPriority = -1;              /* [S+0x24] */
    int32_t bestRank = -1;                  /* [S+0x28] */
    int32_t bestIndex = -1;                 /* [S+0x2C] */
    int32_t bestZ = -1;                     /* [S+0x34] */
    int32_t bestSlot = -1;                  /* [S+0x38] */
    int32_t bestKind = 0;                   /* [S+0x3C] */

    /* ten records, the index from 9 down to 0 */
    for (int i = 9; i >= 0; --i) {
        /* the kind's pair: the first pair whose key is the kind, or the terminator (key 0) */
        int k = 0;
        if (pairs[0].key != 0) {
            for (;;) {
                if (pairs[k].key == static_cast<uint32_t>(entries[i].kind))
                    break;
                ++k;
                if (pairs[k].key == 0)
                    break;
            }
        }
        const int32_t pairKey = pairs[k].key;
        if (pairKey < 0)
            continue;
        const int32_t slot = pairs[k].slot;
        if (StepSectorByte(sector, slot) <= 0)
            continue;
        none = false;

        /* both goods go through slot 14 (the original does this before the zero tests) */
        const int32_t goodAId = StepSlot14(self, entries[i].goodA);
        const int32_t goodBId = StepSlot14(self, entries[i].goodB);
        if (entries[i].goodA == 0)
            continue;
        if (StepFreeCount(game::simulation::CObjectList::Instance()[goodAId]) <= 0)
            continue;
        if (entries[i].goodB != 0 && StepFreeCount(game::simulation::CObjectList::Instance()[goodBId]) <= 0)
            continue;
        if (entries[i].gold != 0 && freeE < entries[i].gold)
            continue;

        const int32_t kind = entries[i].kind;
        const int32_t priority = CBarrackRole::StepPriority(kind);
        const int32_t z = CBarrackRole::RankOfKind(kind);
        int32_t rank = -1;
        if (z >= 0)
            rank = (modulus - z) % 3;
        /* the best: the higher priority, or the same priority with the higher rank */
        if (priority > bestPriority || (priority == bestPriority && rank > bestRank)) {
            bestPriority = priority;
            bestIndex = i;
            bestRank = rank;
            bestZ = z;
            bestSlot = slot;
            bestKind = kind;
        }
    }

    if (none)
        self->mode = 2;
    if (bestIndex < 0)
        return;

    /* the sector's flag: 0x49DA90 (thiscall, one argument 1; ret 4), rebuilt as CEcoSector::ExceedsLimit */
    const uint8_t flagged = static_cast<game::ecosector::CEcoSector *>(sector)->ExceedsLimit(1);
    if (flagged == 0) {
        /* the message when the object belongs to the local player (the high nibble of byte +0x20 is the player) */
        const uint32_t packed = static_cast<uint32_t>(static_cast<int>(obj->pos));
        if (static_cast<int32_t>(obj->Player()) == game::CPlayerManager::LocalPlayer())
            game::CTextMsgHandler::ShowMessageAt(0x99B, static_cast<int32_t>(obj->Player()),
                static_cast<int32_t>(packed & 0xFFFFu), static_cast<int32_t>(packed) >> 16);
        return;
    }

    /* the position word: x in the low half (zero-extended), y in the high half (signed) */
    const uint32_t packedPos = static_cast<uint32_t>(static_cast<int>(obj->pos));
    const int32_t posX = static_cast<int32_t>(packedPos & 0xFFFFu);
    const int32_t posY = static_cast<int32_t>(packedPos) >> 16;

    /* the id found in the sector (0x49B870, thiscall, arguments 1, x, y; ret 0xC; rebuilt as CEcoSector::NearestFlagged);
       the tail when it is not positive */
    const int32_t id = static_cast<game::ecosector::CEcoSector *>(sector)->NearestFlagged(1, posX, posY);
    if (id <= 0)
        return;

    if (bestZ >= 0)
        self->mode = static_cast<uint8_t>(bestZ);

    /* the sector's byte of the slot goes down by one, unless it is 100 */
    int8_t &countByte = StepSectorByte(sector, bestSlot);
    if (countByte != 100)
        countByte = static_cast<int8_t>(countByte - 1);

    /* the settler (the object of id) is read before the two slot-14 calls, as in the original */
    game::simulation::ObjectBase *settler = game::simulation::CObjectList::Instance()[id];
    const int32_t goodAId = StepSlot14(self, entries[bestIndex].goodA);
    const int32_t goodBId = StepSlot14(self, entries[bestIndex].goodB);
    StepPileCall(game::simulation::CObjectList::Instance()[goodAId], id, 1, 2);
    if (entries[bestIndex].gold > 0)
        StepPileCall(pileE, id, entries[bestIndex].gold, 3);
    else
        StepSettlerCall(settler, 0x00454770u);
    if (entries[bestIndex].goodB != 0)
        StepPileCall(game::simulation::CObjectList::Instance()[goodBId], id, 1, 4);
    else
        StepSettlerCall(settler, 0x00454780u);
    /* 0x454700 (thiscall, ret 4), rebuilt as ObjectBase::GiveOwnIdTo */
    settler->GiveOwnIdTo(static_cast<uint32_t>(obj->id));
    /* 0x49A8A0 (thiscall, ret 8), rebuilt as CEcoSector::MoveToSlot */
    static_cast<game::ecosector::CEcoSector *>(sector)->MoveToSlot(static_cast<uint32_t>(id), bestKind);

    /* the event 0x1A (data0 the kind, data1 the first good's id, data2 the object's id) to the settler's slot 20 */
    game::tasks::CEntityEvent event;
    event.vtbl = reinterpret_cast<void *>(0x005C2524u);
    event.event = 0x1A;
    event.type = 0;
    event.data0 = bestKind;
    event.data1 = goodAId;
    event.data2 = static_cast<int>(obj->id);
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[id];
    target->CallPostEvent(&event);

    /* the script manager: event 0x12 with the kind, when its count (+0x4E4) is above zero */
    game::script::CGameScriptManager *manager = game::script::CGameScriptManager::OfGameRun();
    if (manager->handlers[18].count > 0)
        manager->FireEvent(0x12, bestKind);
}

}  // namespace
}  // namespace buildings
}  // namespace roles
}  // namespace game

/* 0x41DB60 (thiscall, one argument: the object; ret 4): virtual slot 3 (see the header). Its tail (the random choice of 13 or 15
   for the logic update) runs on every path. The EH frame of the original is not reproduced (no catch block). */
void game::roles::buildings::CBarrackRole::Slot3(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(game::simulation::ObjectFlags::Selected))
        CallSlot22(obj, 1);
    if (obj->HasFlag(game::simulation::ObjectFlags::Working))
        StepUnderFlag(this, obj);
    /* the tail: one step of the game's random generator; the object is registered with 13 or 15 */
    const uint32_t seed = game::CGameType::Current()->NextRandom();
    obj->RegisterForLogicUpdate(13 + static_cast<int>((seed >> 16) & 2));
}

CC_THISCALL void S4R_CBarrackRole_Slot3(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot3(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBarrackRole_Slot6(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CBarrackRole_Slot22(game::roles::buildings::CBarrackRole *self, game::simulation::ObjectBase *obj, int flag)
{
    uint8_t result = self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_CBarrackRole_RankOfKind(int32_t kind)
{
    const int32_t result = game::roles::buildings::CBarrackRole::RankOfKind(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_CBarrackRole_StepPriority(int32_t kind)
{
    const int32_t result = game::roles::buildings::CBarrackRole::StepPriority(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41D740 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
   runs first (state 0: IBuildingRole::SetVtableOnly, 0x41D840). Then the allocator byte of the id vector at +0x180 (the low byte of the
   stream argument slot, uninitialized) is stored as 0 here and never read; the vector's three pointers are cleared; the state-1 guard
   frees the id vector (as the original's vector destructor 0x41E3C0 does); the vptr (0x5C439C). The version must be exactly 3 (else the
   invalid-map exception). The mode byte (+0x17C, the low byte of a short), the count (the low byte of a short, 0 to 255), then that many
   words, each appended to the id vector (SUShortVector::InsertN with one value, 0x41E3F0). */
game::roles::buildings::CBarrackRole *game::roles::buildings::CBarrackRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);

    msvc6::UnwindGuard onBase([this] { IBuildingRole::SetVtableOnly(); });
    idsAllocatorByte = 0; /* the uninitialized allocator byte of the id vector; never read */
    ids = nullptr;
    idsEnd = nullptr;
    idsCap = nullptr;
    msvc6::UnwindGuard onIds([this] {
        CALL_OPERATOR_DELETE((void *)ids);
        ids = nullptr;
        idsEnd = nullptr;
        idsCap = nullptr;
    });
    *reinterpret_cast<uintptr_t *>(this) = 0x005C439Cu;

    unsigned version = 0;
    stream >> (&version);
    if (version != 3)
        game::persistence::ThrowInvalidEntityVersion();

    short value = 0;
    stream >> (&value);
    mode = static_cast<uint8_t>(value);

    short countValue = 0;
    stream >> (&countValue);
    const uint8_t count = static_cast<uint8_t>(countValue);
    for (unsigned i = 0; i < count; ++i) {
        uint16_t id = 0;
        stream >> (&id);
        InsertOneWord(&idsAllocatorByte, idsEnd, id);
    }

    onIds.Dismiss();
    onBase.Dismiss();
    return this;
}

/* 0x41D740 (thiscall, one argument: the stream; ret 4; returns this): thunk to CBarrackRole::ConstructForLoad */
game::roles::buildings::CBarrackRole *CC_THISCALL S4R_CBarrackRole_ConstructForLoad(game::roles::buildings::CBarrackRole *self, void *stream)
{
    game::roles::buildings::CBarrackRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
