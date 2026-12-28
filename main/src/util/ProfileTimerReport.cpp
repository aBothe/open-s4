/**
 * @file ProfileTimerReport.cpp
 * @brief util::ProfileTimer: the elapsed time (0x59AF30) and the report text (0x59AF90); the stop hook (0x59AF10)
 * @details
 *   ElapsedMs picks the high-resolution counter when it agrees with GetTickCount within 1000 ms, else the tick count.
 *   The original keeps its x87 intermediate values at 80 bits and returns st(0); this returns double, so the last bit
 *   of the value can differ. The value is display only (the Debug.Profile* functions print it), which is accepted.
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "msvc6_crt.h"
#include "util/ProfileTimer.hpp"
#include "util/ProfileTimerReport.hpp"
#include "util/PerfTimer.hpp"

namespace util {

/* the milliseconds per tick of util::PerfTimer (0xA32CC8, set by the frequency setup) and the threshold 1000.0 (0x604F88) */

#define PROFILE_TICK_THRESHOLD  1000.0 /* 0x00604F88 */
/* the report buffer, 0x20 bytes at 0xA32CD0 (static, read by the callers as the text) */
#define PROFILE_REPORT_BUFFER   (reinterpret_cast<char *>(static_cast<uintptr_t>(EXE_ADDRESS(0x00A32CD0u))))

/* 0x59AF30 ElapsedMs (original listing, to its last ret):
 *   0059af30 sub esp, 8
 *   0059af33 mov eax, dword ptr [ecx + 8]
 *   0059af36 mov edx, dword ptr [ecx]
 *   0059af38 push esi
 *   0059af39 mov esi, dword ptr [ecx + 4]
 *   0059af3c sub eax, edx
 *   0059af3e mov edx, dword ptr [ecx + 0xc]
 *   0059af41 sbb edx, esi
 *   0059af43 mov dword ptr [esp + 4], eax
 *   0059af47 mov eax, dword ptr [ecx + 0x14]
 *   0059af4a mov dword ptr [esp + 8], edx
 *   0059af4e fild qword ptr [esp + 4]
 *   0059af52 mov edx, dword ptr [ecx + 0x10]
 *   0059af55 pop esi
 *   0059af56 sub eax, edx
 *   0059af58 fmul qword ptr [0xa32cc8]
 *   0059af5e mov dword ptr [esp], eax
 *   0059af62 fild dword ptr [esp]
 *   0059af66 fstp qword ptr [esp]
 *   0059af6a fld st(0)
 *   0059af6c fsub qword ptr [esp]
 *   0059af70 fcomp qword ptr [0x604f88]
 *   0059af76 fnstsw ax
 *   0059af78 test ah, 1
 *   0059af7b jne 0x59af83
 *   0059af7d fstp st(0)
 *   0059af7f fld qword ptr [esp]
 *   0059af83 add esp, 8
 *   0059af86 ret
 */
double ProfileTimer::ElapsedMs() const
{
    /* D: the counter difference, signed (fild qword); T: the tick difference, signed (fild dword) */
    const double scaled = static_cast<double>(static_cast<int64_t>(end - start)) * PerfTimer::MillisecondsPerTick();
    const double ticks = static_cast<double>(static_cast<int32_t>(endTick - startTick));
    /* st(0) = scaled - ticks; when it is below the threshold the scaled counter value is the result, else the tick count */
    if (scaled - ticks < PROFILE_TICK_THRESHOLD)
        return scaled;
    return ticks;
}

/* 0x59AF90 Report (original listing, to its last ret):
 *   0059af90 mov eax, dword ptr [esp + 4]
 *   0059af94 sub esp, 0x20
 *   0059af97 push esi
 *   0059af98 mov esi, dword ptr [esp + 0x2c]
 *   0059af9c push edi
 *   0059af9d mov edi, ecx
 *   0059af9f xor ecx, ecx
 *   0059afa1 test eax, eax
 *   0059afa3 sete cl
 *   0059afa6 xor edx, edx
 *   0059afa8 cmp esi, 3
 *   0059afab sete dl
 *   0059afae test edx, ecx
 *   0059afb0 je 0x59afe1
 *   0059afb2 mov ecx, edi
 *   0059afb4 call 0x59af30
 *   0059afb9 sub esp, 8
 *   0059afbc fstp qword ptr [esp]
 *   0059afbf push 0x666cf0 ; '%.3f'
 *   0059afc4 push 0x20
 *   0059afc6 push 0xa32cd0
 *   0059afcb call dword ptr [0x5c1770] ; MSVCRT.dll!_snprintf
 *   0059afd1 add esp, 0x14
 *   0059afd4 mov eax, 0xa32cd0
 *   0059afd9 pop edi
 *   0059afda pop esi
 *   0059afdb add esp, 0x20
 *   0059afde ret 8
 *   0059afe1 push esi
 *   0059afe2 mov esi, dword ptr [0x5c1770] ; MSVCRT.dll!_snprintf
 *   0059afe8 push eax
 *   0059afe9 push 0x666ce4 ; '%%%i.%if'
 *   0059afee lea eax, [esp + 0x14]
 *   0059aff2 push 0x20
 *   0059aff4 push eax
 *   0059aff5 call esi
 *   0059aff7 add esp, 0x14
 *   0059affa mov ecx, edi
 *   0059affc call 0x59af30
 *   0059b001 sub esp, 8
 *   0059b004 lea ecx, [esp + 0x10]
 *   0059b008 fstp qword ptr [esp]
 *   0059b00b push ecx
 *   0059b00c push 0x20
 *   0059b00e push 0xa32cd0
 *   0059b013 call esi
 *   0059b015 add esp, 0x14
 *   0059b018 mov eax, 0xa32cd0
 *   0059b01d pop edi
 *   0059b01e pop esi
 *   0059b01f add esp, 0x20
 *   0059b022 ret 8
 */
const char *ProfileTimer::Report(uint32_t first, uint32_t second)
{
    char *const out = PROFILE_REPORT_BUFFER;
    if (first == 0 && second == 3) {
        const double ms = ElapsedMs();
        crt_snprintf(out, 0x20, "%.3f", ms);
        return out;
    }
    /* the format "%<first>.<second>f" is built in the frame of the original (0x20 bytes), then used for the value */
    char format[0x20];
    crt_snprintf(format, sizeof format, "%%%i.%if", static_cast<int>(first), static_cast<int>(second));
    const double ms = ElapsedMs();
    crt_snprintf(out, 0x20, format, ms);
    return out;
}

} /* namespace util */

/* hook entry points (thiscall; the stop is a plain ret, the report ret 8, the elapsed value is returned in st(0)) */
void CC_THISCALL S4R_ProfileTimer_Start(util::ProfileTimer *self)
{
    self->Start();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_ProfileTimer_Stop(util::ProfileTimer *self)
{
    self->Stop();
    S4R_NO_TAIL_JUMP();
}

double CC_THISCALL S4R_ProfileTimer_ElapsedMs(util::ProfileTimer *self)
{
    const double result = self->ElapsedMs();
    S4R_NO_TAIL_JUMP();
    return result;
}

const char *CC_THISCALL S4R_ProfileTimer_Report(util::ProfileTimer *self, uint32_t first, uint32_t second)
{
    const char *const result = self->Report(first, second);
    S4R_NO_TAIL_JUMP();
    return result;
}
