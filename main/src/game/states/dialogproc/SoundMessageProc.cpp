/*
 * game/states/dialogproc/SoundMessageProc.cpp - the message procedure of the sound dialog 0x25 (0x566BA0; cdecl: msg, wParam, lParam; returns
 * false without the event engine (0xA32A10), otherwise true). Ported from the listing. The original's exception frame only restores
 * fs:[0] on the way out; the event objects are plain CEvn_Event values, so the port has no unwind guard.
 *   msg 0 (init): the busy flag (0xA30CA8) is cleared, then the texts and the values of the sound dialog are refreshed.
 *   msg 1: GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 2: the control is the low word of wParam, 0x4C0..0x4CD (others do nothing); lParam is the new value. Nothing happens while
 *       the busy flag is set. 0x4C0 sets the music volume (+0x118), 0x4C1 the sound FX volume (+0x114), 0x4C8 the voice chat volume
 *       (+0x11C), 0x4CD the voice chat microphone (+0x120); each then sends the event 0x20 (0, 0). No sound.
 *   msg 3: the control is the low word of wParam, 0x4C0..0x4D1 (others do nothing). Nothing happens while the busy flag is set.
 *       0x4C0 and 0x4C1 send the event 0x20 (0, 0), then play GUI sound 1. 0x4C2 (music), 0x4C3 (sound FX), 0x4C9 (voice chat) and
 *       0x4D1 (mp3 user folder) play GUI sound 1, store bit 16 of wParam in their flag byte (+0x124, +0x125, +0x126, +0x127; 0x4C9
 *       plays the sound before the store as well) and send the event 0x20 (0, 0). 0x4C8 and 0x4CD send the event, then play sound 1.
 *       0x4C4..0x4C7, 0x4CA..0x4CC and 0x4CE..0x4D0 do nothing.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshOptions.hpp"
#include "game/states/dialogproc/SoundMessageProc.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/SGameOptions.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the controls of msg 2 and 3 (the low word of wParam) */
constexpr unsigned CTRL_VALUE_MUSIC_VOLUME = 0x4C0;
constexpr unsigned CTRL_VALUE_FX_VOLUME = 0x4C1;
constexpr unsigned CTRL_VALUE_VOICE_VOLUME = 0x4C8;
constexpr unsigned CTRL_VALUE_VOICE_MICRO = 0x4CD;
constexpr unsigned CTRL_TOGGLE_FIRST = 0x4C0;
constexpr unsigned CTRL_TOGGLE_LAST = ControlWord(GuiButton::SoundOwnMusic);
constexpr unsigned CTRL_TOGGLE_MUSIC = ControlWord(GuiButton::SoundMusic);
constexpr unsigned CTRL_TOGGLE_FX = ControlWord(GuiButton::SoundEffects);
constexpr unsigned CTRL_TOGGLE_VOICE = ControlWord(GuiButton::SoundVoiceChat);
constexpr unsigned CTRL_TOGGLE_MP3 = ControlWord(GuiButton::SoundOwnMusic);

/* the message numbers */
constexpr int MSG_INIT = 0;
constexpr int MSG_SOUND = 1;
constexpr int MSG_VALUE = 2;
constexpr int MSG_TOGGLE = 3;
constexpr int MSG_TOOLTIP = 8;
constexpr int MSG_TOOLTIP_EXT = 9;

constexpr unsigned WORD_MASK = 0xFFFF;
constexpr unsigned BIT16 = 0x10000;
constexpr int SOUND_ON = 1;
constexpr unsigned EVENT_SOUND = 0x20; /* the event type of the sound controls (meaning not known) */
constexpr int CONTROL_NONE = -1;

/* the busy flag of the sound dialog (0xA30CA8): set by the refresh, while the controls must not act */

/* the game options (CStateGame + 0xE4), the fields of SGameOptions */
game::states::game::SGameOptions &Options() { return *game::states::game::CStateGame::Current()->Options(); }

/* 1 when bit 16 of the word is set, else 0 */
unsigned Bit16(unsigned word)
{
    return (word & BIT16) ? 1u : 0u;
}

/* the event 0x20 with wParam 0 and lParam 0, sent to the event engine */
void SendSoundEvent()
{
    engine::CEvn_Event ev(EVENT_SOUND, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* msg 2: the value of the control becomes lParam, then the event (no sound) */
void ValueEvent(unsigned control, int value)
{
    if (::GuiRefreshOptions::SoundBusyFlag() != 0)
        return;
    game::states::game::SGameOptions &opt = Options();
    switch (control) {
    case CTRL_VALUE_MUSIC_VOLUME: opt.musicVolume = value; break;
    case CTRL_VALUE_FX_VOLUME: opt.soundFXVolume = value; break;
    case CTRL_VALUE_VOICE_VOLUME: opt.voiceChatVolume = value; break;
    case CTRL_VALUE_VOICE_MICRO: opt.voiceChatMicro = value; break;
    default: return;
    }
    SendSoundEvent();
}

/* msg 3: the control with its flag or event (see the header comment) */
void ToggleEvent(unsigned control, unsigned wParam)
{
    if (::GuiRefreshOptions::SoundBusyFlag() != 0)
        return;
    if (control < CTRL_TOGGLE_FIRST || control > CTRL_TOGGLE_LAST)
        return;
    game::states::game::SGameOptions &opt = Options();
    switch (control) {
    case 0x4C0:
        SendSoundEvent();
        S4R_GuiSound(SOUND_ON);
        return;
    case 0x4C1:
        SendSoundEvent();
        S4R_GuiSound(SOUND_ON);
        return;
    case CTRL_TOGGLE_MUSIC:
        S4R_GuiSound(SOUND_ON);
        opt.musicEnabled = static_cast<uint8_t>(Bit16(wParam));
        SendSoundEvent();
        return;
    case CTRL_TOGGLE_FX:
        S4R_GuiSound(SOUND_ON);
        opt.soundFXEnabled = static_cast<uint8_t>(Bit16(wParam));
        SendSoundEvent();
        return;
    case 0x4C8:
        SendSoundEvent();
        S4R_GuiSound(SOUND_ON);
        return;
    case 0x4CD: /* the event only (no flag), as 0x4C8 */
        SendSoundEvent();
        S4R_GuiSound(SOUND_ON);
        return;
    case CTRL_TOGGLE_VOICE:
        S4R_GuiSound(SOUND_ON);
        opt.voiceChatEnabled = static_cast<uint8_t>(Bit16(wParam));
        SendSoundEvent();
        return;
    case CTRL_TOGGLE_MP3:
        S4R_GuiSound(SOUND_ON);
        opt.mp3UserFolder = static_cast<uint8_t>(Bit16(wParam));
        SendSoundEvent();
        return;
    default:
        return;
    }
}

/* msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one */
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

} // namespace

/* 0x566BA0 (cdecl; the sound dialog 0x25; see the header comment above for the messages). */
bool CC_CDECL S4R_Sound_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_INIT:
        ::GuiRefreshOptions::SoundBusyFlag() = 0;
        S4R_RefreshSoundDialog25Texts();
        S4R_RefreshSoundDialog25Values();
        break;
    case MSG_SOUND:
        S4R_GuiSound(static_cast<int>(Bit16(static_cast<unsigned>(wParam))));
        break;
    case MSG_VALUE:
        ValueEvent(static_cast<unsigned>(wParam) & WORD_MASK, lParam);
        break;
    case MSG_TOGGLE:
        ToggleEvent(static_cast<unsigned>(wParam) & WORD_MASK, static_cast<unsigned>(wParam));
        break;
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        break;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        break;
    default:
        break;
    }
    return true;
}
