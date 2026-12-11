/* game/roles/RoleConstants.hpp - constants shared by the role layer (ISettlerRole, ISelectableSettlerRole, IBuildingRole,
   IPileRole, GoalTable) and by more than one role family: game addresses, vtable slots (index = offset / 4), settler flag
   bits and the goal table layout. Constants that only one family uses are in settlers/SettlerConstants.hpp,
   buildings/BuildingConstants.hpp, buildings/BuildingTypeTable.hpp and piles/PileConstants.hpp. The names of a single
   role's event types and states stay in that role's .cpp. */
#ifndef S4R_ROLECONSTANTS_HPP
#define S4R_ROLECONSTANTS_HPP

#include "msvc6.h"
#include "game/ObjectBase.hpp"

/* game globals */
#define ROLE_MAP_SIZE      GAME_VAR(int, 0x006829A8)           /* the map is square: size x size cells */
#define ROLE_MAP_FLAGS     GAME_VAR(uint8_t *, 0x00681CF0)     /* one byte per cell, index = y * size + x */
#define ROLE_GOAL_OBJECT   GAME_VAR(void *, 0x00A32A24)        /* the GoalTable object (0x4742F0's ecx) */
#define ROLE_MANAGER_OBJ   GAME_VAR(void *, 0x0062C8DC)        /* the manager whose slot 7 is called on a pioneer's goal */
#define ROLE_PLAYER        GAME_VAR(int, 0x007D2080)           /* the human player's number */
#define ROLE_STAT_OBJECT   ((void *)0x0072C450)                /* the object of 0x455660 (report of the call event) */
#define ROLE_TAIL_OBJECT   ((void *)0x00794B98)                /* the object of 0x4AF230 */

/* the goal table at 0x72E148 (guess: no RTTI): 70 entries per settler kind, 44 bytes each; the pointer at +0x1C of an
   entry points to a table of words. GoalTable::Lookup indexes the object at ROLE_GOAL_OBJECT with 267 * kind + word. */
#define ROLE_GOAL_TABLE          0x0072E148
#define ROLE_GOAL_ENTRY_SIZE     44
#define ROLE_GOAL_ENTRIES_KIND   70
#define ROLE_GOAL_PTR_OFFSET     0x1C
#define ROLE_GOAL_LOOKUP_KIND    267

/* vtable slots of the roles (index = offset / 4) */
#define ROLE_VT_BASE_STEP        4    /* 0x10: the base step 0x458F20, one argument */
#define ROLE_VT_RELEASE_STEP     9    /* 0x24: one argument (the role's step after a release) */
#define ROLE_VT_SETTASK          13   /* 0x34: one argument (the entity) */
#define ROLE_VT_RELEASE          16   /* 0x40: two arguments (the settler, the value), the base release 0x459470 */

/* vtable slots of the other objects */
#define SETTLER_VT_GOAL          28   /* 0x70: two arguments (the result of the goal lookup, the word) */
#define GUI_VT_OBJECT            7    /* 0x1C: one argument (the manager's call with the settler's id) */
#define OBJECT_VT_STATE          32   /* 0x80: one argument (the settler's id) */
#define OBJECT_VT_CHECK          35   /* 0x8C: two arguments (the settler's type byte, its id); returns the goal position */
#define OBJECT_VT_GOAL           41   /* 0xA4: one argument (the settler's id) */

/* the debug dump's stream writers (IAT imports of the stream operators; the arguments are the stream and the value) */
#define DUMP_BOOL(s, v)    ((void *(CC_THISCALL *)(void *, bool))IAT_PTR(0x005C1574))((s), (bool)(v))   /* DUMP_BOOL */
#define DUMP_CHAR(s, c)    ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))((s), (c))   /* DUMP_CHAR */
#define DUMP_INT(s, v)     ((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))((s), (int)(v))   /* DUMP_INT */
#define DUMP_SHORT(s, v)   ((void *(CC_THISCALL *)(void *, short))IAT_PTR(0x005C159C))((s), (short)(v))   /* DUMP_SHORT */
#define DUMP_UINT(s, v)    ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))((s), (unsigned)(v))   /* DUMP_UINT */
#define DUMP_USHORT(s, v)  ((void *(CC_THISCALL *)(void *, unsigned short))IAT_PTR(0x005C15B0))((s), (unsigned short)(v))   /* DUMP_USHORT */

/* settler flag bits (ObjectBase::field14) */
#define SETTLER_FLAG_GOAL        0x2000       /* set by the goal events and the logic step */
#define SETTLER_FLAG_TASK        0x100000     /* set for a goal of an object (cleared by the logic step) */
#define SETTLER_FLAG_HANDLED     0x20000000   /* the event was converted into a goal (checked by the default case) */

/* the cell byte bit cleared when a role releases its position: its meaning is not known (the original's `and cl, 0xDF`) */
#define ROLE_CELL_BIT_RELEASE    0xDF

#endif
