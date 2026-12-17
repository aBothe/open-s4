/* game/ecosector/CGoodTransportPriority.hpp - CGoodTransportPriority (RTTI name, vtable 0x5D7298), the sub-object of
   CEcoSector at +0x240: one priority per good (GoodKind), filled for the tribe from the TransportPriority configuration
   variables <TRIBE>_<GOOD>. Goods the tribe has no variable for stay 0. */
#ifndef S4R_CGOODTRANSPORTPRIORITY_HPP
#define S4R_CGOODTRANSPORTPRIORITY_HPP

#include "msvc6.h"
#include "msvc6_stream.h"
#include "config/CConfigVar.hpp"
#include "game/GoodKind.hpp"
#include "game/TribeKind.hpp"

namespace game::ecosector {

class CGoodTransportPriority {
public:
    CGoodTransportPriority *Construct(game::simulation::TribeKind tribe); /* 0x4A5A60 */
    void FillRomans();                 /* 0x4A5AE0 */
    void FillVikings();                /* 0x4A5C20 */
    void FillMayans();                 /* 0x4A5D70 */
    void FillTrojans();                /* 0x4A5ED0 */
    uint32_t StampValue() const;           /* 0x4A5900, vtable slot 0 */
    /* 0x4A5910: writes up to count goods to out, by ascending priority value, leaving out the goods with 0.
       Returns count (the original's eax) */
    int GoodsByPriority(game::simulation::GoodKind *out) const;
    /* 0x4A5990: kToFront gives the good priority 1, kToBack the priority count, and the goods in between move by one.
       Any other change swaps the good with the one whose priority is that much higher or lower, if there is one */
    void ChangePriority(game::simulation::GoodKind good, int change);
    /* 0x4A5700 (vtable slot 1): the stamp of the base record, then the priorities as the save writes them */
    void Save(msvc6::OStream &stream);
    /* 0x4A57D0 (thiscall, ret 4): the reader of Save; returns this. Not a vtable slot (the vtable is StampValue, Save) */
    CGoodTransportPriority *Read(msvc6::IStream &stream);

    static constexpr int kToFront = 0;
    static constexpr int kToBack = 100;

    void    *vtable;                                        /* +0x00: 0x5D7298 (no C++ virtuals: the vtable is the original's) */
    uint16_t priority[game::simulation::kGoodKindCount];    /* +0x04: indexed by GoodKind */
    int32_t  count;                                         /* +0x5C: the number of goods the tribe has a priority for */
    uint8_t  ready;                                         /* +0x60: 1 after the constructor */

private:
    struct Entry {
        game::simulation::GoodKind         good;
        const config::CStaticConfigVarInt &var;
    };
    template <int N> void Fill(const Entry (&rows)[N]);
};

static_assert(sizeof(CGoodTransportPriority) == 0x64, "CGoodTransportPriority is 0x64 bytes: CEcoSector +0x240..+0x2A4");
static_assert(offsetof(CGoodTransportPriority, vtable) == 0x00, "CGoodTransportPriority layout");
static_assert(offsetof(CGoodTransportPriority, priority) == 0x04, "CGoodTransportPriority layout");
static_assert(offsetof(CGoodTransportPriority, count) == 0x5C, "CGoodTransportPriority layout");
static_assert(offsetof(CGoodTransportPriority, ready) == 0x60, "CGoodTransportPriority layout");

}

/* 0x4A5A60 (thiscall, ret 4): the constructor; returns this */
game::ecosector::CGoodTransportPriority * CC_THISCALL S4R_CGoodTransportPriority_Ctor(game::ecosector::CGoodTransportPriority *self, game::simulation::TribeKind tribe);
/* 0x4A5AE0, 0x4A5C20, 0x4A5D70, 0x4A5ED0 (thiscall, ret 0): the table of Romans, Vikings, Mayans and Trojans */
void CC_THISCALL S4R_CGoodTransportPriority_Romans(game::ecosector::CGoodTransportPriority *self);
void CC_THISCALL S4R_CGoodTransportPriority_Vikings(game::ecosector::CGoodTransportPriority *self);
void CC_THISCALL S4R_CGoodTransportPriority_Mayans(game::ecosector::CGoodTransportPriority *self);
void CC_THISCALL S4R_CGoodTransportPriority_Trojans(game::ecosector::CGoodTransportPriority *self);
/* 0x4A5900 (thiscall, ret 0), 0x4A5910 (thiscall, ret 4), 0x4A5990 (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_CGoodTransportPriority_StampValue(const game::ecosector::CGoodTransportPriority *self);
int CC_THISCALL S4R_CGoodTransportPriority_GoodsByPriority(const game::ecosector::CGoodTransportPriority *self, game::simulation::GoodKind *out);
void CC_THISCALL S4R_CGoodTransportPriority_ChangePriority(game::ecosector::CGoodTransportPriority *self, game::simulation::GoodKind good, int change);
/* 0x4A5700 (thiscall, ret 4; vtable slot 1): the save of the priorities */
void CC_THISCALL S4R_CGoodTransportPriority_Save(game::ecosector::CGoodTransportPriority *self, msvc6::OStream *stream);
/* 0x4A57D0 (thiscall, ret 4): the reader of Save */
game::ecosector::CGoodTransportPriority *CC_THISCALL S4R_CGoodTransportPriority_Read(game::ecosector::CGoodTransportPriority *self, msvc6::IStream *stream);

#endif
