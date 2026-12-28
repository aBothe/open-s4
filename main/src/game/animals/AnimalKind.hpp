/* game/animals/AnimalKind.hpp - the animal kinds and the effects (0x28-byte entries; the kinds at 0x68C9A0 (18), the
   effects at 0x68CC78 (8); no RTTI, a guess), see s4.h. The values come from the animal config (LoadAnimalData). */
#ifndef S4R_GAME_ANIMALS_ANIMALKIND_HPP
#define S4R_GAME_ANIMALS_ANIMALKIND_HPP

#include "msvc6.h"

namespace game {
namespace animals {

struct AnimalKind {
    int      landType;       /* +0x00 LAND_TYPE: the list (table A for kinds, B for effects) the entry joins */
    uint8_t  huntable;       /* +0x04 HUNTABLE (0 or 1) */
    uint8_t  runaway;        /* +0x05 RUNAWAY (0 or 1) */
    uint8_t  pad06[2];
    int      rangeA;         /* +0x08: from the land type (plain trees, light trees, deep trees) */
    int      rangeB;         /* +0x0C: to the land type (see LoadAnimalData) */
    int      speedDivider;   /* +0x10 SPEED_DIVIDER */
    int      race;           /* +0x14 RACE (-1 when not set) */
    int      searchRad;      /* +0x18 SEARCH_RAD (the same for all) */
    int      placed;         /* +0x1C: the animals placed of the kind with a race (0x415890) */
    int      sound;          /* +0x20 SOUND (-1 becomes 0) */
    uint8_t  soundInterval;  /* +0x24 SOUND_INTERVAL (a byte) */
    uint8_t  pad25[3];

    /* the kind table at 0x68C9A0 (the kinds 0 to 17, see FindKind) */
    static AnimalKind *Kinds() { return reinterpret_cast<AnimalKind *>(EXE_ADDRESS(0x0068C9A0)); }
    /* the effect table at 0x68CC78 (the effects 0 to 7, see FindEffect) */
    static AnimalKind *Effects() { return reinterpret_cast<AnimalKind *>(EXE_ADDRESS(0x0068CC78)); }
};

static_assert(sizeof(AnimalKind) == 0x28, "kind entry size");
static_assert(offsetof(AnimalKind, huntable) == 0x04, "huntable");
static_assert(offsetof(AnimalKind, race) == 0x14, "race");
static_assert(offsetof(AnimalKind, soundInterval) == 0x24, "soundInterval");

/* 0x415300 (stdcall, one argument): the entry of the kind, NULL when the index is not 0..0x11 */
AnimalKind *FindKind(int index);

/* 0x415320 (stdcall, one argument): the entry of the effect (the table at 0x68CC78, eight entries), NULL when the index is not 0..7 */
AnimalKind *FindEffect(int index);

/* 0x4152E0 (stdcall, one argument): the HUNTABLE flag of the kind, 0 when there is none */
uint8_t KindFlag(int index);

/* 0x4F31C0 (cdecl, one argument): the config section name of a kind (0..0x11; "<INVALID>" otherwise) */
const char *KindName(int index);

}
}

/* the hook entries */
game::animals::AnimalKind *CC_STDCALL S4R_FindKind(int index);
game::animals::AnimalKind *CC_STDCALL S4R_FindEffect(int index); /* 0x415320 (stdcall, ret 4) */
uint8_t CC_STDCALL S4R_KindFlag(int index);
const char *CC_CDECL S4R_KindName(int index);

#endif
