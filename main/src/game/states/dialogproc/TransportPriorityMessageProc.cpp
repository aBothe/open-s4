/*
 * game/states/dialogproc/TransportPriorityMessageProc.cpp - the message procedure of dialog 0x19 (0x56CCD0; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the panel of object type 33 (a row of 33 selectable values).
 * Ported from the listing. The original's exception frame only restores fs:[0] on the way out. The CEvn_Logic records are plain
 * stack objects without destructor work, so the port has no unwind guard.
 * The state: the selection 0xA30D98 (an int), the busy flag 0xA30D9C (a byte) and the slots 0xA30DA0 (34 ints, slot k at
 * 0xA30DA0 + 4 * k; the words name their slots, see kSlotOfWord).
 *   msg 0: the selection becomes -1; when the text manager 0xA32A3C exists, the 34 slots become -1 and the busy flag is cleared.
 *   msg 1: while the busy flag is set nothing happens; else the GUI sound of bit 16 of wParam (0 or 1).
 *   msg 3: while the busy flag is set nothing happens. The low word of wParam (0x687 to 0x6AD) picks the event:
 *          a slot word copies its slot into the selection, then the GUI sound 2 follows.
 *          0x6A3 to 0x6A6, while the selection is above zero: logic 0x1BE with wParam = the selection and lParam 0, -1, 1 or 100
 *          (0x6A3, 0x6A4, 0x6A5, 0x6A6), then the GUI sound 2. 0x6A7 does nothing.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 *   msg 10: while the selection is above zero, the high word of wParam (signed) picks: above zero logic 0x1BE with wParam = the
 *          selection and lParam -1, below zero lParam 1 (then the GUI sound 2); zero does nothing.
 * All other messages return true.
 */
#include "game/InGameDialogState.hpp"
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the words of the slot events (0x687 to 0x6A2 and 0x6A8 to 0x6AD) and the slot each one copies into the selection */
constexpr unsigned WORD_FIRST = ControlWord(GuiButton::TransportPriorityGoods1);
constexpr unsigned WORD_LAST = 0x6AD;
constexpr unsigned WORD_LOGIC_FIRST = ControlWord(GuiButton::TransportPriorityTop);      /* 0x6A3 to 0x6A6: the logic 0x1BE with the selection */
constexpr unsigned WORD_LOGIC_LAST = ControlWord(GuiButton::TransportPriorityLowest);
constexpr unsigned WORD_NONE = 0x6A7;             /* does nothing */
constexpr int LOGIC_TYPE = 0x1BE;
constexpr int SLOT_COUNT = 34;                    /* the slots of the original's fill (0x22 dwords) */

struct SlotWord {
    unsigned word;
    unsigned slot;
};

/* the words 0x687 to 0x6A2 and 0x6A8 to 0x6AD with their slots (the slots are not in word order) */
const SlotWord kSlotOfWord[] = {
    {0x687, 0},  {0x688, 1},  {0x689, 2},  {0x68A, 3},  {0x68B, 4},  {0x68C, 5},  {0x68D, 6},  {0x68E, 7},  {0x68F, 8},
    {0x690, 9},  {0x691, 13}, {0x692, 14}, {0x693, 15}, {0x694, 16}, {0x695, 17}, {0x696, 10}, {0x697, 21}, {0x698, 20},
    {0x699, 19}, {0x69A, 18}, {0x69B, 25}, {0x69C, 26}, {0x69D, 27}, {0x69E, 12}, {0x69F, 11}, {0x6A0, 24}, {0x6A1, 23},
    {0x6A2, 22}, {0x6A8, 28}, {0x6A9, 29}, {0x6AA, 30}, {0x6AB, 31}, {0x6AC, 32}, {0x6AD, 33},
};

/* the state of the dialog */
int32_t &Selection() { return ::game::InGameDialogState::Instance().transportSelection; }
uint8_t &BusyFlag() { return ::game::InGameDialogState::Instance().transportBusy; }
int32_t &Slot(unsigned slot) { return ::game::InGameDialogState::Instance().transportSlots[slot]; }

/* the slot of a word (the table above); false when the word is not a slot word */
bool SlotOf(unsigned word, unsigned &slot)
{
    for (const SlotWord &entry : kSlotOfWord) {
        if (entry.word == word) {
            slot = entry.slot;
            return true;
        }
    }
    return false;
}

/* 0x56CCA0 (inlined in the message 0): the selection and, when the text manager exists, the 34 slots become -1 and the busy flag
   is cleared */
void ResetSelection()
{
    Selection() = -1;
    if (resources::CTextManager::Current() == nullptr)
        return;
    for (unsigned slot = 0; slot < static_cast<unsigned>(SLOT_COUNT); ++slot)
        Slot(slot) = -1;
    BusyFlag() = 0;
}

} // namespace

/* 0x56CCD0 (cdecl; dialog 0x19, the panel of object type 33). See the header comment above for the messages. */
bool CC_CDECL S4R_TransportPriority_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ResetSelection();
        return true;
    case MSG_SOUND:
        if (BusyFlag() != 0)
            return true;
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case MSG_EVENT: {
        if (BusyFlag() != 0)
            return true;
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word < WORD_FIRST || word > WORD_LAST)
            return true;
        if (word >= WORD_LOGIC_FIRST && word <= WORD_LOGIC_LAST) {
            if (Selection() <= 0)
                return true;
            const unsigned selection = static_cast<unsigned>(Selection());
            static const int kLParam[] = {0, -1, 1, 100};
            SendLogicThenSound(LOGIC_TYPE, selection, static_cast<unsigned>(kLParam[word - WORD_LOGIC_FIRST]));
            return true;
        }
        if (word == WORD_NONE)
            return true;
        unsigned slot = 0;
        if (SlotOf(word, slot)) {
            Selection() = Slot(slot);
            S4R_GuiSound(SOUND_CLICK);
        }
        return true;
    }
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        return true;
    case 10: {
        /* the message 10 of this dialog (not a GuiEngine number): the selection with the signed high word of wParam */
        if (Selection() <= 0)
            return true;
        const int16_t direction = static_cast<int16_t>(static_cast<uint32_t>(wParam) >> 16);
        const unsigned selection = static_cast<unsigned>(Selection());
        if (direction > 0)
            SendLogicThenSound(LOGIC_TYPE, selection, static_cast<unsigned>(-1));
        else if (direction < 0)
            SendLogicThenSound(LOGIC_TYPE, selection, 1);
        return true;
    }
    default:
        return true;
    }
}
