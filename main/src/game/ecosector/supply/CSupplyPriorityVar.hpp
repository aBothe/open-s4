/* game/ecosector/supply/CSupplyPriorityVar.hpp - CSupplyPriorityVar (name is a guess): a configuration variable of the section
   BUILDINGSUPPLYPRIORITY, constructed by 0x48B3C0 (vtable 0x5D68E0): six ints after the CConfigVar base.
   The static initializers (0x48B720 to 0x48C2F0, cdecl, no arguments) construct one global each of these variables. */
#ifndef S4R_CSUPPLYPRIORITYVAR_HPP
#define S4R_CSUPPLYPRIORITYVAR_HPP

#include "engine/ExeImage.hpp"
#include "config/CConfigVar.hpp"
#include "game/RaceKind.hpp"

#define VTBL_CSupplyPriorityVar ((const void *)EXE_ADDRESS(0x005D68E0))

namespace game::ecosector::supply {

struct CSupplyPriorityVar : config::CConfigVar {
    /* 0x48B3C0 (thiscall, eight stack arguments; ret 0x20): the base part with the section and the key (2 and 6 as the
       flags of the base), the vtable 0x5D68E0, then the six ints in the order of the original: shared, then the five tribes */
    CSupplyPriorityVar(const char *section, const char *key, int shared, int byTribe0, int byTribe1, int byTribe2, int byTribe3,
        int byTribe4);

    int m_shared;       /* +0x08: what InitCommon reads, the same for every tribe */
    int m_byTribe[5];   /* +0x0C: indexed by RaceKind; the DarkTribe slot (+0x18) is never read */

    int For(game::RaceKind tribe) const { return m_byTribe[static_cast<int>(tribe)]; }

    /* 0x48B720 .. 0x48C2F0 (cdecl, no arguments; plain ret; eax is the object): the static initializer of one variable. Each
       constructs the global at its address with its key and returns it. The keys are the original strings at 0x64EF14 .. 0x64F040;
       the section is the one at 0x64EDE0. */
    static CSupplyPriorityVar *InitLogCharcoalmaker();   /* 0x48B870 */
    static CSupplyPriorityVar *InitLogSawmill();          /* 0x48B8E0 */
    static CSupplyPriorityVar *InitGrainAnimalranch();    /* 0x48B950 */
    static CSupplyPriorityVar *InitGrainDonkeyfarm();     /* 0x48B9C0 */
    static CSupplyPriorityVar *InitGrainMill();           /* 0x48BA30 */
    static CSupplyPriorityVar *InitWaterBakery();         /* 0x48BAA0 */
    static CSupplyPriorityVar *InitWaterAnimalfarm();     /* 0x48BB10 */
    static CSupplyPriorityVar *InitWaterDonkeyfarm();     /* 0x48BB80 */
    static CSupplyPriorityVar *InitWaterMeadmakerhut();   /* 0x48BBF0 */
    static CSupplyPriorityVar *InitWaterTequilamakehut(); /* 0x48BC60 */
    static CSupplyPriorityVar *InitBreadCoalmine();       /* 0x48BCD0 */
    static CSupplyPriorityVar *InitBreadGoldmine();       /* 0x48BD40 */
    static CSupplyPriorityVar *InitBreadIronmine();       /* 0x48BDB0 */
    static CSupplyPriorityVar *InitBreadSulfurmine();     /* 0x48BE20 */
    static CSupplyPriorityVar *InitBreadStonemine();      /* 0x48BE90 */
    static CSupplyPriorityVar *InitMeatCoalmine();        /* 0x48BF00 */
    static CSupplyPriorityVar *InitMeatGoldmine();        /* 0x48BF70 */
    static CSupplyPriorityVar *InitMeatIronmine();        /* 0x48BFE0 */
    /* 0x48B720 .. 0x48C2F0 (cdecl, no arguments; plain ret): the same initializers, for the variables of the ironbar, log, meat and fish buildings */
    static CSupplyPriorityVar *InitIronbarShipyard();     /* 0x48B720 */
    static CSupplyPriorityVar *InitIronbarVehiclehall();  /* 0x48B790 */
    static CSupplyPriorityVar *InitLogAmmomakerhut();     /* 0x48B800 */
    static CSupplyPriorityVar *InitMeatSulfurmine();      /* 0x48C050 */
    static CSupplyPriorityVar *InitMeatStonemine();       /* 0x48C0C0 */
    static CSupplyPriorityVar *InitFishCoalmine();        /* 0x48C130 */
    static CSupplyPriorityVar *InitFishGoldmine();        /* 0x48C1A0 */
    static CSupplyPriorityVar *InitFishIronmine();        /* 0x48C210 */
    static CSupplyPriorityVar *InitFishSulfurmine();      /* 0x48C280 */
    static CSupplyPriorityVar *InitFishStonemine();       /* 0x48C2F0 */
    /* 0x48B390 .. 0x48B560 (cdecl, no arguments; plain ret; eax is the object): the initializers of the four coal variables of
       the smiths and the melts; all six ints 0 (the same shape as the ones above) */
    static CSupplyPriorityVar *InitCoalWeaponsmith();     /* 0x48B390 */
    static CSupplyPriorityVar *InitCoalToolsmith();       /* 0x48B480 */
    static CSupplyPriorityVar *InitCoalIronmelt();        /* 0x48B4F0 */
    static CSupplyPriorityVar *InitCoalGoldmelt();        /* 0x48B560 */
    /* 0x48B5D0, 0x48B640, 0x48B6B0 (cdecl, no arguments; plain ret; eax is the object): the same shape, all six ints 0 */
    static CSupplyPriorityVar *InitCoalAmmomakerhut();    /* 0x48B5D0 */
    static CSupplyPriorityVar *InitIronbarWeaponsmith();  /* 0x48B640 */
    static CSupplyPriorityVar *InitIronbarToolsmith();    /* 0x48B6B0 */

