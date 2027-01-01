/* game/GuiRefreshAddOnPicture.cpp - 0x532740 (cdecl, no arguments; plain ret; see GuiRefreshAddOnPicture.hpp).
 *
 * Listing in short (the original's order):
 *   if the byte 0xA0A530 (CStateAOSplash::EscFlag) is set: return
 *   CSoundManager (0xA32A20)->StopMusic()                         (0x4F4450)
 *   engine (0xA32A0C)->SetControlVisibility(engine::GuiDialog::Dialog08, 0x81, false)
 *   if the text manager (0xA32A3C) is null: return
 *   first switch on v + 1 (v = the dword at 0x7B43CC, unsigned, 0..10; else nothing):
 *     idx 0: SetImages(8, 0x7F, 0x92, 0), text 0x1FC    idx 2: 0x8F, 0x1F7    idx 4: 0x90, 0x1F8
 *     idx 7: 0x91, 0x1F9    idx 9: 0x92, 0x1FA          idx 10: 0x93, 0x1FB
 *     each text: CTextScroller (0xA09D30)->SetText(text manager->GetText(id))
 *   second switch on v + 1: idx 2 -> 1, idx 4 -> 2, idx 7 -> 3, idx 9 -> 4, idx 10 -> 5:
 *     snprintf(buf, 0xFF, format, n) with format = the string at 0xA0A520 (its pointer or the empty string)
 *   other values: sprintf(buf, "Snd\\Campaign\\ao_picture4V.mp3")
 *   name = empty std::string; found = CFileSystem (0x65380C)->FindFile(&name, buf, 0x300010)
 *   found: CSoundManager->PlaySpeech(name or "", 100, 0x40); byte 0xA0A530 = 1
 *   not found: text 0x184 is copied into the global std::string at 0xA15890 (_Grow(len, true), copy, len, terminator);
 *              engine->CloseDialog(engine::GuiDialog::Dialog0A); engine->OpenDialog(engine::GuiDialog::Dialog14, the dialog proc at 0x53EF70)
 *   the name string is released (ReleaseShared) on both paths.
 * The original's exception frame has the release of the name as its only cleanup: an UnwindGuard does it here.
 */
#include "msvc6.h"
#include "game/states/CStateGame_InfoDialog.hpp"
#include "game/GuiRefreshAddOnPicture.hpp"
#include "UnwindGuard.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "resources/CTextManager.hpp"
#include "io/CFileSystem.hpp"
#include "game/CTextScroller.hpp"
#include "game/SErrorDialogText.hpp"
#include "game/states/CStateAOSplash.hpp"
#include "util/StaticStrings.hpp"
#include "engine/GuiDialog.hpp"
#include "util/BoundedText.hpp"

namespace {

/* the add-on picture index: a dword, -1 for none (its name is not known; the first switch works on index + 1) */

/* the scroller of the picture text (CTextScroller at 0xA09D30) */

/* the byte 0xA0A530 (CStateAOSplash::EscFlag): set once the picture's speech has started; a set flag skips the refresh */
uint8_t &SpeechStarted() { return game::states::addons::CStateAOSplash::EscFlag(); }

/* the error dialog procedure (0x53EF70) */
GuiDialogProc ErrorDialogProc() { return &S4R_InGameInfoDialog; }

/* the first switch: the image of dialog 8 and the text of the picture index (idx = index + 1). Other values change nothing. */
void SetPictureImageAndText(uint32_t idx)
{
    int image = 0;
    int textId = 0;
    switch (idx) {
    case 0:  image = 0x92; textId = 0x1FC; break;
    case 2:  image = 0x8F; textId = 0x1F7; break;
    case 4:  image = 0x90; textId = 0x1F8; break;
    case 7:  image = 0x91; textId = 0x1F9; break;
    case 9:  image = 0x92; textId = 0x1FA; break;
    case 10: image = 0x93; textId = 0x1FB; break;
    default: return;
    }
    engine::IGuiEngine::Current()->SetImages(engine::GuiDialog::Dialog08, 0x7F, image, 0);
    const char *text = resources::CTextManager::Current()->GetText(textId);
    ::game::CTextScroller::AddOnScroller().SetText(text);
}

/* the second switch: the number of the speech file of the index (idx = index + 1), 0 for the default */
int SpeechNumber(uint32_t idx)
{
    switch (idx) {
    case 2:  return 1;
    case 4:  return 2;
    case 7:  return 3;
    case 9:  return 4;
    case 10: return 5;
    default: return 0;
    }
}

} /* namespace */

/* 0x532740 (cdecl, no arguments; plain ret): see the listing above */
void CC_CDECL S4R_RefreshAddOnPicture(void)
{
    if (SpeechStarted() != 0)
        return;

    resources::CSoundManager::Current()->StopMusic();
    engine::IGuiEngine::Current()->SetControlVisibility(engine::GuiDialog::Dialog08, 0x81, false);
    if (resources::CTextManager::Current() == nullptr)
        return;

    SetPictureImageAndText(static_cast<uint32_t>(::GuiRefreshAddOnPicture::PictureIndex()) + 1u);

    char buf[0x100];
    const uint32_t idx = static_cast<uint32_t>(::GuiRefreshAddOnPicture::PictureIndex()) + 1u;
    const int number = idx <= 10u ? SpeechNumber(idx) : 0;
    if (idx <= 10u && number != 0) {
        crt_snprintf(buf, 0xFF, util::AddOnPictureSpeechFormatString().CStr(), number);
    } else {
        util::FormatText(buf, "Snd\\Campaign\\ao_picture4V.mp3");
    }

    /* the picture's speech: the name is an empty std::string that FindFile fills; released on both paths */
    msvc6::MsvcString name;
    name.allocator = 0;
    name.ptr = nullptr;
    name.len = 0;
    name.res = 0;
    msvc6::UnwindGuard releaseNameOnThrow([&name] { name.ReleaseShared(); });

    const bool found = io::CFileSystem::Current()->FindFile(&name, buf, 0x300010);
    if (found) {
        resources::CSoundManager::Current()->PlaySpeech(name.CStr(), 0x64, 0x40);
        SpeechStarted() = 1;
    } else {
        const char *text = resources::CTextManager::Current()->GetText(0x184);
        msvc6::MsvcString *errorText = game::SErrorDialogText::Text();
        const unsigned len = static_cast<unsigned>(strlen(text));
        if (errorText->Grow(len, true)) {
            memcpy(errorText->ptr, text, len);
            errorText->len = len;
            errorText->ptr[len] = 0;
        }
        engine::IGuiEngine::Current()->CloseDialog(engine::GuiDialog::Dialog0A);
        engine::IGuiEngine::Current()->OpenDialog(engine::GuiDialog::Dialog14, ErrorDialogProc());
    }

    name.ReleaseShared();
    releaseNameOnThrow.Dismiss();
}
