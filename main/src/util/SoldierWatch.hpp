/**
 * @file SoldierWatch.hpp
 * @brief TEST ONLY: debug watch (not part of the rebuild): logs the bytes of up to four soldiers that change from tick to tick.
 * @details
 *   TEST ONLY. Not a rebuilt game function and not a hook: it is called from CGameRun and CWarriorBehavior::Init,
 *   and it does nothing unless the environment variable S4REBUILD_WATCH=1 is set. CWarriorBehavior::Init registers the object it
 *   initialises (a soldier's warrior mixin); CGameRun calls SoldierWatchTick once per game tick. Each changed byte of the
 *   first 0x40 bytes is logged as "watch tick N obj X +0xOO old->new". Used to find the soldier's health field.
 */
#ifndef UTIL_SOLDIER_WATCH_HPP
#define UTIL_SOLDIER_WATCH_HPP

#include "msvc6.h"

namespace util {

void SoldierWatchRegister(const void *object);
void SoldierWatchTick();
bool SoldierWatchIsWatched(const void *object);

} /* namespace util */

#endif
