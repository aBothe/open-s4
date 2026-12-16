/**
 * @file CGoodTransportPriority.cpp
 * @brief CGoodTransportPriority
 * @details
 *   CGoodTransportPriority (vtable 0x5D7298), the sub-object of CEcoSector at +0x240: constructor 0x4A5A60 and its four table helpers 0x4A5AE0, 0x4A5C20, 0x4A5D70, 0x4A5ED0 (rebuilt). Still original: Save (vtable slot 1, 0x4A5700, calls 0x408740), the vtable slot 0 0x4A5900, the stream reader 0x4A57D0 and the search 0x4A5910
 */

/* CGoodTransportPriority.cpp - CGoodTransportPriority (CGoodTransportPriority.hpp): the sub-object of CEcoSector
   at +0x240, built by the constructor 0x4A5A60 */
#include "msvc6.h"
#include "game/ecosector/CGoodTransportPriority.hpp"

namespace game::ecosector {

/* the vtable of the class (RTTI CGoodTransportPriority, 0x5D7298) */
#define CGOODTRANSPORT_VTABLE  ((void *)0x005D7298)

/* a word of the table: the game global (uint16) at src is copied to priority at byte offset off (the original's
   mov ax/cx, word ptr [src]; mov word ptr [edx + off], ax/cx). The values are read when the code runs. */
struct PriorityCopy {
    uint8_t  off;
    uint32_t src;
};

/* the copies of the helpers, from the disassembly of 0x4A5AE0, 0x4A5C20, 0x4A5D70 and 0x4A5ED0 */
static const PriorityCopy kRomans[] = {
    { 0x08, 0x793EA8 },
    { 0x0A, 0x793968 },
    { 0x0C, 0x793988 },
    { 0x12, 0x793CA8 },
    { 0x14, 0x7939A8 },
    { 0x16, 0x793A68 },
    { 0x18, 0x793DF8 },
    { 0x1A, 0x793E78 },
    { 0x1C, 0x793908 },
    { 0x20, 0x793A58 },
    { 0x22, 0x793918 },
    { 0x24, 0x793958 },
    { 0x28, 0x7939F8 },
    { 0x2C, 0x793938 },
    { 0x2E, 0x793DE8 },
    { 0x30, 0x7939B8 },
    { 0x34, 0x793E98 },
    { 0x36, 0x793BB8 },
    { 0x3A, 0x793B28 },
    { 0x3C, 0x793D38 },
    { 0x3E, 0x793B98 },
    { 0x40, 0x793B58 },
    { 0x42, 0x793948 },
    { 0x44, 0x793C98 },
    { 0x46, 0x793AC8 },
    { 0x48, 0x793B08 },
    { 0x4C, 0x793B48 },
    { 0x4E, 0x793DD8 },
};
static const PriorityCopy kVikings[] = {
    { 0x0A, 0x793DA8 },
    { 0x0C, 0x793DC8 },
    { 0x0E, 0x793B88 },
    { 0x12, 0x793E48 },
    { 0x14, 0x793B78 },
    { 0x16, 0x793C78 },
    { 0x18, 0x793CC8 },
    { 0x1A, 0x793D08 },
    { 0x1C, 0x793D18 },
    { 0x20, 0x793BE8 },
    { 0x22, 0x793C38 },
    { 0x24, 0x793C58 },
    { 0x28, 0x793998 },
    { 0x2A, 0x793E08 },
    { 0x2C, 0x793C28 },
    { 0x2E, 0x793978 },
    { 0x30, 0x793E38 },
    { 0x32, 0x793CD8 },
    { 0x34, 0x7938C8 },
    { 0x36, 0x793818 },
    { 0x38, 0x793D48 },
    { 0x3A, 0x793F08 },
    { 0x3C, 0x793E58 },
    { 0x3E, 0x793AA8 },
    { 0x42, 0x793A38 },
    { 0x44, 0x7938E8 },
    { 0x46, 0x793A08 },
    { 0x48, 0x793898 },
    { 0x4C, 0x793D58 },
};
static const PriorityCopy kMayans[] = {
    { 0x06, 0x7938B8 },
    { 0x0A, 0x793828 },
    { 0x0C, 0x7937E8 },
    { 0x10, 0x793878 },
    { 0x12, 0x7938A8 },
    { 0x14, 0x793EF8 },
    { 0x16, 0x793BD8 },
    { 0x18, 0x793928 },
    { 0x1A, 0x793C68 },
    { 0x1C, 0x793C88 },
    { 0x1E, 0x7938D8 },
    { 0x20, 0x793B68 },
    { 0x22, 0x793AB8 },
    { 0x24, 0x793BF8 },
    { 0x26, 0x793888 },
    { 0x28, 0x793D68 },
    { 0x2C, 0x7937F8 },
    { 0x2E, 0x793A18 },
    { 0x30, 0x793A88 },
    { 0x34, 0x793E88 },
    { 0x36, 0x793C08 },
    { 0x3A, 0x793CF8 },
    { 0x3C, 0x793838 },
    { 0x3E, 0x793A78 },
    { 0x42, 0x793C48 },
    { 0x44, 0x793EE8 },
    { 0x46, 0x793E28 },
    { 0x48, 0x793808 },
    { 0x4A, 0x793C18 },
    { 0x4C, 0x7937D8 },
};
static const PriorityCopy kTrojans[] = {
    { 0x58, 0x793B18 },
    { 0x0A, 0x793AE8 },
    { 0x0C, 0x793848 },
    { 0x50, 0x793D28 },
    { 0x12, 0x7939E8 },
    { 0x14, 0x7939C8 },
    { 0x16, 0x7939D8 },
    { 0x54, 0x793F18 },
    { 0x18, 0x793868 },
    { 0x1A, 0x793CE8 },
    { 0x1C, 0x793E68 },
    { 0x52, 0x793858 },
    { 0x20, 0x793A98 },
    { 0x22, 0x793D78 },
    { 0x24, 0x793D98 },
    { 0x28, 0x793A28 },
    { 0x2C, 0x793AF8 },
    { 0x2E, 0x793B38 },
    { 0x30, 0x793BA8 },
    { 0x34, 0x793EC8 },
    { 0x36, 0x793E18 },
    { 0x3A, 0x793CB8 },
    { 0x3C, 0x793ED8 },
    { 0x3E, 0x793BC8 },
    { 0x42, 0x7938F8 },
    { 0x44, 0x793D88 },
    { 0x46, 0x793A48 },
    { 0x56, 0x793DB8 },
    { 0x48, 0x793EB8 },
    { 0x4C, 0x793AD8 },
};

/* the count each helper stores (+0x5C) */
static const int kRomansCount = 0x1C; /* 0x4A5AE0 */
static const int kVikingsCount = 0x1D; /* 0x4A5C20 */
static const int kMayansCount = 0x1E; /* 0x4A5D70 */
static const int kTrojansCount = 0x1E; /* 0x4A5ED0 */

/* the common part of the four helpers: the table zeroed (+4..+0x59: rep stosd of 0x15 dwords and a stosw), the
   copies, then the count */
static void FillPriority(CGoodTransportPriority *self, const PriorityCopy *copies, unsigned n, int count)
{
    for (unsigned i = 0; i < 0x56; i++)
        ((uint8_t *)self)[4 + i] = 0;
    for (unsigned i = 0; i < n; i++)
        *(uint16_t *)((uint8_t *)self + copies[i].off) = *(const uint16_t *)(uintptr_t)copies[i].src;
    self->count = count;
}

#define ARRAY_COUNT(a) ((unsigned)(sizeof(a) / sizeof((a)[0])))

/* 0x4A5AE0 (thiscall, ret 0) */
void CGoodTransportPriority::FillRomans() { FillPriority(this, kRomans, ARRAY_COUNT(kRomans), kRomansCount); }
/* 0x4A5C20 (thiscall, ret 0) */
void CGoodTransportPriority::FillVikings() { FillPriority(this, kVikings, ARRAY_COUNT(kVikings), kVikingsCount); }
/* 0x4A5D70 (thiscall, ret 0) */
void CGoodTransportPriority::FillMayans() { FillPriority(this, kMayans, ARRAY_COUNT(kMayans), kMayansCount); }
/* 0x4A5ED0 (thiscall, ret 0) */
void CGoodTransportPriority::FillTrojans() { FillPriority(this, kTrojans, ARRAY_COUNT(kTrojans), kTrojansCount); }

/* 0x4A5A60 (thiscall, ret 4): the vtable, then the table of the tribe (the low byte of the argument; DarkTribe (3)
   and values above 4 have none), then the flag. Returns this, as the original's eax. */
CGoodTransportPriority *CGoodTransportPriority::Construct(game::simulation::TribeKind tribe)
{
    vtable = CGOODTRANSPORT_VTABLE;
    switch (tribe) {
    case game::simulation::TribeKind::Romans: FillRomans(); break;
    case game::simulation::TribeKind::Vikings: FillVikings(); break;
    case game::simulation::TribeKind::Mayans: FillMayans(); break;
    case game::simulation::TribeKind::Trojans: FillTrojans(); break;
    default: break;   /* DarkTribe and values above 4: no table */
    }
    ready = 1;
    return this;
}

}

game::ecosector::CGoodTransportPriority *CC_THISCALL S4R_CGoodTransportPriority_Ctor(game::ecosector::CGoodTransportPriority *self, game::simulation::TribeKind tribe)
{
    return self->Construct(tribe);
}

void CC_THISCALL S4R_CGoodTransportPriority_Romans(game::ecosector::CGoodTransportPriority *self) { self->FillRomans(); }
void CC_THISCALL S4R_CGoodTransportPriority_Vikings(game::ecosector::CGoodTransportPriority *self) { self->FillVikings(); }
void CC_THISCALL S4R_CGoodTransportPriority_Mayans(game::ecosector::CGoodTransportPriority *self) { self->FillMayans(); }
void CC_THISCALL S4R_CGoodTransportPriority_Trojans(game::ecosector::CGoodTransportPriority *self) { self->FillTrojans(); }
