/* game/map/IFogging.hpp - the fog interface: the abstract base of CFogging (the exe's base table has all of its 20 slots pure).
 * The slots are the exe's slot numbers in the same order (0 to 19): slots 0 and 1 are stdcall (this on the stack, ret 8),
 * the others thiscall. Slots 16 to 19 read the cell index (CellLevelsPrimary, CellLevelsSecondary, GridPreviousLevel, GridCurrentLevel). */
#pragma once

#include "msvc6.h"
#include "game/map/FogCell.hpp"

namespace game::simulation {
class ObjectBase;
}

namespace game::map {

class IFogging {
public:
    /* the argument of SetLifted (0x51A3A0). The original passes it as a dword and reads its low byte; 0 and 1 are the
       only values. */
    enum class FogLift : uint8_t {
        Off = 0, /* the fog is updated (Update) */
        On = 1,  /* the fog is lifted (the end of a game, the Lua command 0x486AA0, the cheat "!marcopolo") */
    };

    /* slot 0 (0x51B750): the save read; the stream is io::stream::CMemStream */
    virtual void CC_STDCALL ReadState(void *stream) = 0;
    /* slot 1 (0x51B8D0): the save write */
    virtual void CC_STDCALL WriteState(void *stream) = 0;
    /* slot 2 (0x51AD30): attaches the grid and the level array */
    virtual void AttachGrid(FogCell *grid, uint8_t *levels) = 0;
    /* slot 3 (0x51AD90): clears the state */
    virtual void Reset() = 0;
    /* slot 4 (0x51B080): the fog update */
    virtual void Update() = 0;
    /* slot 5 (0x51B130): one step of the fog switch */
    virtual void SwitchMode() = 0;
    /* slot 6 (0x51A650): every cell gets the same level */
    virtual void FillLevels(int arg) = 0;
    /* slot 7 (0x51B4C0): the stamp at (x, y) for the level */
    virtual void Stamp(int x, int y, uint32_t level) = 0;
    /* slot 8 (0x51B630): whether the cell (x, y) is visible for the local player; the answer is al */
    virtual bool IsCellVisible(int x, int y) = 0;
    /* slot 9 (0x51A380): whether the fog is lifted */
    virtual bool IsLifted() = 0;
    /* slot 10 (0x51A3A0): lifts the fog or resumes its updates */
    virtual void SetLifted(FogLift lift) = 0;
    /* slot 11 (0x51A3F0): sets the second flag (alliesDontRevealFogRequested) */
    virtual void SetAlliesDontRevealFog(uint32_t value) = 0;
    /* slot 12 (0x51A410): alliesDontRevealFog takes alliesDontRevealFogRequested, then the update (slot 4) runs */
    virtual void ResetFogging() = 0;
    /* slot 13 (0x51A430): landExploredCheckEnabled takes the argument, the sector sweep restarts */
    virtual void EnableLandExploredCheck(uint32_t value) = 0;
    /* slot 14 (0x51A450): whether the sector row has reached the map width / 16 */
    virtual bool IsLandExplored() = 0;
    /* slot 15 (0x51B6C0): appends a reveal record (x, y, untilTick, level) */
    virtual void AddRevealRecord(uint32_t x, uint32_t y, uint32_t untilTick, uint32_t level) = 0;
    /* slots 16 and 17 (0x51A310 / 0x51A320): bits 0-2 / bits 3-5 of the cell level byte at the index */
    virtual uint32_t CellLevelsPrimary(int index) = 0;
    virtual uint32_t CellLevelsSecondary(int index) = 0;
    /* slots 18 and 19 (0x51A340 / 0x51A360): bits 0-2 / bits 3-5 of the grid state at the index */
    virtual uint32_t GridPreviousLevel(int index) = 0;
    virtual uint32_t GridCurrentLevel(int index) = 0;
};

} /* namespace game::map */
