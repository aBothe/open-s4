/**
 * @file CGameType_Ctor.cpp
 * @brief CGameType::Construct (0x583830): the constructor of the game's clock and type object.
 * @details
 *   thiscall on the object, no arguments, plain ret; eax = this. Original listing, in order:
 *     typeName: allocator byte = 0 (the byte the listing copies from [esp+3]: MSVC6's empty std::allocator, uninitialised
 *               by design and never read, so 0 is stored), then _Tidy(false)
 *     modeName: allocator byte = 0, the buffer, length and capacity are set to 0 (no _Tidy)
 *     tick and +0x04..+0x17 = 0; +0x18 = 0; +0x1C = 0x180000; +0x20 = +0x24 = -1; +0x28 = 0
 *     random = { seed 0x46F6F, counter 0 }
 *     type = settings.m_gameMode; typeName = the name at 0x65D434[type]
 *     modeIndex = settings.m_30c; modeName = the name at 0x65D418[modeIndex]
 *     notSinglePlayer = settings.m_isSinglePlayer == 0; +0x65 = 0
 *     +0x34 = settings.m_2bc; +0x38 = settings.m_2c0; +0x68..+0x6E = the 7 bytes at settings.m_2d4
 *     isLadderGame = settings.isLadderGame
 *   The settings object is CGameSettings::Current() (0x7B65C0). The string assignments are the listing's inline
 *   _Grow + copy + _Eos, done here by MsvcString::Assign.
 *   Unwind: when an assignment throws, the original releases the two names (the caller's clock guard is not yet armed).
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "game/CGameType.hpp"
#include "game/CGameSettings.hpp"

namespace game {

namespace {
/* the name tables of the original: const char * entries, indexed by the game mode (0x65D434) and by the mode index (0x65D418) */
const char *const kGameTypeNames[5] = {"NONE", "Singleplayer", "Multiplayer", "Campaign", "Tutorial"};
const char *const kGameModeNames[7] = {"NONE", "Conflict Mode", "Cooperation Mode", "--not found---", "--not found---", "--not found---", "--not found---"};
const char *const *GameTypeNameTable() { return kGameTypeNames; }
const char *const *GameModeNameTable() { return kGameModeNames; }
} /* namespace */

CGameType *CGameType::Construct()
{
    /* the two strings: the allocator bytes are 0; typeName is initialised by _Tidy(false), modeName by zeroing its fields */
    typeName.InitEmpty();
    modeName.allocator = 0;
    modeName.ptr = nullptr;
    modeName.len = 0;
    modeName.res = 0;

    /* from here on a throw in the assignments below releases both names (reverse order of construction) */
    msvc6::UnwindGuard onThrow([this] {
        modeName.ReleaseShared();
        typeName.ReleaseShared();
    });

    tick = 0;
    engineTickCounter = 0;
    mapSize = 0;
    mapWidth = 0;
    mapHeight = 0;
    viewX = 0;
    viewY = 0;
    zoom = 0x00180000;
    mouseX = -1;
    mouseY = -1;
    unknown28 = 0;
    random.seed = 0x00046F6Fu;
    random.counter = 0;

    const CGameSettings *const settings = CGameSettings::Current();
    type = settings->m_gameMode;
    typeName.Assign(GameTypeNameTable()[type]);

    modeIndex = settings->m_30c;
    modeName.Assign(GameModeNameTable()[modeIndex]);
    onThrow.Dismiss();

    notSinglePlayer = settings->m_isSinglePlayer == 0 ? 1 : 0;
    unknown65 = 0;
    settingsFlag34 = settings->m_2bc;
    settingsInt38 = settings->m_2c0;
    /* m_2d4 (int), m_2d8 (word) and m_2da (byte) are copied as the seven bytes they are */
    const uint8_t *from = reinterpret_cast<const uint8_t *>(&settings->m_2d4);
    for (unsigned i = 0; i < sizeof settings2D4; ++i)
        settings2D4[i] = from[i];
    isLadderGame = settings->isLadderGame;
    return this;
}

} /* namespace game */

/* hook thunk: 0x583830. Returns this in eax, as the original does. */
game::CGameType *CC_THISCALL S4R_CGameType_Construct(game::CGameType *self)
{
    game::CGameType *const built = self->Construct();
    S4R_NO_TAIL_JUMP();
    return built;
}
