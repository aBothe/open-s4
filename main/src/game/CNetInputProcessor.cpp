/**
 * @file CNetInputProcessor.cpp
 * @brief CNetInputProcessor: the vptr store of the global object (0x004B87D0, vtable 0x005D7B6C) and the game command
 *        dispatch, virtual slot 0 of that vtable (Process, 0x004B7BB0).
 */

#include "engine/ExeImage.hpp"
#include "game/cheats/PlayerManacopters.hpp"
#include "game/CEffects.hpp"
#include "game/map/TileRecord.hpp"
#include "game/roles/buildings/CWorkshopBuildingRole.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "s4.h"
#include "game/RttiTypes.hpp"
#include "StoreVtable.hpp"
#include "game/CNetInputProcessor.hpp"
#include "game/CGroupMgr.hpp"
#include "util/CTraceRing.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CCart.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/objects/CCatapult.hpp"
#include "game/RaceKind.hpp"
#include "CInputProcessor.hpp"
#include "game/cheats/CHJBMgr.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/CGroupMgr.hpp"

using game::simulation::CBuilding;
using game::simulation::CObjectList;
using game::simulation::ObjectBase;

namespace {

/* the local command record the original builds on the stack for some commands: the vtable 0x5C2524 and six dwords
   (type, then three words, then two more). Its destructor is not called by the original. */
struct LocalCommand {
    const void *vtable;
    uint32_t    type;
    uint32_t    a;
    uint32_t    b;
    uint32_t    c;
    uint32_t    d;
};
static_assert(sizeof(LocalCommand) == 0x18, "LocalCommand is six dwords");

const void *LocalCommandVtable()
{
    return reinterpret_cast<const void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005C2524u)));
}

/* the vtable of an object (virtual slot k is the dword at k * 4) */
void *const *VTableOf(const void *obj)
{
    return *reinterpret_cast<void *const *const *>(obj);
}

/* the role of a building (every caller has a building from 0x4B7A60 or 0x4B7A90) */
game::roles::IBuildingRole *RoleOf(const ObjectBase *obj)
{
    return static_cast<const CBuilding *>(obj)->role;
}

/* the packed position of an object (+0x18: x in the low word, y in the high word) */
uint32_t PackedPosOf(const ObjectBase *obj)
{
    return *reinterpret_cast<const uint32_t *>(&obj->pos);
}

/* 0x5B03B0 (__RTDynamicCast, cdecl): the pointer cast from src to dst (type descriptors), no virtual base offset */
void *DynamicCast(const void *obj, const void *src, const void *dst)
{
    return msvc6::RTDynamicCast(obj, 0, src, dst, 0);
}

/* the role of an object cast to dst (src is the role class 0x627AE0 for every use of this helper) */
void *RoleCast(const ObjectBase *obj, const void *dst)
{
    return DynamicCast(RoleOf(obj), game::RttiTypes::RoleSource(), dst);
}

} /* namespace */

/* 0x4B87D0 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void CNetInputProcessor::SetVtableOnly()
{
    StoreVtable(reinterpret_cast<void *>(kInstance), reinterpret_cast<const void *>(kVtable));
}

/* 0x4B7BB0 (virtual slot 0; thiscall, one stack argument: the CEvn_Logic command; ret 4). The sync trace line is written
   first, for every type. The commands 0x1389..0x13BC dispatch on the type; the original's jump table and byte index are
   read as one switch. The EH frame is not reproduced (no catch block, no destructor on the normal path). `this` is not used.
   The local player (0x7D2080) is read on entry, the sender is the command's player byte (+0x1E). */