    /* 0x48BEF0 .. 0x48C2E0 (cdecl, no arguments; plain ret; eax is the atexit result): the static initializer wrappers of the
       meat and fish variables. Each calls its Init (the wrapper + 0x10) and registers the destructor (the wrapper + 0x50) with
       atexit (0x5B0204); the wrapper's own address is the one of the original. The coal, ironbar and log wrappers of
       0x48B470 .. 0x48B940 have the same shape and are registered the same way. */
    static int RegisterAtExit(CSupplyPriorityVar *(*init)(), uint32_t destructor);
    static int RegisterCoalToolsmith();      /* 0x48B470 */
    static int RegisterCoalIronmelt();       /* 0x48B4E0 */
    static int RegisterCoalGoldmelt();       /* 0x48B550 */
    static int RegisterIronbarShipyard();    /* 0x48B710 */
    static int RegisterIronbarVehiclehall(); /* 0x48B780 */
    static int RegisterLogAmmomakerhut();    /* 0x48B7F0 */
    static int RegisterLogCharcoalmaker();   /* 0x48B860 */
    static int RegisterLogSawmill();         /* 0x48B8D0 */
    static int RegisterGrainAnimalranch();   /* 0x48B940 */
    /* 0x48B5C0 .. 0x48BDA0 (cdecl, no arguments; plain ret; eax is the atexit result): the same wrappers (guess: the
       smiths, the grain, water and bread variables); each wrapper + 0x10 is its Init and the destructor is the wrapper + 0x50 */
    static int RegisterCoalAmmomakerhut();     /* 0x48B5C0 */
    static int RegisterIronbarWeaponsmith();   /* 0x48B630 */
    static int RegisterIronbarToolsmith();     /* 0x48B6A0 */
    static int RegisterGrainDonkeyfarm();      /* 0x48B9B0 */
    static int RegisterGrainMill();            /* 0x48BA20 */
    static int RegisterWaterBakery();          /* 0x48BA90 */
    static int RegisterWaterAnimalfarm();      /* 0x48BB00 */
    static int RegisterWaterDonkeyfarm();      /* 0x48BB70 */
    static int RegisterWaterMeadmakerhut();    /* 0x48BBE0 */
    static int RegisterWaterTequilamakehut();  /* 0x48BC50 */
    static int RegisterBreadCoalmine();        /* 0x48BCC0 */
    static int RegisterBreadGoldmine();        /* 0x48BD30 */
    static int RegisterBreadIronmine();        /* 0x48BDA0 */
    static int RegisterMeatCoalmine();    /* 0x48BEF0 */
    static int RegisterMeatGoldmine();    /* 0x48BF60 */
    static int RegisterMeatIronmine();    /* 0x48BFD0 */
    static int RegisterMeatSulfurmine();  /* 0x48C040 */
    static int RegisterMeatStonemine();   /* 0x48C0B0 */
    static int RegisterFishCoalmine();    /* 0x48C120 */
    static int RegisterFishGoldmine();    /* 0x48C190 */
    static int RegisterFishIronmine();    /* 0x48C200 */
    static int RegisterFishSulfurmine();  /* 0x48C270 */
    static int RegisterFishStonemine();   /* 0x48C2E0 */
    static int RegisterBreadSulfurmine(); /* 0x48BE10 (the wrapper; Init at 0x48BE20, destructor 0x48BE60) */
    static int RegisterBreadStonemine();  /* 0x48BE80 (the wrapper; Init at 0x48BE90, destructor 0x48BED0) */

private:
    /* constructs the variable in the global at address; the shared int and the five tribe ints as the constructor takes them */
    static CSupplyPriorityVar *Place(uint32_t address, const char *key, int shared, int byTribe0, int byTribe1, int byTribe2,
        int byTribe3, int byTribe4);
};

static_assert(sizeof(CSupplyPriorityVar) == 0x20, "CSupplyPriorityVar is 0x20 bytes");

}

