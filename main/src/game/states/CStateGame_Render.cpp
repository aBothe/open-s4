/**
 * @file CStateGame_Render.cpp
 * @brief CStateGame
 * @details
 *   CStateGame: drawing a frame of the game and the callbacks through which GfxEngine reads the map
 */

/*
 * CStateGame_Render.cpp - CStateGame: drawing a frame of the game and the callbacks through which GfxEngine reads the map
 *
 *   0x4C6110  CStateGame::DrawGame: render the frame and time it
 *   0x4C64B0  CStateGame::SetupMapLayers: the map arrays and the callbacks below
 *   0x476D00 object layer (the object's own vfunc 5), 0x402DD0 minimap colour of a cell,
 *   0x402F20 / 0x402F30 icon layer, 0x402F90 owner id of a cell
 *
 * The per-object vfunc 5 that build an SGfxObjectInfo stay original.
 * The globals are read through their owners: Landscape (the map arrays), MiniMapPalette (the colours and switches),
 * PlayerTable (the local player and the player fields), MapVisibilityObject (the fog object).
 */
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "game/MiniMapPalette.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/MapVisibility.hpp"
#include "game/states/CStateGame.hpp"
#include "game/misc/CPerformanceDisplay.hpp"
#include "game/objects/ObjectBase.hpp"
#include "engine/IGfxEngine.hpp"
#include "util/TSparseMapU8.hpp"
#include "game/MiniMapColor.hpp"
#include "game/MiniMapCategory.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/cheats/PlayerManacopters.hpp"
#include "game/cheats/PlayerManacoptersFlag.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

using ::game::states::game::CStateGame;
using ::game::simulation::ObjectBase;
using ::game::simulation::ObjectKind;

/* the icon layer (0x681CEC): a global pointer to the icon lists, used by the icon callbacks only */
static uint8_t *IconLayer()
{
    /* a byte view of the icon map object: the callers add raw offsets (+0x14) to it */
    return reinterpret_cast<uint8_t *>(util::TSparseMapU8::IconLayer());
}

/* ------------------------------------------------------------------------ */
/* the game's frame and map layers                                           */
/* ------------------------------------------------------------------------ */

/* 0x4C6110 */
bool CStateGame::DrawGame()
{
    ::game::misc::CPerformanceDisplay::OnFrame(); /* rebuild only: fps and ticks per second under the F7 map timer */
    DWORD start  = timeGetTime();
    bool  ok     = engine::IGfxEngine::Current()->RenderFrame(false, false);
    FrameDrawn() = 1;
    RenderTime() = timeGetTime() - start;
    return ok;
}

/* 0x4C64B0 */
void CStateGame::SetupMapLayers()
{
    const ::game::map::Landscape land = ::game::map::Landscape::Get();
    engine::IGfxEngine::Current()->SetGfxLayerAccess(land.Size(), land.Bytes());
    engine::IGfxEngine::Current()->SetObjectLayerAccess(S4R_GfxObjectInfo, land.CellWords(), land.ObjectStore());
    engine::IGfxEngine::Current()->SetMiniMapColorCallback(S4R_GfxMiniMapColor);
    engine::IGfxEngine::Current()->SetIconCallbacks(S4R_GfxIconSelect, S4R_GfxIconGet);
    engine::IGfxEngine::Current()->EnableIconLayer(false);
    /* the fog object (CFogging::Current, see MapVisibilityObject): its vtable slot 4 is CFogging::Update, the only body */
    ::game::map::CFogging::Current()->CallUpdate();
}

/* 0x476D00: what GfxEngine draws for an object: the object's vfunc 5 */
SGfxObjectInfo *CC_FASTCALL S4R_GfxObjectInfo(unsigned id, int unused)
{
    void *obj = CObjectList::Instance()[id];
    return ((SGfxObjectInfo * (CC_THISCALL *)(void *)) VFUNC(obj, 5))(obj);
}

static SGfxColor *SetMiniMapColor(const ::game::MiniMapColor &c)
{
    ::game::MiniMapColor &result = ::game::MiniMapPalette::Get().Result();
    result = c;
    return (SGfxColor *)&result;
}

