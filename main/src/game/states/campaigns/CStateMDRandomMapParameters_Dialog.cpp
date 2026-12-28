/*
 * CStateMDRandomMapParameters_Dialog.cpp - the dialog procedure of the random maps screen: 0x548070 (cdecl, three stack
 * arguments: message, wParam, lParam; plain ret; returns al). CStateMDRandomMapParameters::Open (0x4DBC70) passes it to
 * the dialog. Messages: 0 the screen's setup (0x5472F0), 1 a sound by bit 16 of lParam, 2 the text commands of the edits
 * (0x7B4 the seed, 0x7BF the map code, 0x7C1 the game name), 3 the controls (wParam: the control id in the low word; bit 16
 * is a flag for 0x7E7 and 0x7E9), 8 and 9 the tooltips (lParam is the text id, -1 the fixed tooltip). Every other message
 * returns true. The dialog returns false only when the event engine (0xA32A10) does not exist.
 *
 * Names: the control ids and the event types are the ones of CStateMDRandomMapParameters_Event.cpp. The names of the
 * controls that only this procedure uses rest on their action: 0x7D5 starts the game (it sends the start event 0x1B6B),
 * 0x7E4 copies the map code and 0x7E5 pastes it, 0x7D6 is the preview button (it sends the generate event 0x1B74). The
 * object at 0x653FA8 is named CodeClipboard after its use (slot 0 takes a string, as in CStateEndStatistic; slot 1 takes a
 * char pointer, slot 2 fills a string up to a length); its class is not known.
 *
 * Bugs of the original kept: control 0x7E7 calls the vtable of CAddOn (0x7B8B50) even when that pointer is null and
 * only CMissionCD2 exists (a null dereference); when the first call of 0x7E7 or 0x7E9 returns false, the second object
 * is called without a null test. The text manager 0xA32A3C is read without a test in the tooltip messages.
 *
 * Buffers: the wide name buffer (0x100 wchar_t) is the original's slot at esp+0x294. The map code copy has 0x268 bytes,
 * about the free frame space the original copies into without a bound (above esp+0x20).
 */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "game/GuiRefreshRandomMapParameters.hpp"
#include "game/GuiRefreshRandomMapValues.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "resources/CTextManager.hpp"
#include "game/AddOnFlags.hpp"

using game::states::addons::CStateMDRandomMapParameters;
using msvc6::MsvcString;
using msvc6::MsvcWString;

