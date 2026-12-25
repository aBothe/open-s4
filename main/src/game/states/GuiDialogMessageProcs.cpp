/*
 * game/states/GuiDialogMessageProcs.cpp - the message procedures of three GUI dialogs, ported from the original's
 * dialog procedures (all cdecl: msg, wParam, lParam; each returns false without the event engine and true otherwise):
 *   0x55D200  dialog 0x20 (panel 31): the state 0xA18234, the texts of the controls 0x2F3 and 0x2FD, the events 0x2F3-0x2FD
 *   0x55F340  dialog 0x02 (camera window): the view cell of the local player's CPlayerInfo record (0x7D19B8 + 0x30 p),
 *             0xA1826C/0xA18270, the camera triangle size 0x66177C, the followed object (CObjectList), the events 0x282-0x285
 *   0x52F2A0  dialog 0x28 (panel 20): the texts (the routines 0x52F270 and 0x52F130), the events 0x6E1-0x6E5
 * The original's exception frames only restore fs:[0] on the way out. The CEvn objects are stack records with trivial
 * destructors, so nothing needs unwinding and the ports have no unwind guard.
 * The messages of each procedure: 0 the texts, 1 the GUI sound (bit 16), 3 the events, 8 the tooltip (the text of lParam,
 * the empty text for -1), 9 the extended tooltip, 7 and 11 only in the camera procedure. All other messages return true.
 * Argument reads (checked against the listings): 0x55D200 and 0x55F340 take the sound bit and the event word from wParam,
 * the tooltip from lParam. 0x52F2A0 takes the sound bit from lParam, the event word and the bit of the 0x6E1 event
 * from wParam, the tooltip from lParam.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CCameraFollow.hpp"
#include "game/CPlayerManager.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiRefreshCameraWindow.hpp"
#include "game/GuiRefreshDialog20.hpp"
#include "game/GuiRefreshUnits.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/states/GuiDialogMessageProcs.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the message numbers shared by the dialogs */
constexpr int MSG_TEXTS = 0;
constexpr int MSG_SOUND = 1;
constexpr int MSG_EVENT = 3;
constexpr int MSG_TOOLTIP = 8;
constexpr int MSG_TOOLTIP_EXT = 9;
constexpr int MSG_HOVER_CAMERA = 7;                /* the camera procedure only */
constexpr int MSG_CLOSE_CAMERA = 11;               /* the camera procedure only */

constexpr unsigned WORD_MASK = 0xFFFF;             /* the control id (low word of wParam) */
constexpr unsigned SOUND_FLAG = 0x10000;           /* bit 16 of a word: the sound 1 (not 0) */
constexpr int SOUND_CLICK = 2;                     /* the sound after the events of the dialogs */
constexpr int CONTROL_NONE = -1;                   /* lParam -1: the empty tooltip */

/* the event types */
constexpr unsigned EVENT_VIEW = 0x13;              /* the plain event of the camera view cell and of a hovered object */
constexpr unsigned EVENT_STATE_20 = 0x1BA;         /* dialog 0x20: the state event */
constexpr unsigned EVENT_PLAIN_28 = 0x260;         /* dialog 0x28: the plain event after the logic event 0x1CC */

/* dialog 0x20 */
constexpr int DIALOG_20 = 0x20;
constexpr int CTRL_20_FIRST = 0x2F3;
constexpr int CTRL_20_SELECT = 0x2FD;
constexpr uintptr_t STATE_20_ADDR = 0x00A18234;    /* the dialog's state word (set by the events, read by the state event) */

/* dialog 0x02 (camera): the triangle size and the hovered object (0 none) */
constexpr uintptr_t CAMERA_TRIANGLE_ADDR = 0x0066177C;
constexpr uintptr_t CAMERA_ITEM_ADDR = 0x00A18268;
constexpr int CAMERA_ENABLE_X = 0x10;
constexpr int CAMERA_ENABLE_Y = 0x332;
constexpr int CAMERA_ENABLE_W = 0xAE;
constexpr int CAMERA_ENABLE_H = 0xBE;
constexpr int CAMERA_TRIANGLE_SHIFT = 16;

/* the GUI sound of a word: 1 when bit 16 is set, else 0 */
int SoundOfWord(unsigned word)
{
    return (word & SOUND_FLAG) ? 1 : 0;
}

