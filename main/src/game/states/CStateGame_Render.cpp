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
 */
#include "s4.h"
#include "game/states/CStateGame.hpp"
#include "game/ObjectBase.hpp"
#include "engine/IGfxEngine.hpp"

using ::game::states::game::CStateGame;
using ::game::simulation::ObjectBase;
using ::game::simulation::ObjectKind;
using engine::SGfxRenderConfiguration;

#define g_renderCfg      GAME_VAR(SGfxRenderConfiguration, 0x007B9398)
#define g_mapSize        GAME_VAR(int, 0x006829A8)
#define g_mapLandscape   GAME_VAR(void *, 0x006829A0)
#define g_mapLayer2      GAME_VAR(uint16_t *, 0x006829A4)
#define g_mapObjectIds   GAME_VAR(uint16_t *, 0x00681E08)  /* object id per cell */
#define g_mapTerritory   GAME_VAR(uint16_t *, 0x009A4124)  /* per cell: index into g_territories */
#define g_territories    ((const uint8_t *)0x009040F8)     /* 0x14 bytes each; low nibble of the first dword: player slot */
#define g_pIconLayer     GAME_VAR(uint8_t *, 0x00681CEC)
#define g_pMapVisibility GAME_VAR(void *, 0x0066063C)
#define g_localPlayerIdx GAME_VAR(int, 0x007D2080)
#define PLAYER_INT(i, off) GAME_VAR(int, 0x007D19B4 + (i) * 0x30 + (off))

/* minimap colours (12 bytes each) and switches */
namespace game::states::game {
struct MiniMapColor { uint32_t c[3]; };
}
using ::game::states::game::MiniMapColor;
#define g_miniMapColor   GAME_VAR(MiniMapColor, 0x00681E10)        /* the callback's result */
#define g_playerColors   ((const MiniMapColor *)0x007D1404)       /* by player; [12] = other objects */
#define g_groundColors   ((const MiniMapColor *)0x007D1520)       /* by player slot of the territory */
#define g_miniMapLayerOn ((const int *)0x007D1508)                /* by category; [3] = territories */
/* object kind (+0x0A) -> category, 1 = player colour; keyed by ObjectKind (any byte value is a valid key) */
struct MiniMapCategories {
    int byKind[256];
    int operator[](::game::simulation::ObjectKind kind) const { return byKind[(uint8_t)kind]; }
};
#define g_miniMapCategory (*(const MiniMapCategories *)0x007D1790)
/* the kind used for a settler with flags & 0xF (not an object kind of the table, but a key of g_miniMapCategory) */
constexpr ::game::simulation::ObjectKind kMiniMapSettlerKind = static_cast<::game::simulation::ObjectKind>(0x16);

/* ------------------------------------------------------------------------ */
/* the game's frame and map layers                                           */
/* ------------------------------------------------------------------------ */

/* 0x4C6110 */
bool CStateGame::DrawGame()
{
    DWORD start  = timeGetTime();
    bool  ok     = engine::IGfxEngine::Current()->RenderFrame(false, false);
    FrameDrawn() = 1;
    RenderTime() = timeGetTime() - start;
    return ok;
}

/* 0x4C64B0 */
void CStateGame::SetupMapLayers()
{
    engine::IGfxEngine::Current()->SetGfxLayerAccess(g_mapSize, g_mapLandscape);
    engine::IGfxEngine::Current()->SetObjectLayerAccess(S4R_GfxObjectInfo, g_mapObjectIds, g_mapLayer2);
    engine::IGfxEngine::Current()->SetMiniMapColorCallback(S4R_GfxMiniMapColor);
    engine::IGfxEngine::Current()->SetIconCallbacks(S4R_GfxIconSelect, S4R_GfxIconGet);
    engine::IGfxEngine::Current()->EnableIconLayer(false);
    ((void (CC_THISCALL *)(void *))VFUNC(g_pMapVisibility, 4))(g_pMapVisibility);
}

/* 0x476D00: what GfxEngine draws for an object: the object's vfunc 5 */
SGfxObjectInfo *CC_FASTCALL S4R_GfxObjectInfo(unsigned id, int unused)
{
    void *obj = g_objects[id];
    return ((SGfxObjectInfo * (CC_THISCALL *)(void *)) VFUNC(obj, 5))(obj);
}

static SGfxColor *SetMiniMapColor(const MiniMapColor &c)
{
    g_miniMapColor = c;
    return (SGfxColor *)&g_miniMapColor;
}

/* 0x402DD0: colour of a map cell on the minimap, NULL = landscape */
SGfxColor *CC_FASTCALL S4R_GfxMiniMapColor(unsigned cell)
{
    unsigned id = g_mapObjectIds[cell];
    const ::game::simulation::ObjectBase *obj;
    if (id != 0 && (obj = g_objects[id]) != NULL && (obj->byte20 & 0xF0) != 0) {
        uint32_t flags = (uint32_t)obj->field14;
        if (flags & 0x10000000) {
            int category = g_miniMapCategory[obj->kind];
            if (g_miniMapLayerOn[category] != 0) {
                if (category != 1)
                    return SetMiniMapColor(g_playerColors[12]);
                return SetMiniMapColor(g_playerColors[g_localPlayerIdx]);
            }
        } else {
            unsigned owner = obj->byte20 >> 4;
            ::game::simulation::ObjectKind kind = obj->kind;
            if ((flags & 0xF) != 0 && kind == ::game::simulation::ObjectKind::Settler)
                kind = kMiniMapSettlerKind;
            int category = g_miniMapCategory[kind];
            if (g_miniMapLayerOn[category] != 0) {
                if (category != 1)
                    return SetMiniMapColor(g_playerColors[12]);
                return SetMiniMapColor(g_playerColors[owner]);
            }
        }
    }
    if (g_miniMapLayerOn[3] == 0)
        return NULL;
    unsigned slot = *(const uint32_t *)(g_territories + g_mapTerritory[cell] * 0x14) & 0xF;
    if (slot == 0)
        return NULL;
    return SetMiniMapColor(g_groundColors[slot]);
}

/* 0x402F20 / 0x402F30: the icon layer, a sorted list {key, next, icon byte} per list index */
void CC_FASTCALL S4R_GfxIconSelect(int list) { *(int *)(g_pIconLayer + 0x14) = list; }

uint8_t CC_FASTCALL S4R_GfxIconGet(unsigned key)
{
    uint8_t  *layer = g_pIconLayer;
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
    unsigned slot = *(const uint32_t *)(g_territories + g_mapTerritory[cell] * 0x14) & 0xF;
    return PLAYER_INT(slot, 0x10) + 1;
}

/* ------------------------------------------------------------------------ */
/* thunks for the hooks                                                       */
/* ------------------------------------------------------------------------ */

bool CC_THISCALL S4R_CStateGame_DrawGame(CStateGame *self) { return self->DrawGame(); }
void CC_THISCALL S4R_CStateGame_SetupMapLayers(CStateGame *self) { self->SetupMapLayers(); }