void CNetInputProcessor::Process(engine::CEvn_Logic *event)
{
    const uint32_t localPlayer = static_cast<uint32_t>(game::CPlayerManager::LocalPlayer());
    const uint32_t type = event->type;
    const uint32_t wParam = event->wParam;
    const uint32_t lParam = event->lParam;
    const uint32_t sender = event->player;

    /* the trace line 0x65153C (the original writes the record inline into the sync ring 0x65D588) */
    if (util::STraceEntry *entry = util::CTraceRing::Instance().Next()) {
        entry->format = reinterpret_cast<const char *>(static_cast<uintptr_t>(EXE_ADDRESS(0x0065153Cu)));
        entry->a = type;
        entry->b = sender;
        entry->c = wParam;
        entry->d = lParam;
    }

    switch (type) {
    case engine::EvnEventType::kChangeWorkingArea: { /* jump slot 0 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender);
        if (obj == nullptr)
            break;
        static_cast<CBuilding *>(obj)->point50 = static_cast<int>(lParam);
        S4R_RoleClearFields429A30(RoleOf(obj));
        if (sender == localPlayer) {
            engine::CEvn_Logic ev(0x193, 0, 0);
            if (engine::IEventEngine *events = engine::IEventEngine::Current())
                events->SendAMessage(ev);
        }
        break;
    }
    case engine::EvnEventType::kDestroyBuilding: { /* slot 1 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender);
        if (obj != nullptr)
            static_cast<CBuilding *>(obj)->Demolish();
        break;
    }
    case engine::EvnEventType::kSwitchBuildingStatus: { /* slot 2 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender);
        if (obj != nullptr) {
            game::roles::IBuildingRole *role = RoleOf(obj);
            role->CallBaseSlot8();
        }
        break;
    }
    case 0x138C: { /* slot 3 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender);
        if (obj == nullptr || obj->HasNoFlag(game::simulation::ObjectFlags::UnderConstruction))
            break;
        void *cast = RoleCast(obj, game::RttiTypes::RoleTarget928());
        if (cast != nullptr)
            reinterpret_cast<void (CC_THISCALL *)(void *)>(VFUNC(cast, 9))(cast);
        break;
    }
    case engine::EvnEventType::kTradeDestination: { /* slot 4 */
        ObjectBase *first = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender);
        ObjectBase *second = CObjectList::BuildingWithoutField14Bit4000000(lParam);
        if (first == nullptr || second == nullptr)
            break;
        void *castFirst = RoleCast(first, game::RttiTypes::RoleTarget898());
        void *castSecond = RoleCast(second, game::RttiTypes::RoleTarget898());
        if (castFirst == nullptr || castSecond == nullptr)
            break;
        static_cast<game::roles::buildings::CTradingBuildingRole *>(castFirst)->SetWord17C(static_cast<uint32_t>(lParam));
        break;
    }
    case engine::EvnEventType::kTradeAmount: { /* slot 5 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam >> 16, sender);
        if (obj == nullptr)
            break;
        void *cast = RoleCast(obj, game::RttiTypes::RoleTarget898());
        if (cast == nullptr)
            break;
        static_cast<game::roles::buildings::CTradingBuildingRole *>(cast)->AddToTable180(static_cast<uint32_t>(wParam & 0xFFFFu), static_cast<int32_t>(lParam));
        break;
    }
    case 0x138F: { /* slot 6 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender);
        if (obj == nullptr)
            break;
        void *cast = RoleCast(obj, game::RttiTypes::RoleTarget898());
        if (cast == nullptr)
            break;
        static_cast<game::roles::buildings::CTradingBuildingRole *>(cast)->NotifyOwnerList(lParam);
        break;
    }
    case 0x1390: { /* slot 7 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender);
        if (obj == nullptr)
            break;
        void *cast = RoleCast(obj, game::RttiTypes::RoleTarget898());
        if (cast == nullptr)
            break;
        static_cast<game::roles::buildings::CTradingBuildingRole *>(cast)->RefreshTable1D6Entry(static_cast<uint32_t>(lParam));
        break;
    }
    case engine::EvnEventType::kUnloadVehicle: { /* slot 8 */
#if S4R_PLAYER_MANACOPTERS
        /* not in the original: the unload button of a player manacopter */
        if (game::cheats::PlayerManacopters::TakeUnload(wParam))
            break;
#endif
        ObjectBase *obj = CObjectList::VehicleWithField14Bit2000000(wParam);
        if (obj != nullptr)
            reinterpret_cast<void (CC_THISCALL *)(void *)>(VFUNC(obj, 38))(obj);
        break;
    }
    case 0x1392: { /* slot 9 */
        ObjectBase *obj = CObjectList::VehicleWithField14Bit2000000(wParam);
        if (obj == nullptr)
            break;
        void *cast = DynamicCast(obj, game::RttiTypes::CVehicle(), reinterpret_cast<const void *>(EXE_ADDRESS(0x0062C220u)));
        if (cast != nullptr)
            reinterpret_cast<game::simulation::CCatapult *>(cast)->AcquireTarget();
        break;
    }
    case 0x1393: { /* slot 10 */
        void *cast = game::simulation::CCart::CartOfVehicleId(wParam);
        if (cast != nullptr)
            static_cast<game::simulation::CCart *>(cast)->ReleaseDirectDamage();
        break;
    }
    case 0x1394: { /* slot 11 */
        void *cast = game::simulation::CCart::CartOfVehicleId(wParam);
        if (cast != nullptr)
            static_cast<game::simulation::CCart *>(cast)->BeginDirectDamage();
        break;
    }
    case 0x1395: { /* slot 12 */
        void *cast = game::simulation::CCart::CartOfVehicleId(wParam);
        if (cast != nullptr)
            static_cast<game::simulation::CCart *>(cast)->ReleaseDirectDamageSlots();
        break;
    }
    case engine::EvnEventType::kMoveOrder: { /* slot 13: the list of the event goes to the manager at 0x62C8DC (slot 10) and is freed */
        void *block = reinterpret_cast<void *>(static_cast<uintptr_t>(event->logic18));
        ::CGroupMgr *const mgr = ::CGroupMgr::Current();
        const uint32_t count = static_cast<uint32_t>(event->logic1c) >> 1;
        uint32_t x = wParam & 0xFFFFu;
        uint32_t y = static_cast<uint32_t>(static_cast<int32_t>(wParam) >> 16);
#if S4R_PLAYER_MANACOPTERS
        /* not in the original: the orders of the player's own manacopters (and boarding them) */
        const uint32_t left = game::cheats::PlayerManacopters::TakeMoveOrder(static_cast<uint16_t *>(block), count, x, y, sender);
#else
        const uint32_t left = count;
#endif
        mgr->CallDispatchTasks(static_cast<int32_t>(left), static_cast<const uint16_t *>(block), x, y, lParam);
        msvc6::OperatorDelete(block);
        break;
    }
    case engine::EvnEventType::kDismissSpecialists: { /* slot 14: a list of settler ids; the settlers of the sender at the sender's tiles are ordered (453C50) */
        uint16_t *const block = reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(event->logic18));
        const uint32_t count = static_cast<uint32_t>(event->logic1c) >> 1;
        if (block != nullptr && count != 0) {
            const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
            uint16_t *const tiles = game::map::Landscape::Get().TileIds();
            uint16_t *ids = block;
            for (uint32_t n = count; n != 0; --n, ++ids) {
                ObjectBase *settler = CObjectList::SettlerWithField14Bit2000000(*ids);
                if (settler == nullptr || settler->Player() != sender)
                    continue;
                if (settler->HasFlag(game::simulation::ObjectFlags::Held) || settler->FlagClass() != game::simulation::ObjectClass::Specialist)
                    continue;
                const uint32_t pos = PackedPosOf(settler);
                const uint32_t y = static_cast<uint32_t>(static_cast<int32_t>(pos) >> 16);
                const uint32_t x = pos & 0xFFFFu;
                if (!(y < width && x < width))
                    continue;
                const uint32_t tile = tiles[y * width + x];
                const game::map::TileRecord &record = game::map::TileRecord::At(tile);
                const uint32_t hi = record.EcoSectorIndex();
                if (hi == 0)
                    continue;
                ObjectBase *holder = reinterpret_cast<ObjectBase *>(game::ecosector::CEcoSectorManager::SectorSlot(hi));
                const uint32_t owner = holder != nullptr ? *(reinterpret_cast<const uint8_t *>(holder) + 0x12) : 0u;
                if (owner != sender)
                    continue;
                SettlerCallWithFlag(settler, 1, 1, 0);
            }
        }
        msvc6::OperatorDelete(block);
        break;
    }
    case engine::EvnEventType::kConstructBuilding: { /* slot 15: the building lists search at 0x6E4F80 (a player, kind and mode) */
        game::buildings::CBuildingLists::Instance().FindSite427610(
            static_cast<int>(lParam & 0xFFFFu), static_cast<int>(static_cast<int32_t>(lParam) >> 16),
            static_cast<int>(sender), static_cast<int>(wParam), 1);
        break;
    }
    case 0x13A3: { /* slot 16 */
        game::ecosector::CEcoSector *obj = game::ecosector::CEcoSectorManager::SectorOfIndexOwnedBy(static_cast<int>(wParam >> 16), sender);
        if (obj != nullptr)
            obj->StepMode(static_cast<int32_t>(wParam & 0xFFFFu), static_cast<int32_t>(lParam));
        break;
    }
    case engine::EvnEventType::kSupplyPriorities: { /* slot 17 */
        game::ecosector::CEcoSector *obj = game::ecosector::CEcoSectorManager::SectorOfIndexOwnedBy(static_cast<int>(lParam >> 16), sender);
        if (obj != nullptr)
            obj->ChangeSupplyPriority(static_cast<game::GoodKind>(wParam >> 16),
                                      static_cast<game::BuildingKind>(wParam & 0xFFFFu), static_cast<int8_t>(lParam & 0xFFu));
        break;
    }
    case engine::EvnEventType::kTransportPriority: { /* slot 18 */
        game::ecosector::CEcoSector *obj = game::ecosector::CEcoSectorManager::SectorOfIndexOwnedBy(static_cast<int>(lParam), sender);
        if (obj != nullptr)
            S4R_CEcoSectorManager_ChangeTransportPriorityAndNotify(
                wParam >> 16, static_cast<int32_t>(static_cast<int16_t>(wParam & 0xFFFFu)), lParam);
        break;
    }
    case engine::EvnEventType::kCancelWorkshopVehicle: { /* slot 19: the original reads the role without a null check (kept) */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender);
        void *cast = RoleCast(obj, game::RttiTypes::RoleTarget900());
        if (cast != nullptr)
            static_cast<game::roles::buildings::CWorkshopBuildingRole *>(cast)->ReleaseHolder();
        break;
    }
    case 0x13A7: { /* slot 20: only with lParam -1 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender);
        if (obj == nullptr || lParam != 0xFFFFFFFFu)
            break;
        LocalCommand rec = {LocalCommandVtable(), 0x12, 0, 0, 0, 0};
        static_cast<game::simulation::ObjectBase *>(obj)->CallPostEvent(&rec);
        break;
    }
    case 0x13A8: { /* slot 21 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam >> 16, sender);
        if (obj == nullptr)
            break;
        LocalCommand rec = {LocalCommandVtable(), 0x13, wParam & 0xFFFFu, lParam, 0, 0};
        static_cast<game::simulation::ObjectBase *>(obj)->CallPostEvent(&rec);
        break;
    }
    case engine::EvnEventType::kProduceOrder: { /* slot 22 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam >> 16, sender);
        if (obj == nullptr || obj->HasNoFlag(game::simulation::ObjectFlags::Bit25))
            break;
        game::roles::IBuildingRole *role = RoleOf(obj);
        if (role->CallKind() != 4u)
            break;
        void *cell = game::ecosector::CEcoSectorManager::SectorOfObjectCell(obj);
        if (cell == nullptr)
            break;
        if (obj->type == 0x15) {
            static_cast<game::ecosector::CEcoSector *>(cell)->AddAmountByKey374(wParam & 0xFFFFu, lParam);
        } else if (obj->type == 0x16) {
            static_cast<game::ecosector::CEcoSector *>(cell)->AddAmountByKey398(wParam & 0xFFFFu, lParam);
        }
        break;
    }
    case 0x13AA: { /* slot 23 */
        void *cell = game::ecosector::CEcoSectorManager::SectorOfObjectCell(CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender));
        if (cell == nullptr)
            break;
        static_cast<game::ecosector::CEcoSector *>(cell)->StoreDwordV3A8(lParam);
        *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(cell) + 0x3B8) = 0;
        *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(cell) + 0x3BC) = 0;
        *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(cell) + 0x3C0) = 0;
        *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(cell) + 0x3C4) = 0;
        break;
    }
    case 0x13AB: { /* slot 24 */
        void *cell = game::ecosector::CEcoSectorManager::SectorOfObjectCell(CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam, sender));
        if (cell == nullptr)
            break;
        static_cast<game::ecosector::CEcoSector *>(cell)->SetByte384(lParam != 1u ? 1u : 0u);
        break;
    }
    case 0x13AF: { /* slot 25 */
        game::ecosector::CEcoSector *obj = game::ecosector::CEcoSectorManager::SectorOfIndexOwnedBy(static_cast<int>(wParam >> 16), sender);
        if (obj != nullptr)
            obj->KeyedSectorByte(wParam & 0xFFFFu, static_cast<int32_t>(lParam));
        break;
    }
    case engine::EvnEventType::kWorkshopOrder: { /* slot 26 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam >> 16, sender);
        if (obj == nullptr)
            break;
        void *cast = RoleCast(obj, game::RttiTypes::RoleTarget900());
        if (cast != nullptr)
            static_cast<game::roles::buildings::CWorkshopBuildingRole *>(cast)->AdjustField194(wParam & 0xFFFFu, static_cast<int32_t>(lParam));
        break;
    }
    case engine::EvnEventType::kStoreGroup: { /* slot 27: a list of ids (the buffer is freed; a null buffer returns before the manager call) */
        uint16_t *const block = reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(event->logic18));
        if (block == nullptr)
            break;
        void *mgr = ::CGroupMgr::Current();
        const uint32_t count = static_cast<uint32_t>(event->logic1c) >> 1;
        static_cast<::CGroupMgr *>(mgr)->CallDrainEntry(sender, wParam);
        if (count != 0) {
            uint16_t *ids = block;
            for (uint32_t n = count; n != 0; --n, ++ids) {
                const uint32_t id = *ids;
                ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
                if (obj == nullptr || obj->HasNoFlag(game::simulation::ObjectFlags::Bit25))
                    continue;
                if (obj->Player() != sender)
                    continue;
                static_cast<::CGroupMgr *>(mgr)->CallProcessTable(id);
                static_cast<::CGroupMgr *>(mgr)->CallAddWord(sender, wParam, id);
            }
        }
        msvc6::OperatorDelete(block);
        break;
    }
    case engine::EvnEventType::kStorageAcceptance: { /* slot 28 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam >> 16, sender);
        if (obj == nullptr)
            break;
        void *cast = RoleCast(obj, reinterpret_cast<const void *>(EXE_ADDRESS(0x006288C0u)));
        if (cast != nullptr)
            static_cast<game::roles::buildings::CStorageBuildingRole *>(cast)->SetKeyState(wParam & 0xFFFFu, lParam);
        break;
    }
    case engine::EvnEventType::kRecruitSpecialist: { /* slot 29 */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam >> 16, sender);
        if (obj == nullptr)
            break;
        if (obj->Race() != game::RaceKind(3)) {
            void *cell = game::ecosector::CEcoSectorManager::SectorOfObjectCell(obj);
            if (cell != nullptr)
                static_cast<game::ecosector::CEcoSector *>(cell)->AddToBytes358(wParam & 0xFFFFu, lParam);
        } else {
            void *cast = RoleCast(obj, reinterpret_cast<const void *>(EXE_ADDRESS(0x00628878u)));
            if (cast != nullptr)
                static_cast<game::roles::buildings::CDarkTempleRole *>(cast)->UpdateCounter(
                    static_cast<int32_t>(wParam & 0xFFFFu), static_cast<int32_t>(lParam));
        }
        break;
    }
    case engine::EvnEventType::kCastSpell: { /* slot 30: the sender's settler with type 0x2D gets a command record (its slot 20) */
        ObjectBase *settler = CObjectList::SettlerWithField14Bit2000000(wParam >> 16);
        if (settler == nullptr || settler->type != 0x2D || settler->Player() != sender)
            break;
        LocalCommand rec = {LocalCommandVtable(), 3, wParam & 0xFFFFu, sender, 0, lParam};
        static_cast<game::simulation::ObjectBase *>(settler)->CallPostEvent(&rec);
        break;
    }
    case engine::EvnEventType::kDestroyVehicles: { /* slot 31: the object of the id (not through the id checks of the list) */
        ObjectBase *obj = game::simulation::CObjectList::Instance()[wParam];
        if (obj == nullptr)
            break;
        const uint8_t kind = static_cast<uint8_t>(obj->kind);
        if (kind != 4u && kind != 2u)
            break;
        if (obj->HasFlag(game::simulation::ObjectFlags::OutOfAction) || obj->Player() != sender)
            break;
        if (DynamicCast(obj, game::RttiTypes::CVehicle(), reinterpret_cast<const void *>(EXE_ADDRESS(0x0062C1B0u))) == nullptr)
            break;
        const uint32_t pos = PackedPosOf(obj);
        const uint32_t x = pos & 0xFFFFu;
        const int32_t y = static_cast<int32_t>(pos) >> 16;
        game::simulation::CLogic::Current()->effects->CallPlaceResourceEntry(0x3E, 3, static_cast<int32_t>(x), y, 0, 0, 0);
        S4R_CInputProcessor_RemoveAndKill46C350(wParam);
        break;
    }
    case 0x13BA: { /* slot 32: the flag byte of lParam is the low byte of the dword that goes to 0x441750 (kept) */
        ObjectBase *obj = CObjectList::BuildingOfGroupWithoutField14Bit4000000(wParam >> 16, sender);
        if (obj == nullptr)
            break;
        void *cast = RoleCast(obj, game::RttiTypes::RoleTarget898());
        if (cast == nullptr)
            break;
        const uint32_t packed = (wParam & 0xFFFFFF00u) | (lParam != 0 ? 1u : 0u);
        static_cast<game::roles::buildings::CTradingBuildingRole *>(cast)->NotifyOwnerListPair(wParam & 0xFFFFu, packed);
        break;
    }
    case 0x13BB: { /* slot 33: the cheat object's slot 3 with the sender */
        void *mgr = static_cast<void *>(game::cheats::CHJBMgr::Current());
        static_cast<game::cheats::CHJBMgr *>(mgr)->CallAsk(sender);
        break;
    }
    case 0x13BC: { /* slot 34: the cheat object's slot 4 with the sender and wParam */
        void *mgr = static_cast<void *>(game::cheats::CHJBMgr::Current());
        static_cast<game::cheats::CHJBMgr *>(mgr)->CallAnswer(sender, wParam);
        break;
    }
    default:
        break;
    }
}

void CC_CDECL S4R_CNetInputProcessor_SetVtableOnly()
{
    CNetInputProcessor::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CNetInputProcessor_Process(CNetInputProcessor *self, engine::CEvn_Logic *event)
{
    self->Process(event);
    S4R_NO_TAIL_JUMP();
}