/* a CEvn_Logic of the type with the words (player 0), sent to the event engine */
void SendLogic(unsigned type, unsigned wParam, unsigned lParam)
{
    engine::CEvn_Logic ev(type, wParam, 0);
    ev.lParam = lParam;
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* a plain CEvn_Event of the type with the words, sent to the event engine */
void SendPlain(unsigned type, unsigned wParam, unsigned lParam)
{
    engine::CEvn_Event ev(type, wParam, lParam);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the tooltip of a control: the text of lParam, the empty text for -1 */
void SetTooltipOf(int lParam, bool extended)
{
    const char *text = (lParam == CONTROL_NONE)
        ? engine::IGuiEngine::EmptyText()
        : resources::CTextManager::Current()->GetText(lParam);
    if (extended)
        engine::IGuiEngine::Current()->SetTooltipExt(text);
    else
        engine::IGuiEngine::Current()->SetTooltip(text);
}

/* the state word of dialog 0x20 (0xA18234) */
int &StateOf20()
{
    return GAME_VAR(int, STATE_20_ADDR);
}

/* the camera's triangle size (0x66177C); the engine gets it shifted left 16 */
int &CameraTriangle()
{
    return GAME_VAR(int, CAMERA_TRIANGLE_ADDR);
}

/* the object last hovered by the camera procedure (0xA18268), null for none */
game::simulation::ObjectBase *&CameraItem()
{
    return GAME_VAR(game::simulation::ObjectBase *, CAMERA_ITEM_ADDR);
}

/* the camera window tail of the procedure: EnableCameraWindow with the fixed rectangle, then the triangle size on the engine */
void CameraWindowTail()
{
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    gfx->EnableCameraWindow(true, CAMERA_ENABLE_X, CAMERA_ENABLE_Y, CAMERA_ENABLE_W, CAMERA_ENABLE_H);
    gfx->SetCameraTriangleSize(CameraTriangle() << CAMERA_TRIANGLE_SHIFT);
}

/* the event 0x13 of the camera's view cell: wParam the cell y, lParam the cell x (no object) */
void SendViewCellEvent()
{
    SendPlain(EVENT_VIEW, static_cast<unsigned>(game::CCameraFollow::ViewCellY()),
              static_cast<unsigned>(game::CCameraFollow::ViewCellX()));
}

/* the event 0x13 of an object: wParam is the signed y of its position, lParam the unsigned x (the position's two words) */
void SendObjectEvent(game::simulation::ObjectBase *object)
{
    const auto &pos = object->pos;
    SendPlain(EVENT_VIEW, static_cast<unsigned>(static_cast<int>(pos.Y())), static_cast<unsigned>(pos.x));
}

/* the followed object: the entry of the object list for the followed id (0 when none) */
game::simulation::ObjectBase *FollowedObject()
{
    return game::simulation::CObjectList::Instance()[static_cast<unsigned>(game::CCameraFollow::FollowId())];
}

/* the hover of the camera procedure (message 7 with the word 0x282): the followed object and the object last hovered */
void CameraHover()
{
    game::simulation::ObjectBase *object = FollowedObject();
    const int serial = object ? object->serial : 0;
    if (serial == game::CCameraFollow::FollowTag()) {
        CameraItem() = object;
        if (object == nullptr || object->serial == 0) {
            CameraItem() = nullptr;
            SendViewCellEvent();
            return;
        }
        SendObjectEvent(object);
        return;
    }
    game::simulation::ObjectBase *previous = CameraItem();
    if (previous == nullptr)
        SendViewCellEvent();
    else
        SendObjectEvent(previous);
}

} // namespace

/* 0x55D200 (cdecl; dialog 0x20). Message 0: the state is cleared, the control 0x2F3 is hidden and 0x2FD selected, then
   the routine 0x55CE70 (S4R_RefreshDialog20Values) runs. Message 1: the sound from bit 16 of wParam. Message 3 (the word of
   wParam): 0x2F3 sends the state event 0x1BA with wParam = the state and lParam -1, 0x2F4 with lParam 5, 0x2F5 with -5,
   0x2F6 with 1, 0x2F7 with -1; those five play the click sound 2. 0x2F8 sets the state 3, 0x2F9 sets 2, 0x2FD sets 1. */
bool CC_CDECL S4R_Dialog20_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        StateOf20() = 0;
        engine::IGuiEngine::Current()->SetControlVisibility(DIALOG_20, CTRL_20_FIRST, false);
        engine::IGuiEngine::Current()->SelectControl(DIALOG_20, CTRL_20_SELECT, true);
        S4R_RefreshDialog20Values();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(SoundOfWord((unsigned)wParam));
        return true;
    case MSG_EVENT: {
        unsigned word = (unsigned)wParam & WORD_MASK;
        switch (word) {
        case 0x2F3:
            SendLogic(EVENT_STATE_20, (unsigned)StateOf20(), 0xFFFFFFFFu);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case 0x2F4:
            SendLogic(EVENT_STATE_20, (unsigned)StateOf20(), 5u);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case 0x2F5:
            SendLogic(EVENT_STATE_20, (unsigned)StateOf20(), static_cast<unsigned>(-5));
            S4R_GuiSound(SOUND_CLICK);
            break;
        case 0x2F6:
            SendLogic(EVENT_STATE_20, (unsigned)StateOf20(), 1u);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case 0x2F7:
            SendLogic(EVENT_STATE_20, (unsigned)StateOf20(), 0xFFFFFFFFu);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case 0x2F8:
            StateOf20() = 3;
            break;
        case 0x2F9:
            StateOf20() = 2;
            break;
        case 0x2FD:
            StateOf20() = 1;
            break;
        default:
            break;
        }
        return true;
    }
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}

