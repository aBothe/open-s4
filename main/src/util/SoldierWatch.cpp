/**
 * @file SoldierWatch.cpp
 * @brief TEST ONLY: debug watch (see SoldierWatch.hpp): logs the changed bytes of up to four registered soldier objects.
 *        Active only with S4REBUILD_WATCH=1; keep it out of milestone commits.
 */
#include "msvc6.h"
#include "util/SoldierWatch.hpp"
#include "util/Log.hpp"

namespace util {

namespace {

const int    kMaxWatched = 4;
const int    kWatchBytes = 0x40;
const size_t kKindOffset = 0x0A; /* ObjectBase::kind (ObjectKind byte) */

const uint8_t *g_watched[kMaxWatched];
uint8_t        g_last[kMaxWatched][kWatchBytes];
int            g_count = 0;
int            g_enabled = -1; /* -1 not read yet, 0 off, 1 on */
unsigned       g_tick = 0;

bool Enabled()
{
    if (g_enabled < 0) {
        char v[8] = "";
        g_enabled = (GetEnvironmentVariableA("S4REBUILD_WATCH", v, sizeof v) && v[0] == '1') ? 1 : 0;
    }
    return g_enabled == 1;
}

} /* namespace */

void SoldierWatchRegister(const void *object)
{
    if (!Enabled() || object == 0 || g_count >= kMaxWatched)
        return;
    for (int i = 0; i < g_count; i++)
        if (g_watched[i] == object)
            return;
    const uint8_t *bytes = (const uint8_t *)object;
    g_watched[g_count] = bytes;
    for (int b = 0; b < kWatchBytes; b++)
        g_last[g_count][b] = bytes[b];
    S4R_Log("watch register obj %p kind %02x", object, bytes[kKindOffset]);
    g_count++;
}

void SoldierWatchTick()
{
    if (!Enabled() || g_count == 0)
        return;
    g_tick++;
    for (int i = 0; i < g_count; i++) {
        const uint8_t *bytes = g_watched[i];
        for (int b = 0; b < kWatchBytes; b++) {
            if (bytes[b] != g_last[i][b]) {
                S4R_Log("watch tick %u obj %p +0x%02X %02x->%02x", g_tick, (const void *)bytes, b,
                        g_last[i][b], bytes[b]);
                g_last[i][b] = bytes[b];
            }
        }
    }
}

bool SoldierWatchIsWatched(const void *object)
{
    if (!Enabled())
        return false;
    for (int i = 0; i < g_count; i++)
        if (g_watched[i] == object)
            return true;
    return false;
}

} /* namespace util */