/* hook entries of the static initializers (cdecl, no arguments; the object is returned in eax, as the original leaves it there) */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitLogCharcoalmaker();    /* 0x48B870 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitLogSawmill();          /* 0x48B8E0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitGrainAnimalranch();    /* 0x48B950 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitGrainDonkeyfarm();     /* 0x48B9C0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitGrainMill();           /* 0x48BA30 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterBakery();         /* 0x48BAA0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterAnimalfarm();     /* 0x48BB10 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterDonkeyfarm();     /* 0x48BB80 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterMeadmakerhut();   /* 0x48BBF0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitWaterTequilamakehut(); /* 0x48BC60 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadCoalmine();       /* 0x48BCD0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadGoldmine();       /* 0x48BD40 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadIronmine();       /* 0x48BDB0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadSulfurmine();     /* 0x48BE20 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitBreadStonemine();      /* 0x48BE90 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatCoalmine();        /* 0x48BF00 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatGoldmine();        /* 0x48BF70 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatIronmine();        /* 0x48BFE0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitIronbarShipyard();     /* 0x48B720 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitIronbarVehiclehall();  /* 0x48B790 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitLogAmmomakerhut();     /* 0x48B800 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatSulfurmine();      /* 0x48C050 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitMeatStonemine();       /* 0x48C0C0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishCoalmine();        /* 0x48C130 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishGoldmine();        /* 0x48C1A0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishIronmine();        /* 0x48C210 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishSulfurmine();      /* 0x48C280 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitFishStonemine();       /* 0x48C2F0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalWeaponsmith();     /* 0x48B390 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalToolsmith();       /* 0x48B480 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalIronmelt();        /* 0x48B4F0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalGoldmelt();        /* 0x48B560 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitCoalAmmomakerhut();    /* 0x48B5D0 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitIronbarWeaponsmith();  /* 0x48B640 */
game::ecosector::supply::CSupplyPriorityVar *CC_CDECL S4R_CSupplyPriorityVar_InitIronbarToolsmith();    /* 0x48B6B0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterCoalToolsmith();      /* 0x48B470 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterCoalIronmelt();       /* 0x48B4E0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterCoalGoldmelt();       /* 0x48B550 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterIronbarShipyard();    /* 0x48B710 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterIronbarVehiclehall(); /* 0x48B780 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterLogAmmomakerhut();    /* 0x48B7F0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterLogCharcoalmaker();   /* 0x48B860 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterLogSawmill();         /* 0x48B8D0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterGrainAnimalranch();   /* 0x48B940 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterCoalAmmomakerhut();     /* 0x48B5C0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterIronbarWeaponsmith();   /* 0x48B630 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterIronbarToolsmith();     /* 0x48B6A0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterGrainDonkeyfarm();      /* 0x48B9B0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterGrainMill();            /* 0x48BA20 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterBakery();          /* 0x48BA90 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterAnimalfarm();      /* 0x48BB00 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterDonkeyfarm();      /* 0x48BB70 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterMeadmakerhut();    /* 0x48BBE0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterWaterTequilamakehut();  /* 0x48BC50 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadCoalmine();        /* 0x48BCC0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadGoldmine();        /* 0x48BD30 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadIronmine();        /* 0x48BDA0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatCoalmine();   /* 0x48BEF0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatGoldmine();   /* 0x48BF60 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatIronmine();   /* 0x48BFD0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatSulfurmine(); /* 0x48C040 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterMeatStonemine();  /* 0x48C0B0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishCoalmine();   /* 0x48C120 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishGoldmine();   /* 0x48C190 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishIronmine();   /* 0x48C200 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishSulfurmine(); /* 0x48C270 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterFishStonemine();  /* 0x48C2E0 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadSulfurmine(); /* 0x48BE10 */
int CC_CDECL S4R_CSupplyPriorityVar_RegisterBreadStonemine();  /* 0x48BE80 */
/* 0x48B3C0 (thiscall, eight stack arguments, ret 0x20; returns this): the constructor, as a hook */
game::ecosector::supply::CSupplyPriorityVar *CC_THISCALL S4R_CSupplyPriorityVar_Ctor(game::ecosector::supply::CSupplyPriorityVar *self,
    const char *section, const char *key, int shared, int byTribe0, int byTribe1, int byTribe2, int byTribe3, int byTribe4);

#endif
