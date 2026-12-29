/* game/states/CStateVideo.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEVIDEO_HPP
#define S4R_CSTATEVIDEO_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* A video (.bik) played as a game state: the intro and the cut scenes (Video\*.bik, the names are the table at
 * 0x6534DC, index = the parameter). It replaces the GUI, plays the video in 640x480 and ends when the video
 * stops or a key / mouse event comes in (see HandleEvent). Created by its factory (0x4DDE70, vtable 0x5DA65C). */
namespace game::states::menus {
class CStateVideo final : public CGameState {
public:

    static constexpr const char *kVideoFileNames[9] = { /* 0x6534DC */
        "Video\\S4.bik",
        "Video\\BB_Logo.bik",
        "Video\\Intro.bik",
        "Video\\Cut1.bik",
        "Video\\Cut2.bik",
        "Video\\Cut3.bik",
        "Video\\Extro.bik",
        "Video\\UbiSoft_Logo.bik",
        "Video\\TroIntro.bik",
    };
    static const char *const * VideoFileNames() { return kVideoFileNames; }

    explicit CStateVideo(int index);                  /* 0x4dded0 */
    ~CStateVideo() override;                          /* 0x4de070 (deleting: 0x4de050) */
    bool Run() override;                              /* 0x4de0e0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4de180 */
    bool PlayVideo(const char *file);                 /* 0x4de1c0: the file must exist in the file system */
    bool Stop();                                      /* 0x4de2f0: stops the video and the video mode */
    static CGameState *CC_CDECL Create(int index);    /* 0x4dde70 */

    int  m_index;      /* +4: the video (index into the table of file names) */
    bool m_playing;    /* +8 */
};
}

/* hook entry points (the original members, qualified calls, see CGameState.hpp) */
bool CC_THISCALL S4R_CStateVideo_Stop(::game::states::menus::CStateVideo *self);
bool CC_THISCALL S4R_CStateVideo_PlayVideo(::game::states::menus::CStateVideo *self, const char *file);
::game::states::menus::CStateVideo *CC_THISCALL S4R_CStateVideo_ctor(::game::states::menus::CStateVideo *self, int index);
::game::states::menus::CStateVideo *CC_THISCALL S4R_CStateVideo_DeletingDtor(::game::states::menus::CStateVideo *self, int flags);
void CC_THISCALL S4R_CStateVideo_dtor(::game::states::menus::CStateVideo *self);
bool CC_THISCALL S4R_CStateVideo_Run(::game::states::menus::CStateVideo *self);
bool CC_THISCALL S4R_CStateVideo_HandleEvent(::game::states::menus::CStateVideo *self, const engine::CEvn_Event *ev);

#endif
