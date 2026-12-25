/*
 * CGameHostRecordTest.hpp - hook entry of the list-B record test (0x57BD70), see CGameHostRecordTest.cpp.
 */
#pragma once
#include "s4.h"

extern "C" bool CC_THISCALL S4R_CGameHost_RecordTest(void *self, const uint8_t *record);
