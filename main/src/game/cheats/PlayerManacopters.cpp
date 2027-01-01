/* game/cheats/PlayerManacopters.cpp - see PlayerManacopters.hpp. Not in the original. Boarding and unloading are the
   original's IFlyingEntity::AddPassenger and UnloadPassengers (used there by the Dark Tribe AI); the passengers are part
   of the manacopter in a save and die with it. Units still on their way to a manacopter are not saved. */
#include "game/cheats/PlayerManacopters.hpp"

#if S4R_PLAYER_MANACOPTERS
#include "msvc6.h"
#include "CInputProcessor.hpp"
#include "engine/EvnEventType.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/info/CFerryLoadInfo.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/CFerryShip.hpp"
#include "game/objects/CManakopter.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "engine/GuiDialog.hpp"
#include "game/objects/CSettler.hpp"

using game::simulation::CManakopter;
using game::simulation::CObjectList;
using game::simulation::CSettler;
using game::simulation::FlyingEntityBuckets;
using game::simulation::IFlyingEntity;
using game::simulation::ObjectBase;
using game::simulation::ObjectFlags;
using game::simulation::ObjectKind;

namespace {
constexpr int kManacopterSubKind = 1;
/* the owners of FlyingEntityBuckets' lists: none and the players 1 to 8 */
constexpr unsigned kOwnerCount = 9;
/* the record kind of the ferry ship's panel (CFerryShip::ReportSubkindCounts) */
constexpr uint32_t kFerryPanelKind = 0x17;
/* the clickable area around the point of the cell plus the draw offsets, in the screen units of
   GetScreenOffsetsByMapIndices; the sprite reaches mostly to the left of that point, by how much depends on its heading */
constexpr int kClickLeft = 120;
constexpr int kClickRight = 70;
constexpr int kClickAbove = 60;
constexpr int kClickBelow = 75;
/* units this close (in cells) to a landed manacopter board it; a group spreads over a few cells */
constexpr int kBoardingDistance = 4;

uint32_t FirstOf(unsigned player)
{
    return FlyingEntityBuckets::Instance().heads[kManacopterSubKind + 2 * player];
}

CManakopter &ManacopterOf(uint32_t id)
{
    return *static_cast<CManakopter *>(CObjectList::Instance()[id]);
}

uint32_t NextOf(const CManakopter &manacopter)
{
    return reinterpret_cast<const game::simulation::MovingEntity &>(manacopter).nextListId;
}

IFlyingEntity &FlyingPart(CManakopter &manacopter)
{
    return reinterpret_cast<IFlyingEntity &>(manacopter);
}
}

