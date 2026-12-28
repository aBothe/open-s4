/* game/states/CStateEndStatistic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEENDSTATISTIC_HPP
#define S4R_CSTATEENDSTATISTIC_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* a single-player state of CStateLocalType.cpp: created by its factory (the address the state list
 * stores, hooked), keeps the size of the original and has its own vtable */
namespace game::states::menus {
class CStateEndStatistic : public CGameState {   /* statistics after a game (dialog 0xD); 4 bytes, vtable 0x5D8EC8 */
public:

    static const int *Name() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE834)); }
    static const int *Color() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE854)); }
    static const int *Team() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE874)); }
    static const int *Race() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE894)); }
    static const int *Winner() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE8B4)); }
    static const int *Column0() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE720)); }
    static const int *Column1() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE740)); }
    static const int *Column2() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE760)); }
    static const int *Column3() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE780)); }
    static const int *Column4() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE7A0)); }
    static const int *Score() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE7C0)); }
    static const int *ColorImage() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE7E0)); }
    static const int *TeamImage() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE7FC)); }
    static const int *RaceImage() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FE820)); }


    static void *&Obj65D6D0() { return GAME_VAR(void *, EXE_ADDRESS(0x0065D6D0)); }
    static int &FirstHidden() { return GAME_VAR(int, EXE_ADDRESS(0x007936AC)); } /* subtracted from the player count: the rows shown */
    static uint8_t &StrengthPage() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A161B2)); } /* set by the 0xA18 / 0xA19 buttons */
    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B4580)); }
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B4584)); }
    static int &DetailsOpen() { return GAME_VAR(int, EXE_ADDRESS(0x007B458C)); }
    /* the details dialog 0x15 (CStateEndStatistic_Details.cpp): the scroll position of its rows, the index of the first row shown
       (0xA0BB88, right after the 100 entries of StatDetailEntry; the dialog procedure 0x538AF0 stores it) and the ten control ids
       of the first and the second text of a row (0x5FDBB4 and 0x5FDBDC) */
    static int &DetailScroll() { return GAME_VAR(int, EXE_ADDRESS(0x00A0BB88)); }
    /* the row count of the last InitDetails (0xA0BB8C, right after the scroll position) */
    static int &DetailRowCount() { return GAME_VAR(int, EXE_ADDRESS(0x00A0BB8C)); }
    static const int *DetailControlsA() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FDBB4)); }
    static const int *DetailControlsB() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FDBDC)); }
    static void *&Obj653FA8() { return GAME_VAR(void *, EXE_ADDRESS(0x00653FA8)); }

    explicit CStateEndStatistic(int param);        /* 0x4c3f30 */
    ~CStateEndStatistic() override;                /* 0x4c4050 (deleting: 0x4c4030) */
    bool Run() override;                           /* 0x4c4370 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4c40a0 */
    void Open();                                   /* 0x4c43e0 */
    bool CreateGui(void *guiSet);                  /* 0x4c4680 */
    static CGameState *CC_CDECL Create(int param); /* 0x4c3ed0 */
    static void CC_CDECL InitStatistic();          /* 0x5413e0: the dialog's header and player rows (_Statistic.cpp) */
    static void CC_CDECL UpdateStatistic();        /* 0x540cf0: the value columns of the page (_Statistic.cpp) */
    static void CC_CDECL SetDetailHeaders();       /* 0x535bf0: the three header texts of dialog 0x15 (_Details.cpp) */
    static void CC_CDECL SetDetailRows();          /* 0x535b00: the ten rows of dialog 0x15 (font and two texts; _Details.cpp) */
    static bool CC_CDECL DetailsDialogProc(int event, int ctrl, int param); /* 0x538af0: the message procedure of dialog 0x15 (CStateEndStatistic_DetailsDialogProc.cpp) */
    static void CC_CDECL InitDetails(int player);  /* 0x535c60: the rows of the details of one player (_InitDetails.cpp) */
};
}
::game::states::menus::CStateEndStatistic *CC_THISCALL S4R_CStateEndStatistic_ctor(::game::states::menus::CStateEndStatistic *self, int param);
::game::states::menus::CStateEndStatistic *CC_THISCALL S4R_CStateEndStatistic_DeletingDtor(::game::states::menus::CStateEndStatistic *self, int flags);
void CC_THISCALL S4R_CStateEndStatistic_dtor(::game::states::menus::CStateEndStatistic *self);
bool CC_THISCALL S4R_CStateEndStatistic_Run(::game::states::menus::CStateEndStatistic *self);
bool CC_THISCALL S4R_CStateEndStatistic_HandleEvent(::game::states::menus::CStateEndStatistic *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateEndStatistic_Open(::game::states::menus::CStateEndStatistic *self);
bool CC_THISCALL S4R_CStateEndStatistic_CreateGui(::game::states::menus::CStateEndStatistic *self, void *guiSet);

#endif
