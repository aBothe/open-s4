/* game/states/CStateEndStatistic.hpp - part of the rebuilt S4_Main.exe */
#pragma once

#include "CClipboard.hpp"
#include "CRandomMaps.hpp"
#include "game/CEndStatistic.hpp"
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* a single-player state of CStateLocalType.cpp: created by its factory (the address the state list
 * stores, hooked), keeps the size of the original and has its own vtable */
namespace game::states::menus {
class CStateEndStatistic final : public CGameState {   /* statistics after a game (dialog 0xD); 4 bytes, vtable 0x5D8EC8 */
public:

    static const int *Name() {
        static constexpr int values[8] = { 0xA08, 0xA09, 0xA0A, 0xA0B, 0xA0C, 0xA0D, 0xA0E, 0xA0F };
        return values;
    }
    static const int *Color() {
        static constexpr int values[8] = { 0xA10, 0xA11, 0xA12, 0xA13, 0xA14, 0xA15, 0xA16, 0xA17 };
        return values;
    }
    static const int *Team() {
        static constexpr int values[8] = { 0xA22, 0xA23, 0xA24, 0xA25, 0xA26, 0xA27, 0xA28, 0xA29 };
        return values;
    }
    static const int *Race() {
        static constexpr int values[8] = { 0xA1A, 0xA1B, 0xA1C, 0xA1D, 0xA1E, 0xA1F, 0xA20, 0xA21 };
        return values;
    }
    static const int *Winner() {
        static constexpr int values[8] = { 0xA2A, 0xA2B, 0xA2C, 0xA2D, 0xA2E, 0xA2F, 0xA30, 0xA31 };
        return values;
    }
    static const int *Column0() {
        static constexpr int values[8] = { 0xA32, 0xA33, 0xA34, 0xA35, 0xA36, 0xA37, 0xA38, 0xA39 };
        return values;
    }
    static const int *Column1() {
        static constexpr int values[8] = { 0xA3A, 0xA3B, 0xA3C, 0xA3D, 0xA3E, 0xA3F, 0xA40, 0xA41 };
        return values;
    }
    static const int *Column2() {
        static constexpr int values[8] = { 0xA42, 0xA43, 0xA44, 0xA45, 0xA46, 0xA47, 0xA48, 0xA49 };
        return values;
    }
    static const int *Column3() {
        static constexpr int values[8] = { 0xA4A, 0xA4B, 0xA4C, 0xA4D, 0xA4E, 0xA4F, 0xA50, 0xA51 };
        return values;
    }
    static const int *Column4() {
        static constexpr int values[8] = { 0xA52, 0xA53, 0xA54, 0xA55, 0xA56, 0xA57, 0xA58, 0xA59 };
        return values;
    }
    static const int *Score() {
        static constexpr int values[8] = { 0xA5A, 0xA5B, 0xA5C, 0xA5D, 0xA5E, 0xA5F, 0xA60, 0xA61 };
        return values;
    }
    /* 0x5FE7E0: the image ids of the colour, team and race values, one block (the team images start at word 7, the race
       images at word 16) */
    static constexpr int kValueImages[21] = {
        0, 2, 4, 6, 8, 10, 12, 14,
        115, 116, 117, 118, 119, 120, 121, 122,
        33, 34, 32, 35, 38,
    };
    static const int *ColorImage() { return kValueImages; }
    static const int *TeamImage() { return kValueImages + 7; }
    static const int *RaceImage() { return kValueImages + 16; }


    static void *Obj65D6D0() { return CRandomMaps::Instance(); } /* the pointer at 0x65D6D0: the CRandomMaps object */
    static int &FirstHidden() { return ::game::CEndStatistic::Instance().tail; } /* subtracted from the player count: the rows shown */
    static uint8_t &StrengthPage() { static uint8_t page; return page; } /* set by the 0xA18 / 0xA19 buttons */
    static uint8_t &RenderInit() { static uint8_t value{}; return value; } /* 0x7B4580 */
    static DWORD &LastRender() { static DWORD value{}; return value; } /* 0x7B4584 */
    static int &DetailsOpen() { static int value{}; return value; } /* 0x7B458C */
    /* the details dialog 0x15 (CStateEndStatistic_Details.cpp): the scroll position of its rows, the index of the first row shown
       (0xA0BB88, right after the 100 entries of StatDetailEntry; the dialog procedure 0x538AF0 stores it) and the ten control ids
       of the first and the second text of a row (0x5FDBB4 and 0x5FDBDC) */
    static int &DetailScroll() { static int value; return value; }
    /* the row count of the last InitDetails (0xA0BB8C, right after the scroll position) */
    static int &DetailRowCount() { static int value; return value; }
    static const int *DetailControlsA() {
        static constexpr int values[10] = { 0x843, 0x844, 0x845, 0x846, 0x847, 0x848, 0x849, 0x84A, 0x84B, 0x84C };
        return values;
    }
    static const int *DetailControlsB() {
        static constexpr int values[10] = { 0x84D, 0x84E, 0x84F, 0x850, 0x851, 0x852, 0x853, 0x854, 0x855, 0x856 };
        return values;
    }
    static void *Obj653FA8() { return ::CClipboard::Instance(); } /* the pointer at 0x653FA8 in the original */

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

bool  CC_CDECL    S4R_EndStatisticDialogProc(int event, int ctrl, int param);                 /* 0x541980 */
