/* game/states/lobby/CStateLobbyGameSettings_Ready.cpp - CheckReady (0x4CF370) and DrawMapPreview (0x4CF540) of the network game
 * settings screen */
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"

namespace {
constexpr int kPreviewControl = 0x8C6;
constexpr int kPreviewSize = 0xA0;      /* the preview is 160 x 160 */
constexpr unsigned kReadyTextLength = 6; /* the length of a record's second text that counts as ready */
}

namespace game::states::lobby {

bool CStateLobbyGameSettings::CheckReady()
{
    const ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    int players = 0;
    const int count = settings->m_playerCount;
    if (count > 0) {
        const Record *const records = ::game::states::lobby::CStateLobbyGameSettings::Records();
        const uint8_t skip = SkipApply();
        for (int i = 0; i < count; i++) {
            if (settings->m_1a0[i] != 0 && settings->m_playerType[i] != 0)
                return false;
            if (skip != 0 && settings->m_1a0[i] == 0 && records[i].m_text24.len != kReadyTextLength)
                return false;
            if (settings->m_playerType[i] == 1)
                players++;
        }
    }
    return settings->m_4ad == 0 || static_cast<unsigned>(players) >= static_cast<unsigned>(settings->m_sessionPlayerCount);
}

void CStateLobbyGameSettings::DrawMapPreview()
{
    ::game::CGameSettings *const settings = ::game::CGameSettings::Current();
    if (settings == nullptr)
        return;
    void *const maps = ::game::states::menus::CStateEndStatistic::Obj65D6D0();
    using LoadPreviewMapFn = bool (CC_THISCALL *)(void *, const msvc6::MsvcString *, int);
    const bool loaded = reinterpret_cast<LoadPreviewMapFn>(VFUNC(maps, 8))(maps, &settings->m_mapFile, 0);
    if (loaded) {
        if (::game::CGameSettings::Current()->m_isSavegame == 0) {
            void *const current = ::game::states::menus::CStateEndStatistic::Obj65D6D0();
            using PreviewImageFn = uint16_t *(CC_THISCALL *)(void *);
            uint16_t *const image = reinterpret_cast<PreviewImageFn>(VFUNC(current, 14))(current);
            ::game::CGameSettings::Current()->m_preview = image;
            ::game::CGameSettings::Current()->m_previewW = kPreviewSize;
            ::game::CGameSettings::Current()->m_previewH = kPreviewSize;
        } else {
            ::game::CGameSettings::Current()->m_preview = nullptr;
            ::game::CGameSettings::Current()->m_previewW = 0;
            ::game::CGameSettings::Current()->m_previewH = 0;
        }
    }
    if (::game::CGameSettings::Current()->m_preview != nullptr) {
        char      rect[16]; /* SGuiRect, not used */
        uint16_t *pixels = nullptr;
        unsigned  pitch = 0;
        ::engine::IGuiEngine::Current()->LockOwnerImage(m_dialog, kPreviewControl, rect, &pixels, &pitch);
        if (pixels != nullptr) {
            const ::game::CGameSettings *const source = ::game::CGameSettings::Current();
            ::game::states::addons::CStateMDRandomMapParameters::RenderPreview(source->m_preview, pixels, pitch,
                                                                              source->m_previewW, source->m_previewH);
            ::engine::IGuiEngine::Current()->UnlockOwnerImage(m_dialog, kPreviewControl);
        }
    }
    if (loaded) {
        ::game::CGameSettings::Current()->m_preview = nullptr;
        ::game::CGameSettings::Current()->m_previewW = 0;
        ::game::CGameSettings::Current()->m_previewH = 0;
    }
}

}

bool CC_CDECL S4R_CStateLobbyGameSettings_CheckReady()
{
    const bool ready = ::game::states::lobby::CStateLobbyGameSettings::CheckReady();
    S4R_NO_TAIL_JUMP();
    return ready;
}

void CC_THISCALL S4R_CStateLobbyGameSettings_DrawMapPreview(::game::states::lobby::CStateLobbyGameSettings *self)
{
    self->DrawMapPreview();
    S4R_NO_TAIL_JUMP();
}
