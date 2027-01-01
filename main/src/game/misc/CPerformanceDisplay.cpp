/* game/misc/CPerformanceDisplay.cpp - see CPerformanceDisplay.hpp. */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include <stdio.h>
#include "game/misc/CPerformanceDisplay.hpp"
#include "game/CGameClock.hpp"
#include "game/states/CStateGame.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/gfxengine/misc/PerformanceDisplayOverlay.hpp"
#include "CGuiEventHandler.hpp"
#include "engine/GuiDialog.hpp"

using ::engine::gfxengine::misc::PerformanceDisplayOverlay;

namespace game::misc {

namespace {

constexpr engine::GuiDialog kWaitDialog = engine::GuiDialog::Dialog4A;
constexpr int32_t kGapBelowTimer = 16; /* pixels between the clock and the lines */
constexpr uint32_t kWindowMs = 1000; /* one measurement spans at least this long, from a tick to a tick */
constexpr uint32_t kGapMs = 500;     /* a longer pause between frames (pause, loading, menu) is not measured */
constexpr uint32_t kFullSpeedPercent = 95;
constexpr uint32_t kAllFramesPercent = 90; /* frames per tick below this: late frames are being skipped */

/* the running window: it starts at a tick change */
struct Window {
    uint32_t start = 0;     /* timeGetTime, 0: no window yet */
    uint32_t startTick = 0;
    uint32_t frames = 0;
};

Window s_window;
/* the first window after a start or pause is dropped: the key or click that resumes draws extra frames */
bool s_dropWindow = false;
uint32_t s_lastFrame = 0;
uint32_t s_lastTick = 0;
int s_speed = 0;
/* the last finished window; 0 ticks: none yet */
uint32_t s_fps = 0;
uint32_t s_ticks = 0;
uint32_t s_ticksPerSecond = 0;
uint32_t s_tickMs = 0;
/* all finished windows of this game, for the average */
uint32_t s_totalFrames = 0;
uint32_t s_totalMs = 0;

/* milliseconds per tick the game speed asks for (the steps of CStateGame::Run) */
uint32_t TargetTickMs(int speed)
{
    if (speed == 2)
        return 0x2F;
    return speed > 2 ? 0x47u / static_cast<uint32_t>(speed - 1) : 0x47;
}

uint32_t Rounded(uint32_t value, uint32_t divisor) { return (value + divisor / 2) / divisor; }

} /* namespace */

void CPerformanceDisplay::OnFrame()
{
    Measure();
    Present();
}

void CPerformanceDisplay::Reset()
{
    s_window = {};
    s_dropWindow = true;
    s_ticks = 0;
    s_totalFrames = 0;
    s_totalMs = 0;
}

void CPerformanceDisplay::Measure()
{
    /* frames drawn while paused (on input, scrolling) have no ticks: they would raise the frame rate */
    if (states::game::CStateGame::Current()->NoTicks())
        return;
    const uint32_t now = timeGetTime();
    const uint32_t tick = static_cast<uint32_t>(CGameClock::Instance().GetTick());
    const int speed = states::game::CStateGame::GameSpeed();

    if (speed != s_speed || now - s_lastFrame > kGapMs) {
        s_window.start = 0;
        s_ticks = 0;
        s_speed = speed;
    }
    const bool newTick = tick != s_lastTick;
    s_lastFrame = now;
    s_lastTick = tick;

    if (s_window.start == 0) {
        if (newTick)
            s_window = {now, tick, 0};
        return;
    }
    ++s_window.frames;
    const uint32_t elapsed = now - s_window.start;
    if (!newTick || elapsed < kWindowMs)
        return;
    if (s_dropWindow) {
        s_dropWindow = false;
        s_window = {now, tick, 0};
        return;
    }
    s_ticks = tick - s_window.startTick;
    s_fps = Rounded(s_window.frames * 1000, elapsed);
    s_ticksPerSecond = Rounded(s_ticks * 1000, elapsed);
    s_tickMs = Rounded(elapsed, s_ticks);
    s_totalFrames += s_window.frames;
    s_totalMs += elapsed;
    s_window = {now, tick, 0};
}

void CPerformanceDisplay::Present()
{
    ::engine::Rectangle dialog;
    if (!CGuiEventHandler::ShowsPerformanceDisplay() || !::engine::IGuiEngine::Current()->GetDialogRect(kWaitDialog, &dialog)) {
        PerformanceDisplayOverlay::Hide();
        return;
    }

    const uint32_t kGreen = 0x0040E040; /* COLORREF: 0x00BBGGRR */
    constexpr uint32_t kOrange = 0x0030A0FF;
    PerformanceDisplayOverlay::Line lines[PerformanceDisplayOverlay::kLineCount] = {};
    const uint32_t target = TargetTickMs(s_speed);
    if (s_ticks == 0) {
        snprintf(lines[0].text, sizeof lines[0].text, "Measuring...");
    } else {
        snprintf(lines[0].text, sizeof lines[0].text, "FPS: \1%u\2 (average \1%u\2)", static_cast<unsigned>(s_fps),
                 static_cast<unsigned>(Rounded(s_totalFrames * 1000, s_totalMs)));
        snprintf(lines[1].text, sizeof lines[1].text, "Ticks/s: \1%u\2 (target %u)", static_cast<unsigned>(s_ticksPerSecond),
                 static_cast<unsigned>(Rounded(1000, target)));
        const uint32_t percent = s_tickMs == 0 ? 100 : target * 100 / s_tickMs;
        /* Run leaves out the frame of a late tick, so the ticks can be on time while fewer frames than ticks are drawn */
        if (percent >= kFullSpeedPercent && s_fps * s_tickMs * 100 < 1000 * kAllFramesPercent) {
            snprintf(lines[2].text, sizeof lines[2].text, "\1Full game speed, frames skipped\2");
            lines[2].colour = kOrange;
        } else if (percent >= kFullSpeedPercent) {
            snprintf(lines[2].text, sizeof lines[2].text, "\1Optimal: %u FPS is full speed\2",
                     static_cast<unsigned>(Rounded(1000, target)));
            lines[2].colour = kGreen;
        } else {
            snprintf(lines[2].text, sizeof lines[2].text, "\1Slow: %u%% of full game speed\2", static_cast<unsigned>(percent));
            lines[2].colour = kOrange;
        }
        /* the measured numbers in the verdict's colour; the labels stay white */
        lines[0].colour = lines[1].colour = lines[2].colour;
    }
    PerformanceDisplayOverlay::Show(lines, dialog.right + 1, dialog.bottom + 1 + kGapBelowTimer);
}

} /* namespace game::misc */
