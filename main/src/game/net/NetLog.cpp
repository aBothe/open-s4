/* game/net/NetLog.cpp - the network log (not part of the original), see NetLog.hpp */
#include "msvc6.h"
#include "Win32Imports.h"
#include "game/net/NetLog.hpp"
#include "util/Log.hpp"
#include "util/BoundedText.hpp"

using game::net::NetLog;

namespace {

constexpr uint32_t kFrameSummaryMilliseconds = 1000;

struct SAddressText {
    char text[16];

    explicit SAddressText(uint32_t address)
    {
        util::FormatText(text, "%u.%u.%u.%u", address & 0xFF, (address >> 8) & 0xFF, (address >> 16) & 0xFF, address >> 24);
    }
};

/* the fields of the header dword of a packet (CSimpleNet::SendBlock) */
uint32_t Sequence(uint32_t header) { return (header >> 2) & 0x3FF; }
uint32_t AckWanted(uint32_t header) { return header & 1; }

int MessageKind(const uint8_t *message, uint32_t length)
{
    return length >= 2 ? message[0] | (message[1] << 8) : -1;
}

} // namespace

bool NetLog::Enabled()
{
    static int enabled = -1;
    if (enabled < 0) {
        char value[4];
        enabled = GetEnvironmentVariableA("S4REBUILD_NETLOG", value, sizeof value) == 1 && value[0] == '1';
        if (enabled)
            S4R_Log("net log on, timeGetTime %u", static_cast<uint32_t>(winapi::winmm::timeGetTime()));
    }
    return enabled != 0;
}

void NetLog::Trace(const char *text)
{
    if (Enabled())
        S4R_Log("net trace: %s", text);
}

void NetLog::Queued(uint32_t address, uint32_t header, const uint8_t *message, uint32_t length)
{
    if (Enabled())
        S4R_Log("net send to %s: seq %u kind 0x%X length %u ack %u", SAddressText(address).text, Sequence(header),
                MessageKind(message, length), length, AckWanted(header));
}

void NetLog::Wire(uint32_t address, uint32_t header, uint32_t bytes, int result)
{
    if (Enabled())
        S4R_Log("net wire to %s: seq %u bytes %u result %d", SAddressText(address).text, Sequence(header), bytes, result);
}

void NetLog::Received(uint32_t address, uint32_t header, const uint8_t *message, uint32_t length)
{
    if (Enabled())
        S4R_Log("net recv from %s: seq %u kind 0x%X length %u ack %u", SAddressText(address).text, Sequence(header),
                MessageKind(message, length), length, AckWanted(header));
}

void NetLog::Ack(const char *direction, uint32_t address, uint32_t header)
{
    if (Enabled())
        S4R_Log("net ack %s %s: seq %u", direction, SAddressText(address).text, Sequence(header));
}

void NetLog::Latency(uint32_t player, uint32_t milliseconds)
{
    if (Enabled())
        S4R_Log("net latency of player %u: %d ms", player, static_cast<int>(milliseconds));
}

void NetLog::Hold(HoldReason reason, int tick, int tickDue, uint32_t playerMask)
{
    static HoldReason lastReason = HoldReason::kNone;
    static int        lastTick;
    static uint32_t   lastMask;

    if (!Enabled() || (reason == lastReason && tick == lastTick && playerMask == lastMask))
        return;
    lastReason = reason;
    lastTick   = tick;
    lastMask   = playerMask;
    /* the normal wait between two ticks would fill the log */
    if (reason == HoldReason::kTickNotDue)
        return;
    S4R_Log("net tick %d held (due %d): %s, player mask 0x%X", tick, tickDue,
            reason == HoldReason::kPlayerMissing ? "waiting for players" : "channel 0 not empty", playerMask);
}

void NetLog::Frame(uint32_t millisecondsPerTick, int late, int ticksRun, int tick, int tickDue)
{
    static uint32_t since;
    static int      frames, ticks, maximumLate, minimumLate;

    if (!Enabled())
        return;
    if (frames == 0 || late > maximumLate)
        maximumLate = late;
    if (frames == 0 || late < minimumLate)
        minimumLate = late;
    frames++;
    ticks += ticksRun;

    const uint32_t now = winapi::winmm::timeGetTime();
    if (now - since < kFrameSummaryMilliseconds)
        return;
    S4R_Log("net frames %d ticks %d in %u ms, step %u, late %d..%d ms, tick %d due %d", frames, ticks,
            since ? now - since : 0, millisecondsPerTick, minimumLate, maximumLate, tick, tickDue);
    since  = now;
    frames = 0;
    ticks  = 0;
}