namespace game::cheats {

bool PlayerManacopters::IsPlayerManacopter(const ObjectBase &object)
{
    return object.kind == ObjectKind::FlyingEntity && object.HasFlag(ObjectFlags::Selectable);
}

int PlayerManacopters::SpriteLift(const ObjectBase &manacopter)
{
    return -static_cast<const CManakopter &>(manacopter).spriteOffsetY;
}

uint32_t PlayerManacopters::FindAt(int x, int y, unsigned player)
{
    int clickX = 0;
    int clickY = 0;
    engine::IGfxEngine::GetScreenOffsetsByMapIndices(x, y, clickX, clickY);
    for (uint32_t id = FirstOf(player); id != 0; id = NextOf(ManacopterOf(id))) {
        const CManakopter &manacopter = ManacopterOf(id);
        if (!IsPlayerManacopter(manacopter))
            continue;
        int bodyX = 0;
        int bodyY = 0;
        engine::IGfxEngine::GetScreenOffsetsByMapIndices(manacopter.pos.X(), manacopter.pos.Y(), bodyX, bodyY);
        /* the sprite is drawn off its cell by spriteOffsetX and spriteOffsetY (higher while it flies) */
        const int dx = clickX - (bodyX + manacopter.spriteOffsetX);
        const int dy = clickY - (bodyY + manacopter.spriteOffsetY);
        if (dx >= -kClickLeft && dx <= kClickRight && dy >= -kClickAbove && dy <= kClickBelow)
            return id;
    }
    return 0;
}

uint32_t PlayerManacopters::FindOverCell(unsigned cell)
{
    const unsigned size = static_cast<unsigned>(game::map::Landscape::Get().Size());
    for (unsigned player = 0; player < kOwnerCount; ++player) {
        for (uint32_t id = FirstOf(player); id != 0; id = NextOf(ManacopterOf(id))) {
            const CManakopter &manacopter = ManacopterOf(id);
            if (static_cast<unsigned>(manacopter.pos.Y()) * size + static_cast<unsigned>(manacopter.pos.X()) == cell
                && IsPlayerManacopter(manacopter))
                return id;
        }
    }
    return 0;
}

uint32_t PlayerManacopters::TakeMoveOrder(uint16_t *ids, uint32_t count, uint32_t &x, uint32_t &y, unsigned player)
{
    const uint32_t targetId = FindAt(static_cast<int>(x), static_cast<int>(y), player);
    uint32_t others = 0;
    bool targetSelected = false;
    for (uint32_t i = 0; i < count; ++i) {
        ObjectBase *object = CObjectList::Instance()[ids[i]];
        if (object != nullptr && IsPlayerManacopter(*object) && object->Player() == player) {
            if (ids[i] == targetId)
                targetSelected = true;
            else if (targetId == 0)
                FlyingPart(*static_cast<CManakopter *>(object)).SetTarget(x, y);
            continue;
        }
        Forget(ids[i]); /* a new order ends an earlier boarding */
        ids[others++] = ids[i];
    }
    if (targetId == 0)
        return others;
    if (others == 0) {
        if (targetSelected)
            Unload(ManacopterOf(targetId));
        return 0;
    }
    const CManakopter &target = ManacopterOf(targetId);
    for (uint32_t i = 0; i < others; ++i) {
        const CSettler *object = CObjectList::Instance().Get<CSettler>(ids[i]);
        if (object != nullptr && object->Player() == player)
            Await(*object, targetId);
    }
    x = static_cast<uint32_t>(target.pos.X());
    y = static_cast<uint32_t>(target.pos.Y());
    return others;
}

void PlayerManacopters::OnLanded(CManakopter &manacopter)
{
    if (!IsPlayerManacopter(manacopter))
        return;
    for (Boarding &boarding : s_boarding) {
        if (boarding.manacopterId != manacopter.id)
            continue;
        CSettler *settler = CObjectList::Instance().Get<CSettler>(boarding.settlerId);
        if (settler == nullptr ||
            static_cast<uint32_t>(settler->serial) != boarding.settlerSerial || settler->HasFlag(ObjectFlags::Held)) {
            boarding = {};
            continue;
        }
        if (game::map::HexDistance(settler->pos.X() - manacopter.pos.X(), settler->pos.Y() - manacopter.pos.Y()) > kBoardingDistance)
            continue;
        if (FlyingPart(manacopter).passengers.Size() >= kCapacity) {
            boarding = {};
            continue;
        }
        CInputProcessor::Instance().RemoveId(static_cast<int>(boarding.settlerId));
        FlyingPart(manacopter).AddPassenger(boarding.settlerId);
        boarding = {};
    }
}

void PlayerManacopters::OnDelete(const CManakopter &manacopter)
{
    if (manacopter.HasFlag(ObjectFlags::Selected))
        CInputProcessor::Instance().RemoveId(static_cast<int>(manacopter.id));
}

bool PlayerManacopters::IsSelectedBody(uint32_t effectEntry, uint8_t &healthFrame)
{
    const unsigned player = static_cast<unsigned>(game::CPlayerManager::LocalPlayer());
    for (uint32_t id = FirstOf(player); id != 0; id = NextOf(ManacopterOf(id))) {
        const CManakopter &manacopter = ManacopterOf(id);
        if (manacopter.eventValue74 != effectEntry)
            continue;
        /* the full health is what a new manacopter gets (CManakopter::Construct) */
        const int32_t source = CManakopter::HealthSource();
        const uint32_t full = source < 0x100 ? static_cast<uint32_t>(source) : 250u;
        const uint32_t health = manacopter.health < full ? manacopter.health : full;
        if (full != 0)
            healthFrame = static_cast<uint8_t>(simulation::CVehicle::HealthFrameAt(7u - health * 7u / full));
        return manacopter.HasFlag(ObjectFlags::Selected);
    }
    return false;
}

bool PlayerManacopters::TakeUnload(uint32_t id)
{
    ObjectBase *object = CObjectList::Instance()[id];
    if (object == nullptr || !IsPlayerManacopter(*object))
        return false;
    Unload(*static_cast<CManakopter *>(object));
    return true;
}

uint32_t PlayerManacopters::NextAfter(uint32_t id, unsigned player)
{
    const uint32_t next = NextOf(ManacopterOf(id));
    for (uint32_t other = next != 0 ? next : FirstOf(player); other != 0 && other != id; other = NextOf(ManacopterOf(other))) {
        if (IsPlayerManacopter(ManacopterOf(other)))
            return other;
    }
    return id;
}

void CC_CDECL PlayerManacopters::ReportPanel(void *record, uint32_t refresh)
{
    CInputProcessor &input = CInputProcessor::Instance();
    if (input.selectedIds.Size() != 1)
        return;
    ObjectBase *object = CObjectList::Instance()[input.selectedIds.first[0]];
    if (object == nullptr || !IsPlayerManacopter(*object))
        return;
    info::CFerryLoadInfo &panel = *static_cast<info::CFerryLoadInfo *>(record);
    panel.kind = kFerryPanelKind;
    for (uint32_t &value : panel.values)
        value = 0;
    const auto &passengers = FlyingPart(*static_cast<CManakopter *>(object)).passengers;
    for (uint32_t i = 0; i < passengers.Size(); ++i) {
        const int word = simulation::CFerryShip::PanelCounterOfType(passengers.first[i].kindWord);
        if (word >= 0)
            ++panel.values[word];
    }
    const unsigned type = static_cast<uint8_t>(refresh) != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event event(type, 0, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(record)));
    engine::IEventEngine::Current()->SendAMessage(event);
    /* the ferry panel's title control; the dialog writes "Ferry" when it opens, so the periodic refresh replaces it */
    if (static_cast<uint8_t>(refresh) != 0 && engine::IGuiEngine::Current() != nullptr)
        engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog2A, 0x2CB, "Manacopter");
}

void PlayerManacopters::Unload(CManakopter &manacopter)
{
    IFlyingEntity &flying = FlyingPart(manacopter);
    if (flying.passengers.Size() == 0)
        return;
    const game::map::Landscape landscape = game::map::Landscape::Get();
    const int x = manacopter.pos.X();
    const int y = manacopter.pos.Y();
    /* only on the ground, and not onto a blocked cell (the original unloads without a check) */
    if ((flying.flags & 1u) != 0 || (landscape.CellFlags()[y * landscape.Size() + x] & 0x01) != 0) {
        CTextMsgHandler::ShowText("The manacopter cannot unload here!", 9, 0, 0, 0);
        return;
    }
    flying.UnloadPassengers();
}

void PlayerManacopters::Forget(uint32_t settlerId)
{
    for (Boarding &boarding : s_boarding) {
        if (boarding.settlerId == settlerId)
            boarding = {};
    }
}

void PlayerManacopters::Await(const ObjectBase &settler, uint32_t manacopterId)
{
    for (Boarding &boarding : s_boarding) {
        if (boarding.manacopterId == 0) {
            boarding = {settler.id, static_cast<uint32_t>(settler.serial), manacopterId};
            return;
        }
    }
}

}

#endif
