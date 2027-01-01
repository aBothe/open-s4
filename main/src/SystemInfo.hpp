/* SystemInfo.hpp - functions of SystemInfo.cpp */
#pragma once

#include "msvc6.h"

/* SystemInfo.cpp: the system checks CheckSystem calls, the CPU detection (CPUID) and the trace of it */
bool     CC_CDECL S4R_CheckOS();                    /* 0x4e2d70 */
bool     CC_CDECL S4R_IsSupportedOS();              /* 0x4e2b60 */
bool     CC_CDECL S4R_CheckCPU();                   /* 0x4e2f80 */
bool     CC_CDECL S4R_CheckMemory();                /* 0x4e3080 */
bool     CC_CDECL S4R_CheckSystemStub();            /* 0x4e30d0 */
void     CC_CDECL S4R_TraceSystemInfo();            /* 0x4e2b90 */
uint16_t CC_CDECL S4R_CpuidSupported();             /* 0x4e36f0 */
uint32_t CC_CDECL S4R_CpuFeatures();                /* 0x4e3520 */
uint32_t *CC_CDECL S4R_CpuSpeed(uint32_t *out, int ms); /* 0x4e30e0 (cdecl; ret 0; returns out) */
void     CC_CDECL S4R_ShowFatalError(const char *text); /* 0x5824d0 */
