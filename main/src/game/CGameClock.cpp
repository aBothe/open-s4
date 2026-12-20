/* game/CGameClock.cpp - the game clock (CGameClock.hpp). The accessors are inline in the header: the global instance is the
   object at 0xA32A04, and its dword at +0x20 is the tick (0x4FAE40 reads it as a dword; 0x5085E0 stores it as g_aiTickValue). */
#include "s4.h"
#include "game/CGameClock.hpp"