namespace {

/* event types, the same numbers as CStateMDRandomMapParameters_Event.cpp */
constexpr unsigned kEventTeams = 0x43;
constexpr unsigned kEventPlayers = 0x44;
constexpr unsigned kEventMapCycle = 0x45;
constexpr unsigned kEventMinerals = 0x46;
constexpr unsigned kEventFlag4B = 0x4B;
constexpr unsigned kEventFlag4C = 0x4C;
constexpr unsigned kEventLeave = 0x1B6A;
constexpr unsigned kEventStart = 0x1B6B;
constexpr unsigned kEventBack = 0x1B6C;
constexpr unsigned kEventMapSize = 0x1B6D;
constexpr unsigned kEventUnk14 = 0x1B6E;
constexpr unsigned kEventLandMass = 0x1B6F;
constexpr unsigned kEventUnk10 = 0x1B70;
constexpr unsigned kEventSeed = 0x1B71;
constexpr unsigned kEventGenerate = 0x1B74;

/* controls of the dialog (ids of the current dialog, read with CStateMainMenu::CurrentDialog) */
constexpr int32_t kControlSeedText = 0x7B4;
constexpr int32_t kControlCodeText = 0x7BF;
constexpr int32_t kControlNameText = 0x7C1;
constexpr int32_t kControlStartButton = 0x7D5;
constexpr int32_t kControlPreviewImage = 0x7D6;
constexpr int32_t kControlPreviewOwner = 0x7E6;

/* the flag bytes and the objects of the original that this procedure reads and writes */
void *&CodeClipboard() { return GAME_VAR(void *, 0x00653FA8); }       /* see the file comment */
void *&RandomMapsObject() { return GAME_VAR(void *, 0x0065D6D0); }    /* CRandomMaps (vtable slots 0, 5 and 9 are used here) */
const wchar_t *NamePrefix() { return reinterpret_cast<const wchar_t *>(0x00661540u); } /* the wide text the start puts before the name */
const char *TooltipWithoutText() { return reinterpret_cast<const char *>(0x006829C4u); } /* the tooltip of text id -1 */

int32_t CurrentDialog() { return ::game::states::menus::CStateMainMenu::CurrentDialog(); }
engine::IGuiEngine *Gui() { return engine::IGuiEngine::Current(); }

/* the length of a NUL-terminated text (the original's repne scasb) */
unsigned CharLength(const char *text)
{
    unsigned length = 0;
    while (text[length] != '\0')
        ++length;
    return length;
}

/* the reference count byte in front of a shared buffer of a string (the same byte that ReleaseShared reads) */
uint8_t &ReferenceCount(const void *buffer)
{
    return *(reinterpret_cast<uint8_t *>(const_cast<void *>(buffer)) - 1);
}

/* the operations of the wide name that the original inlines or calls through the import table */
void WStringCopy(MsvcWString *string, unsigned count) /* _Copy(count) (0x5C14B4) */
{
    ((void (CC_THISCALL *)(MsvcWString *, unsigned))IAT_PTR(0x005C14B4))(string, count);
}

void WStringAppendFill(MsvcWString *string, unsigned count, wchar_t character) /* append(count, character) (0x5C1474) */
{
    ((MsvcWString * (CC_THISCALL *)(MsvcWString *, unsigned, wchar_t))IAT_PTR(0x005C1474))(string, count, character);
}

/* the map code of the screen (0x548F1F and 0x549240): CRandomMaps slot 5 reads the code and fills the state block (returns
   false when the code is not valid). Thiscall: the object is in ecx, the stack holds the block (0x7B8860) and the code. */
bool ParseCodeIntoBlock(const char *code)
{
    void *randomMaps = RandomMapsObject();
    return ((bool (CC_THISCALL *)(void *, CStateMDRandomMapParameters::State *, const char *))VFUNC(randomMaps, 5))(
        randomMaps, &CStateMDRandomMapParameters::Block(), code);
}

/* the event of the original: CEvn_Event(type, wParam, 0) sent through the event engine (0xA32A10) */
void SendEvent(unsigned type, unsigned wParam)
{
    engine::CEvn_Event event(type, wParam, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
}

/* the shape of most controls: the preview flag is set first (only for the cases that do it), PlayGuiSound(2), then the
   event (type, wParam) */
void SoundAndSendEvent(unsigned type, unsigned wParam, bool setsPreviewTextFlag)
{
    if (setsPreviewTextFlag)
        ::GuiRefreshRandomMapParameters::Byte171D0() = 1;
    S4R_GuiSound(2);
    SendEvent(type, wParam);
}

/* 0x54819C (control 0x7E7, no sound): bit 16 of the parameter sets or clears bit 0 of 0xA15880, then the event 0x4B with the byte */
void AddOnFlagCommand(uint32_t wParam)
{
    void *first = ::addons::CAddOn::Current();
    if (first == nullptr && ::addons::CMissionCD2::Current() == nullptr)
        return;
    /* bug of the original kept: first is null here when only CMissionCD2 exists; the vtable read then faults */
    if (!((bool (CC_THISCALL *)(void *))VFUNC(first, 2))(first)) {
        void *second = ::addons::CMissionCD2::Current();
        /* bug of the original kept: second is not tested for null on this path */
        if (!((bool (CC_THISCALL *)(void *))VFUNC(second, 2))(second))
            return;
    }
    const bool bit = ((wParam >> 16) & 1) != 0;
    uint8_t &flags = ::AddOnFlags::Bits();
    flags = bit ? static_cast<uint8_t>(flags | 1) : static_cast<uint8_t>(flags & 0xFE);
    SendEvent(kEventFlag4B, flags);
}

/* 0x54825A (the "Neue Welt" check box, no sound): bit 16 of the parameter goes to 0xA15881 and to the event 0x4C */
void AddOnSecondFlagCommand(uint32_t wParam)
{
    ::addons::CExtraCD *const second = static_cast<::addons::CExtraCD *>(::addons::CMissionCD2::Current());
    if (second == nullptr)
        return;
    if (!second->CExtraCD::IsAvailable())
        return;
    const uint8_t bit = ((wParam >> 16) & 1) != 0 ? 1 : 0;
    ::GuiRefreshRandomMapParameters::Byte15881() = bit;
    SendEvent(kEventFlag4C, bit);
}

/* 0x548368 (control 0x7D5, the start button): the name gets the prefix when both flags are set, is padded or cut to 32
   characters, then the start event 0x1B6B is sent after the sound */
void StartButtonCommand()
{
    if (CStateMDRandomMapParameters::ButtonFlags() != 0 && ::GuiRefreshRandomMapParameters::Byte76EC() != 0) {
        MsvcWString prefixed; /* the temporary at esp+0x288 */
        msvc6::UnwindGuard freePrefixed([&prefixed] { MSVCP60_WTidy(&prefixed, true); });
        ((MsvcWString * (CC_CDECL *)(MsvcWString *, const wchar_t *, const MsvcWString *))0x005B011Eu)(
            &prefixed, NamePrefix(), &CStateMDRandomMapParameters::GameName());
        MSVCP60_WAssignStr(&CStateMDRandomMapParameters::GameName(), &prefixed, 0, MSVCP60_Wnpos);
    }
    MsvcWString &name = CStateMDRandomMapParameters::GameName();
    const unsigned length = name.len;
    if (length >= 0x1F) {
        if (length < 0x20)
            WStringAppendFill(&name, 0x20 - length, 0);
        else
            MSVCP60_WErase(&name, 0x20, MSVCP60_Wnpos);
    }
    S4R_GuiSound(2);
    SendEvent(kEventStart, 0);
}

/* 0x548FB5 (control 0x7D6, the preview button): the preview flag 0xA17290 is set; with the text flag, the random map
   object is initialized from the state block, 0x7E6 is shown and the generate event 0x1B74 is sent; otherwise 0x7E6 is
   hidden and 0x7D6 gets its images */
void PreviewButtonCommand()
{
    S4R_GuiSound(2);
    const bool previewTextFlag = ::GuiRefreshRandomMapParameters::Byte171D0() != 0;
    ::GuiRefreshRandomMapParameters::Byte17290() = 1;
    if (previewTextFlag) {
        void *randomMaps = RandomMapsObject();
        ((void (CC_THISCALL *)(void *, CStateMDRandomMapParameters::State *))VFUNC(randomMaps, 0))(
            randomMaps, &CStateMDRandomMapParameters::Block());
        Gui()->SetControlVisibility(CurrentDialog(), kControlPreviewOwner, true);
        SendEvent(kEventGenerate, 0);
    } else {
        ::GuiRefreshRandomMapParameters::Byte17290() = 0;
        Gui()->SetControlVisibility(CurrentDialog(), kControlPreviewOwner, false);
        Gui()->SetImages(CurrentDialog(), kControlPreviewImage, 0x1F, 0x1E);
    }
}

/* 0x548E2F (control 0x7E4, copy the code): the text of the code edit goes to the clipboard object */
void CopyCodeCommand()
{
    S4R_GuiSound(2);
    void *clipboard = CodeClipboard();
    void *setText = VFUNC(clipboard, 1); /* the vtable is read before the text, as in the original */
    const char *text = Gui()->GetText(CurrentDialog(), kControlCodeText);
    ((void (CC_THISCALL *)(void *, const char *))setText)(CodeClipboard(), text);
}

/* 0x548E68 (control 0x7E5, paste the code): the clipboard gives a string; a code of eight or more characters is parsed
   into the state block. A valid code sets the preview text flag, the player count and refreshes, then one more sound;
   any other case clears the flag. The string is released on every path. */
void PasteCodeCommand()
{
    S4R_GuiSound(2);
    MsvcString code;
    /* the allocator byte is copied from a stale stack byte in the original; the allocator is empty and never reads it */
    code.allocator = 0;
    code.ptr = nullptr;
    code.len = 0;
    code.res = 0;
    msvc6::UnwindGuard releaseCode([&code] { code.ReleaseShared(); });
    void *clipboard = CodeClipboard();
    ((void (CC_THISCALL *)(void *, MsvcString *, unsigned))VFUNC(clipboard, 2))(clipboard, &code, 8);
    const char *text = code.ptr != nullptr ? code.ptr : msvcp_string_nullstr;
    if (text == nullptr)
        return;
    const unsigned length = CharLength(text);
    if (length < 8) {
        ::GuiRefreshRandomMapParameters::Byte171D0() = 0;
        return;
    }
    char buffer[0x268]; /* the original copies unbounded into about this much of its frame */
    __builtin_memcpy(buffer, text, length + 1);
    if (!ParseCodeIntoBlock(buffer)) {
        ::GuiRefreshRandomMapParameters::Byte171D0() = 0;
        return;
    }
    const int32_t players = static_cast<int32_t>(CStateMDRandomMapParameters::Block().unk20);
    ::GuiRefreshRandomMapParameters::Byte171D0() = 1;
    CStateMDRandomMapParameters::Players() = players;
    S4R_RefreshRandomMapParameterValues();
    S4R_GuiSound(2);
}

/* message 2, control 0x7BF (0x5491DC to 0x549288; the failure path is 0x549255): the code is parsed when it has eight or more characters;
   a valid code sets the flag and the player count, refreshes and plays a second sound; otherwise the flag is cleared and
   the start button 0x7D5 is disabled. */
bool CodeTextChangedCommand()
{
    S4R_GuiSound(2);
    const char *text = Gui()->GetText(CurrentDialog(), kControlCodeText);
    if (text == nullptr)
        return true;
    const unsigned length = CharLength(text);
    if (length >= 8) {
        char buffer[0x268]; /* the original copies unbounded into about this much of its frame */
        __builtin_memcpy(buffer, text, length + 1);
        if (ParseCodeIntoBlock(buffer)) {
            const int32_t players = static_cast<int32_t>(CStateMDRandomMapParameters::Block().unk20);
            ::GuiRefreshRandomMapParameters::Byte171D0() = 1;
            CStateMDRandomMapParameters::Players() = players;
            S4R_RefreshRandomMapParameterValues();
            S4R_GuiSound(2);
            return true;
        }
    }
    ::GuiRefreshRandomMapParameters::Byte171D0() = 0;
    Gui()->EnableControl(CurrentDialog(), kControlStartButton, false);
    return true;
}

/* message 2, control 0x7B4 (0x54928A to 0x5492DE; the tail at 0x5492CF calls the refresh): the seed is the number of the text (atoi; 0 without text) */
bool SeedTextChangedCommand()
{
    S4R_GuiSound(2);
    const char *text = Gui()->GetText(CurrentDialog(), kControlSeedText);
    CStateMDRandomMapParameters::Block().seed =
        text != nullptr ? static_cast<uint32_t>(((int (CC_CDECL *)(const char *))IAT_PTR(0x005C176C))(text)) : 0;
    ::GuiRefreshRandomMapParameters::Byte171D0() = 1;
    S4R_RefreshRandomMapParameterValues();
    S4R_GuiSound(2);
    return true;
}

/* the assign of the wide name used by the name edit (control 0x7C1; listing 0x549134 to 0x5491D7): the buffer is reused or
   replaced depending on its reference count (byte at ptr - 1), the length is set and the terminator is written. */
void SetGameNameWide(const wchar_t *source, unsigned length)
{
    MsvcWString &name = CStateMDRandomMapParameters::GameName();
    if (name.ptr != nullptr && ReferenceCount(name.ptr) != 0 && ReferenceCount(name.ptr) != 0xFF) {
        if (length == 0) {
            --ReferenceCount(name.ptr);
            name.ptr = nullptr;
            name.len = 0;
            name.res = 0;
            return;
        }
        WStringCopy(&name, length);
    } else {
        if (length == 0) {
            MSVCP60_WTidy(&name, true);
            return;
        }
        if (name.res > 0x1F || name.res < length) {
            MSVCP60_WTidy(&name, true);
            WStringCopy(&name, length);
        }
    }
    wchar_t *destination = name.ptr;
    for (unsigned index = 0; index < length; ++index)
        destination[index] = source[index];
    name.len = length;
    destination[length] = L'\0';
}

/* message 2, control 0x7C1 (0x5490D4 to 0x5491D7): the text is converted to wide characters and set as the name */
void NameTextChangedCommand()
{
    S4R_GuiSound(2);
    const char *text = Gui()->GetText(CurrentDialog(), kControlNameText);
    if (text == nullptr)
        return;
    wchar_t wideText[0x100];
    crt_mbstowcs(wideText, text, 0x100);
    const unsigned length = static_cast<unsigned>(crt_wcslen(wideText));
    if (length > 0x7FFFFFFDu)
        msvcp_xlen();
    SetGameNameWide(wideText, length);
    S4R_GuiSound(2);
}

/* message 2: the text commands of the edits */
bool TextCommand(uint32_t wParam)
{
    switch (wParam & 0xFFFF) {
    case 0x7B4:
        return SeedTextChangedCommand();
    case 0x7BF:
        return CodeTextChangedCommand();
    case 0x7C1:
        NameTextChangedCommand();
        return true;
    default:
        return true;
    }
}

/* message 3: the control commands (the byte map and dword table of the original, written as a switch) */
void ControlCommand(uint32_t wParam)
{
    switch (wParam & 0xFFFF) {
    case 0x7AD: SoundAndSendEvent(kEventMapSize, 0, true); break;
    case 0x7AE: SoundAndSendEvent(kEventMapSize, 1, true); break;
    case 0x7B1: SoundAndSendEvent(kEventUnk14, 0, true); break;
    case 0x7B2: SoundAndSendEvent(kEventUnk14, 1, true); break;
    case 0x7B5: SoundAndSendEvent(kEventSeed, 0, true); break;
    case 0x7B8: SoundAndSendEvent(kEventLandMass, 1, true); break;
    case 0x7B9: SoundAndSendEvent(kEventLandMass, 0, true); break;
    case 0x7BC: SoundAndSendEvent(kEventUnk10, 0, true); break;
    case 0x7BD: SoundAndSendEvent(kEventUnk10, 1, true); break;
    case 0x7C4: SoundAndSendEvent(kEventMapCycle, 0, true); break;
    case 0x7C5: SoundAndSendEvent(kEventMapCycle, 1, true); break;
    case 0x7C8: SoundAndSendEvent(kEventPlayers, 0, true); break;
    case 0x7C9: SoundAndSendEvent(kEventPlayers, 1, true); break;
    case 0x7CE: SoundAndSendEvent(kEventTeams, 0, false); break;
    case 0x7CF: SoundAndSendEvent(kEventTeams, 1, false); break;
    case 0x7D1: SoundAndSendEvent(kEventMinerals, 0, false); break;
    case 0x7D2: SoundAndSendEvent(kEventMinerals, 1, false); break;
    case 0x7D4: SoundAndSendEvent(kEventLeave, 0, false); break;
    case 0x7D5: StartButtonCommand(); break;
    case 0x7D6: PreviewButtonCommand(); break;
    case 0x7E1: SoundAndSendEvent(kEventBack, 0, false); break;
    case 0x7E2: SoundAndSendEvent(kEventBack, 1, false); break;
    case 0x7E3: SoundAndSendEvent(kEventBack, 2, false); break;
    case 0x7E4: CopyCodeCommand(); break;
    case 0x7E5: PasteCodeCommand(); break;
    case 0x7E7: AddOnFlagCommand(wParam); break;
    case CStateMDRandomMapParameters::kNewWorldCheckbox: AddOnSecondFlagCommand(wParam); break;
    default: break;
    }
}

/* messages 8 and 9: the tooltip (lParam is the text id; -1 is the fixed tooltip) */
void TooltipCommand(int32_t textId, bool extended)
{
    const char *text = textId == -1 ? TooltipWithoutText() : ::resources::CTextManager::Current()->GetText(textId);
    if (extended)
        Gui()->SetTooltipExt(text);
    else
        Gui()->SetTooltip(text);
}

} // namespace

/* 0x548070 (cdecl, three stack arguments; plain ret; returns al): see the file comment */
bool CC_CDECL CStateMDRandomMapParameters::DialogProcedure(int32_t message, int32_t wParam, int32_t lParam)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (message) {
    case 0:
        S4R_RefreshRandomMapParameters();
        return true;
    case 1:
        S4R_GuiSound((static_cast<uint32_t>(lParam) >> 16) & 1);
        return true;
    case 2:
        return TextCommand(static_cast<uint32_t>(wParam));
    case 3:
        ControlCommand(static_cast<uint32_t>(wParam));
        return true;
    case 8:
        TooltipCommand(lParam, false);
        return true;
    case 9:
        TooltipCommand(lParam, true);
        return true;
    default:
        return true;
    }
}

/* the hook entry of 0x548070 */
bool CC_CDECL S4R_CStateMDRandomMapParameters_DialogProcedure(int32_t message, int32_t wParam, int32_t lParam)
{
    const bool handled = CStateMDRandomMapParameters::DialogProcedure(message, wParam, lParam);
    S4R_NO_TAIL_JUMP();
    return handled;
}