/* 0x55F340 (cdecl; dialog 0x02, the camera window). Message 0: the view cell of the local player's CPlayerInfo record
   (field08 is x, field0C is y; 0x7D19B8 + 0x30 * player) goes to 0xA1826C/0xA18270, then the routine 0x55F2E0
   (S4R_SetupCameraWindow) runs. Message 1: the sound from bit 16 of wParam. Message 3 (the word of wParam): 0x282 sends the
   logic event 0x1E7 (no sound); 0x283, 0x284, 0x285 set the camera triangle size to 10, 24, 48 and set it on the engine
   (shifted left 16). Message 7 with the word 0x282 runs the hover (CameraHover). Message 7 and message 11 end in the camera
   window tail (EnableCameraWindow and the triangle size). */
bool CC_CDECL S4R_Dialog02_CameraMessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS: {
        const game::info::CPlayerInfo &record = game::info::CPlayerInfo::Record(game::CPlayerManager::LocalPlayer());
        game::CCameraFollow::ViewCellX() = static_cast<int>(record.field08);
        game::CCameraFollow::ViewCellY() = static_cast<int>(record.field0C);
        S4R_SetupCameraWindow();
        return true;
    }
    case MSG_SOUND:
        S4R_GuiSound(SoundOfWord((unsigned)wParam));
        return true;
    case MSG_EVENT: {
        unsigned word = (unsigned)wParam & WORD_MASK;
        switch (word) {
        case 0x282:
            SendLogic(0x1E7, 0, 0);
            break;
        case 0x283:
            CameraTriangle() = 0xA;
            engine::IGfxEngine::Current()->SetCameraTriangleSize(0xA << CAMERA_TRIANGLE_SHIFT);
            break;
        case 0x284:
            CameraTriangle() = 0x18;
            engine::IGfxEngine::Current()->SetCameraTriangleSize(0x18 << CAMERA_TRIANGLE_SHIFT);
            break;
        case 0x285:
            CameraTriangle() = 0x30;
            engine::IGfxEngine::Current()->SetCameraTriangleSize(0x30 << CAMERA_TRIANGLE_SHIFT);
            break;
        default:
            break;
        }
        return true;
    }
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        return true;
    case MSG_HOVER_CAMERA:
        if (((unsigned)wParam & WORD_MASK) == 0x282)
            CameraHover();
        CameraWindowTail();
        return true;
    case MSG_CLOSE_CAMERA:
        CameraWindowTail();
        return true;
    default:
        return true;
    }
}

/* 0x52F2A0 (cdecl; dialog 0x28). Message 0: the routines 0x52F270 (S4R_RefreshDialog28Text) and 0x52F130
   (S4R_RefreshDialog28Rows). Message 1: the sound from bit 16 of lParam (not wParam). Message 3 (the word of wParam):
   0x6E1 sends the logic event 0x1C2 when bit 16 of wParam is set, else the logic event 0x1CC and the plain event 0x260
   (all with 0 and 0); each then plays the click sound 2. 0x6E2 sends 0x1A0, 0x6E3 sends 0x1A1, 0x6E4 sends 0x1A2, 0x6E5
   sends 0x1C0 (each a logic event with 0 and 0, then the click sound 2). */
bool CC_CDECL S4R_Dialog28_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog28Text();
        S4R_RefreshDialog28Rows();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(SoundOfWord((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        unsigned word = (unsigned)wParam & WORD_MASK;
        switch (word) {
        case 0x6E1:
            if ((unsigned)wParam & SOUND_FLAG) {
                SendLogic(0x1C2, 0, 0);
            } else {
                SendLogic(0x1CC, 0, 0);
                SendPlain(EVENT_PLAIN_28, 0, 0);
            }
            S4R_GuiSound(SOUND_CLICK);
            break;
        case 0x6E2:
            SendLogic(0x1A0, 0, 0);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case 0x6E3:
            SendLogic(0x1A1, 0, 0);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case 0x6E4:
            SendLogic(0x1A2, 0, 0);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case 0x6E5:
            SendLogic(0x1C0, 0, 0);
            S4R_GuiSound(SOUND_CLICK);
            break;
        default:
            break;
        }
        return true;
    }
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}
