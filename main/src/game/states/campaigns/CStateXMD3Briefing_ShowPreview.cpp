// game/states/campaigns/CStateXMD3Briefing_ShowPreview.cpp - CStateXMD3Briefing::ShowPreview, 0x4DF030 (stdcall, one argument:
// show; ret 4; no result). The preview of the Mission CD 3 briefing: the owner image 0xB6E of dialog 1 is erased when hidden,
// and when shown it is locked, rendered and unlocked. The same routine as CStateBriefing::ShowPreview with other ids.
#include "game/CGameSettings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "game/states/campaigns/CStateXMD3Briefing.hpp"
#include "engine/GuiDialog.hpp"

namespace game::states::addons {

namespace {
/* dialog 1 of the Mission CD 3 briefing, and its owner image 0xB6E (XMD3B_CTRL_IMAGE_HIDDEN in CStateXMD3Briefing.cpp) */
constexpr engine::GuiDialog kBriefingDialog = engine::GuiDialog::Dialog01;
constexpr int kPreviewImageControl = 0xB6E;
} /* namespace */

/* 0x4DF030 (stdcall, one argument: show; ret 4) */
void CStateXMD3Briefing::ShowPreview(bool show)
{
    if (!show) {
        engine::IGuiEngine::Current()->EraseOwnerImage(kBriefingDialog, kPreviewImageControl);
        return;
    }
    const ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    if (settings == nullptr || settings->m_preview == nullptr)
        return;
    uint8_t rectangle[0x10]; /* SGuiRect; its layout is not decoded, the original's frame reserves 0x10 bytes here */
    uint16_t *pixels = nullptr;
    unsigned pitch = 0;
    engine::IGuiEngine::Current()->LockOwnerImage(kBriefingDialog, kPreviewImageControl, rectangle, &pixels, &pitch);
    if (pixels == nullptr)
        return;
    /* the original reads the settings again after the lock */
    settings = ::game::CGameSettings::Current();
    ::game::states::addons::CStateMDRandomMapParameters::RenderPreview(settings->m_preview, pixels, pitch, settings->m_previewW,
                                                                      settings->m_previewH);
    engine::IGuiEngine::Current()->UnlockOwnerImage(kBriefingDialog, kPreviewImageControl);
}

} /* namespace game::states::addons */

/* 0x4DF030 (stdcall, one argument: show; ret 4) */
void CC_STDCALL S4R_CStateXMD3Briefing_ShowPreview(uint8_t show)
{
    ::game::states::addons::CStateXMD3Briefing::ShowPreview(show != 0);
    S4R_NO_TAIL_JUMP();
}
