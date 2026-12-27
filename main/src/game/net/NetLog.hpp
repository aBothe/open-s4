/* game/net/NetLog.hpp - not part of the original: the network log of a multiplayer session, written to S4Rebuild.log when
 * S4REBUILD_NETLOG=1. Every line starts with "net". The game's own traces (S4R_Trace, S4R_TraceLevel) go there too. */
#ifndef S4R_NETLOG_HPP
#define S4R_NETLOG_HPP

#include <stdint.h>

namespace game::net {

class NetLog {
public:
    /* why CGameHost::TickReady answered false */
    enum class HoldReason : uint8_t { kNone, kTickNotDue, kPlayerMissing, kChannelNotEmpty };

    static bool Enabled();

    static void Trace(const char *text);
    /* a packet as CSimpleNet::SendPacket takes it: the kind is the first word of the message before packing */
    static void Queued(uint32_t address, uint32_t header, const uint8_t *message, uint32_t length);
    /* a datagram on the wire (CSimpleNet::SendRecordTo): a sequence that shows up again is a resend */
    static void Wire(uint32_t address, uint32_t header, uint32_t bytes, int result);
    static void Received(uint32_t address, uint32_t header, const uint8_t *message, uint32_t length);
    static void Ack(const char *direction, uint32_t address, uint32_t header);
    static void Latency(uint32_t player, uint32_t milliseconds);
    /* a line only when the reason, the tick or the mask differ from the last call */
    static void Hold(HoldReason reason, int tick, int tickDue, uint32_t playerMask);
    /* called once per frame of a running game; writes one summary line per second */
    static void Frame(uint32_t millisecondsPerTick, int late, int ticksRun, int tick, int tickDue);
};

} // namespace game::net

#endif