/* 0x402DD0: colour of a map cell on the minimap, NULL = landscape */
SGfxColor *CC_FASTCALL S4R_GfxMiniMapColor(unsigned cell)
{
    const ::game::MiniMapPalette palette = ::game::MiniMapPalette::Get();
    const ::game::map::Landscape      land    = ::game::map::Landscape::Get();
    const int localPlayer = ::game::CPlayerManager::LocalPlayer();
#if S4R_PLAYER_MANACOPTERS
    /* not in the original: a player manacopter is in no cell; it shows as a vehicle of its player would */
    const uint32_t manacopter = ::game::cheats::PlayerManacopters::FindOverCell(cell);
    if (manacopter != 0) {
        const ::game::MiniMapCategory category = palette.CategoryOf(ObjectKind::Vehicle);
        if (palette.LayerOn(category)) {
            if (category != ::game::MiniMapCategory::PlayerColour)
                return SetMiniMapColor(palette.OtherObjects());
            return SetMiniMapColor(palette.Player(CObjectList::Instance()[manacopter]->Player()));
        }
    }
#endif
    unsigned id = land.CellWords()[cell];
    const ::game::simulation::ObjectBase *obj;
    if (id != 0 && (obj = CObjectList::Instance()[id]) != NULL && obj->Player() != 0) {
        if (obj->HasFlag(ObjectFlags::AreaWatchOff)) {
            ::game::MiniMapCategory category = palette.CategoryOf(obj->kind);
            if (palette.LayerOn(category)) {
                if (category != ::game::MiniMapCategory::PlayerColour)
                    return SetMiniMapColor(palette.OtherObjects());
                return SetMiniMapColor(palette.Player(localPlayer));
            }
        } else {
            unsigned owner = obj->Player();
            ObjectKind kind = obj->kind;
            if (obj->FlagClass() != game::simulation::ObjectClass::Civilian && kind == ObjectKind::Settler)
                kind = ::game::kSettlerWithRoleKey;
            ::game::MiniMapCategory category = palette.CategoryOf(kind);
            if (palette.LayerOn(category)) {
                if (category != ::game::MiniMapCategory::PlayerColour)
                    return SetMiniMapColor(palette.OtherObjects());
                return SetMiniMapColor(palette.Player(owner));
            }
        }
    }
    if (!palette.LayerOn(::game::MiniMapCategory::Territories))
        return NULL;
    unsigned slot = land.OwnerSlot(cell);
    if (slot == 0)
        return NULL;
    return SetMiniMapColor(palette.Ground(slot));
}

/* 0x402F20 / 0x402F30: the icon layer, a sorted list {key, next, icon byte} per list index */
void CC_FASTCALL S4R_GfxIconSelect(int list) { *(int *)(IconLayer() + 0x14) = list; }

uint8_t CC_FASTCALL S4R_GfxIconGet(unsigned key)
{
    uint8_t  *layer = IconLayer();
    uint8_t **lists = *(uint8_t ***)(layer + 8);
    uint8_t *&node  = *(uint8_t **)(layer + 0x24);
    node            = *(uint8_t **)(lists[*(int *)(layer + 0x14)] + 4);
    while (*(unsigned *)node < key)
        node = *(uint8_t **)(node + 4);
    if (*(unsigned *)node == key)
        return node[8];
    return layer[0x28];
}

/* 0x402F90: owner id of a cell's territory (player slot + 1 of the player table) */
int CC_FASTCALL S4R_GfxOwnerId(int cell)
{
    const unsigned slot = ::game::map::Landscape::Get().OwnerSlot(cell);
    return static_cast<int>(::game::CPlayerManager::Info(slot).colour) + 1;
}

/* ------------------------------------------------------------------------ */
/* thunks for the hooks                                                       */
/* ------------------------------------------------------------------------ */

bool CC_THISCALL S4R_CStateGame_DrawGame(CStateGame *self) { return self->DrawGame(); }
void CC_THISCALL S4R_CStateGame_SetupMapLayers(CStateGame *self) { self->SetupMapLayers(); }
