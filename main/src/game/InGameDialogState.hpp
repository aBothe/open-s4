/* game/InGameDialogState.hpp - InGameDialogState (name is a guess): the variables of the in-game dialogs, in the exe 0xA17A94 to
   0xA18276 and 0xA30C90 to 0xA30E38, all zero at the start. A variable of the rebuild now (engine/MovedGlobals.cpp). */
#ifndef S4R_INGAMEDIALOGSTATE_HPP
#define S4R_INGAMEDIALOGSTATE_HPP

#include "game/InGameDialogState.hpp"
#include <stdint.h>

#include "game/DialogCategoryButton.hpp"
#include "game/DialogGoodsRow.hpp"

namespace game {

namespace simulation {
class ObjectBase;
}

struct InGameDialogState {
    static InGameDialogState &Instance() { return s_instance; }

    int32_t dialog30Mode;
    int32_t dialog32Mode;
    uint8_t selectionBusy;
    int32_t selectionControls[43];
    int32_t dialog2FMode;
    int32_t vehicleBarSlots[3];
    int32_t vehicleBarState;
    uint8_t vehicleBarMode;

    /* dialog 0x35 (row 0 is not used) */
    DialogGoodsRow       dialog35Rows[43];
    DialogCategoryButton dialog35Categories[4];
    int32_t              dialog35SelectedRow;
    int32_t              dialog35Category;

    /* dialog 0x36 */
    DialogCategoryButton dialog36Categories[4];
    DialogGoodsRow       dialog36Rows[43];
    uint8_t              dialog36Busy;
    int32_t              dialog36Category;

    int32_t  selectionWord;
    uint8_t  dialog2EBusy;
    int32_t  dialog2ESliderValues[4];
    uint8_t  goodsBusy;
    int32_t  goodsControlOfKey[43];
    uint8_t  dialog9Busy;
    uint8_t  dialog11Busy;
    uint8_t  dialog10Busy;
    uint8_t  dialog13Busy;
    uint8_t  dialog12Busy;
    uint8_t  dialog3ABusy;
    uint8_t  dialog3AOpening;
    uint8_t  waitCountdownActive;
    int32_t  waitCountdownStart;
    int32_t  dialog20State;
    int32_t  dialog1ASliderValues[5];
    int32_t  dialogScroll;
    uint16_t followId;
    int32_t  followTag;
    simulation::ObjectBase *hoveredCameraItem;
    int32_t  viewCellX;
    int32_t  viewCellY;
    uint8_t  barBlinkFlag;

    /* from 0xA30C90 */
    uint32_t menuButtonFlags;
    uint8_t  dialog0Blocked;
    uint8_t  optionsBusy;
    uint8_t  dialog24Busy;
    uint8_t  messageLevelBusy;
    uint8_t  soundBusy;
    int32_t  dialog1DValue;
    uint32_t dialog1ESelection;
    uint8_t  dialog1FBusy;
    int32_t  transportSelection;
    uint8_t  transportBusy;
    int32_t  transportSlots[42]; /* the dialog 0x19 refresh can write 42; its reset fills 34 */
    uint8_t  tooltipShake;
    uint8_t  extrasEconomyGame;

private:
    static InGameDialogState s_instance;
};

inline InGameDialogState InGameDialogState::s_instance{};

} // namespace game

#endif
