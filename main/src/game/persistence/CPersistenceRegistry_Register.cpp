/* game/persistence/CPersistenceRegistry_Register.cpp - 0x409770: the registration of the persistent classes. Each call of
 * 0x408770 (not rebuilt; cdecl: the address of the class's id variable, the factory that reads an object from a stream, and
 * the id, 0 for the next free one) adds one class to the registry. A flag keeps it to the first run. */
#include "msvc6.h"
#include "game/persistence/CPersistenceRegistry.hpp"

namespace {
struct ClassEntry {
    uint32_t idVariable; /* the address of the class's id global */
    uint32_t factory;    /* the address of its stream factory */
};

/* 78 entries, in the original's order */
const ClassEntry kClasses[] = {
    {0x00628180, 0x00409D40}, {0x0062A044, 0x00409EC0}, {0x00627750, 0x00409E60}, {0x006276A0, 0x0040A0A0},
    {0x00626C80, 0x00409F20}, {0x00626CC4, 0x00409F80}, {0x00626CE0, 0x00409FE0}, {0x00626CA0, 0x0040A040},
    {0x00626AD0, 0x00409E00}, {0x006276C4, 0x0040A100}, {0x00627700, 0x0040A160}, {0x0062772C, 0x0040A1C0},
    {0x00627AD0, 0x0040A220}, {0x00627AD4, 0x0040A280}, {0x00627AD8, 0x0040A2E0}, {0x00627ADC, 0x0040A3A0},
    {0x00628138, 0x0040A400}, {0x0062815C, 0x0040A460}, {0x00628974, 0x0040A4C0}, {0x00628A1C, 0x0040A580},
    {0x00628AA4, 0x0040A5E0}, {0x00628AA8, 0x0040A6A0}, {0x00628AAC, 0x0040A700}, {0x00628AB0, 0x0040A760},
    {0x00628AB4, 0x0040A7C0}, {0x006291E4, 0x0040A520}, {0x00629218, 0x0040A880}, {0x0062921C, 0x0040A8E0},
    {0x00629220, 0x0040A940}, {0x006293D8, 0x0040A9A0}, {0x006293DC, 0x0040AA00}, {0x006293E0, 0x0040AA60},
    {0x006293E4, 0x0040AAC0}, {0x00629474, 0x0040AB20}, {0x00629478, 0x0040A340}, {0x0062947C, 0x0040AB80},
    {0x006294BC, 0x0040ABE0}, {0x006294DC, 0x0040AC40}, {0x0062963C, 0x0040ACA0}, {0x00629D44, 0x0040B300},
    {0x0062965C, 0x0040AD00}, {0x006296F8, 0x0040AD60}, {0x00629730, 0x0040ADC0}, {0x00629750, 0x0040AE20},
    {0x006299FC, 0x0040AE80}, {0x00629B9C, 0x0040AEE0}, {0x00629CE8, 0x0040AF40}, {0x00629F40, 0x0040AFA0},
    {0x00629FC4, 0x0040B000}, {0x00629FE4, 0x0040B060}, {0x0062A004, 0x0040B120}, {0x0062BEC4, 0x0040B180},
    {0x0062BF14, 0x0040B1E0}, {0x0062BF80, 0x0040B0C0}, {0x0062C03C, 0x0040B240}, {0x0062C0C0, 0x0040B2A0},
    {0x0062C114, 0x0040B3C0}, {0x0062C210, 0x0040B420}, {0x0062C218, 0x0040B480}, {0x0062C214, 0x0040B4E0},
    {0x0062C21C, 0x0040B540}, {0x0062C2B8, 0x0040B5A0}, {0x0062C30C, 0x0040B600}, {0x0062C50C, 0x0040B660},
    {0x0062C728, 0x00409DA0}, {0x0062C724, 0x00409CE0}, {0x0064FFF8, 0x0040B960}, {0x00650224, 0x0040B900},
    {0x0064EDB0, 0x0040B8A0}, {0x00628A20, 0x0040A640}, {0x0062C510, 0x0040B6C0}, {0x0062C518, 0x0040B720},
    {0x0062C514, 0x0040B780}, {0x0062C51C, 0x0040B7E0}, {0x0062C038, 0x0040B360}, {0x0062C650, 0x0040B840},
    {0x00628AB8, 0x0040A820}, {0x00629C6C, 0x0040B9C0},
};

using RegisterClassFn = void (CC_CDECL *)(int *idVariable, void *factory, int id);
}

namespace game::persistence {

void RegisterClasses()
{
    uint8_t &registered = GAME_VAR(uint8_t, 0x006829FE);
    if (registered != 0)
        return;
    for (const ClassEntry &entry : kClasses)
        reinterpret_cast<RegisterClassFn>(0x00408770)(reinterpret_cast<int *>(entry.idVariable),
                                                      reinterpret_cast<void *>(entry.factory), 0);
    registered = 1;
}

}

void CC_CDECL S4R_PersistenceRegistry_RegisterClasses()
{
    game::persistence::RegisterClasses();
    S4R_NO_TAIL_JUMP();
}
