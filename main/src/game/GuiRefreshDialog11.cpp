/* game/GuiRefreshDialog11.cpp - GUI refresh function of dialog 0xB (see GuiRefreshDialog11.hpp).
   The original is a loop over the ten row records with a jump table on the key. Each of the 15 keys of the table has its own pair of
   controls, passed to the row setter 0x555C10 (S4R_SetRowValueTextsDialog11) as value1, value2, ctrl1, ctrl2. The table in
   S4R_RefreshDialog11Rows is the switch written as data: one key per case, the keys are unique, so a lookup gives the same case. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/GuiRefreshDialog11.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/ForBuild.hpp"

namespace {

/* the dialog of the rows and its select control */
const int32_t kDialog11 = 0x0B;
const int32_t kSelectCtrl = 0x1CA;

/* the ten records of 16 bytes at 0x793FB4: key, value1, value2 and one unused dword (the loop of 0x555CA0 ends at 0x794058) */
const uint32_t kRowRecordBase = EXE_ADDRESS(0x00793FB4);
const uint32_t kRowRecordStride = 0x10;
const uint32_t kRowRecordCount = 10;

/* the record i of the row table: key (+0), value1 (+4) and value2 (+8) */
int32_t RowKey(uint32_t index) { return GAME_VAR(int32_t, kRowRecordBase + index * kRowRecordStride); }
int32_t RowValue1(uint32_t index) { return GAME_VAR(int32_t, kRowRecordBase + index * kRowRecordStride + 4u); }
int32_t RowValue2(uint32_t index) { return GAME_VAR(int32_t, kRowRecordBase + index * kRowRecordStride + 8u); }

} /* namespace */

/* 0x555CA0 (cdecl, no arguments; plain ret): dialog 0xB rows (see GuiRefreshDialog11.hpp). The busy flag 0xA18210 is not named in the
   other refreshes either; it is 1 while the refresh runs. Its value after the call is 0 when the GUI engine exists. */
void CC_CDECL S4R_RefreshDialog11Rows(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    ::GuiRefreshDialog11::Byte18210() = 1;
    gui->SelectControl(kDialog11, kSelectCtrl, ::GuiRefreshDialog11::Byte793FB1() == 0);
    /* the switch of 0x555CA0 as data: {key, ctrl1, ctrl2}. ctrl1 is the control of value1 ("%u"), ctrl2 the control of value2 ("+%u").
       The listing pushes ctrl2 first and ctrl1 second for each case, so the values here are the ones the setter gets as its third and
       fourth argument. Keys not in the table do nothing (jump table index 15). The controls 0xB3A..0xB3F and 0xB50..0xB53 are one less
       in 2.50.1508. */
    const int32_t kDialog11Rows[15][3] = {
        {0x05, 0x1BF, 0x1C0}, {0x06, 0x1B5, 0x1BB}, {0x07, 0x1B6, 0x1BC}, {0x08, 0x1B7, 0x1BD}, {0x09, 0x1AD, 0x1B8},
        {0x0A, 0x1C1, 0x1C2}, {0x0B, 0x1B1, 0x1BA}, {0x0C, 0x1AF, 0x1B9}, {0x23, 0x7F1, 0x7F2}, {0x24, 0x1C4, 0x1C5},
        {0x25, 0x1C6, 0x1C7},
        {0x26, engine::ForBuild(0xB50, 0xB4F), engine::ForBuild(0xB51, 0xB50)},
        {0x27, engine::ForBuild(0xB52, 0xB51), engine::ForBuild(0xB53, 0xB52)},
        {0x51, engine::ForBuild(0xB3E, 0xB3D), engine::ForBuild(0xB3F, 0xB3E)},
        {0x52, engine::ForBuild(0xB3A, 0xB39), engine::ForBuild(0xB3B, 0xB3A)},
    };
    for (uint32_t i = 0; i < kRowRecordCount; ++i) {
        const int32_t key = RowKey(i);
        for (size_t k = 0; k < sizeof(kDialog11Rows) / sizeof(kDialog11Rows[0]); ++k) {
            if (kDialog11Rows[k][0] == key) {
                S4R_SetRowValueTextsDialog11(RowValue1(i), RowValue2(i), kDialog11Rows[k][1],
                                             kDialog11Rows[k][2]);
                break;
            }
        }
    }
    ::GuiRefreshDialog11::Byte18210() = 0;
}
