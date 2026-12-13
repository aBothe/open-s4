/* CCallReport.cpp - CCallReport (CCallReport.hpp, a guess): 0x455660 (Report) */
#include "s4.h"
#include "game/roles/CCallReport.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/ObjectBase.hpp"

namespace game {
namespace roles {

namespace {

/* the neighbour offsets: pairs of signed bytes, 4 bytes per step (the y byte at ebx-1, the x byte at ebx) */
#define CELL_OFFSET_TABLE_BEGIN ((const int8_t *)0x0066E6ED)
#define CELL_OFFSET_TABLE_END   ((const int8_t *)0x0066F68D)
/* a word per cell: the object id that occupies it (0x681E08) */
#define CELL_OBJECT_IDS         GAME_VAR(uint16_t *, 0x00681E08)
/* a word per cell: the record index of the cell (0x681DFC) */
#define CELL_RECORD_IDS         GAME_VAR(uint16_t *, 0x00681DFC)
/* the record table: 20 bytes per record; its dword at +4 is the one the check reads (low 16 bits) */
#define RECORD_TABLE_DWORD_1    ((uint32_t *)0x009040FC)

}

/* 0x455660 (thiscall, three arguments; ret 0xC) */
bool CCallReport::Report(int id, int x, int y)
{
    const int width = ROLE_MAP_SIZE;
    for (const int8_t *p = CELL_OFFSET_TABLE_BEGIN; p < CELL_OFFSET_TABLE_END; p += 4) {
        /* the original's pairing: the second argument (x) with the byte at ebx-1, the third (y) with the byte at ebx */
        const int nx = y + p[0];  /* the y argument, the byte at ebx */
        const int ny = x + p[-1]; /* the x argument, the byte at ebx-1 */
        /* both must be inside the square map (the unsigned compare also refuses negative values) */
        if (static_cast<unsigned>(nx) >= static_cast<unsigned>(width) || static_cast<unsigned>(ny) >= static_cast<unsigned>(width)) {
            continue;
        }
        const int cell = width * nx + ny;
        if (CELL_OBJECT_IDS[cell] != 0) {
            continue;
        }
        const uint32_t record = CELL_RECORD_IDS[cell];
        if ((RECORD_TABLE_DWORD_1[record * 5] & 0xFFFF) == 0) {
            continue;
        }
        /* the first free cell: the id goes into the cell, the settler's position is set and it sends its goal */
        CELL_OBJECT_IDS[cell] = static_cast<uint16_t>(id);
        game::simulation::ObjectBase *settler = reinterpret_cast<game::simulation::ObjectBase *const *>(0x00738A4C)[id];
        settler->pos = (nx << 16) + ny; /* the original's packed value (x shifted up); see ObjectBase.hpp for the pos note */
        GoalTable::SendOwnGoal(settler);
        return true;
    }
    return false;
}

}
}

bool CC_THISCALL S4R_CCallReport_Report(game::roles::CCallReport *self, int id, int x, int y)
{
    const bool found = self->Report(id, x, y);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
    return found;
}
