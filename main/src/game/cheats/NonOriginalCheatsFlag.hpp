/* game/cheats/NonOriginalCheatsFlag.hpp - not in the original: the build flag of the cheats the rebuild adds
   ("!holymoly", "!marcopolo", "!cornucopia", "!tugurium", "!god", "!manacopter"). The game's own ("!hjb", "!incubation2",
   "!win") are not affected. On by default; $env:S4R_DEFINES='-DS4R_NON_ORIGINAL_CHEATS=0' before build.cmd leaves them out.
   A file that tests the flag includes this header: an undefined macro would count as 0. */
#ifndef S4R_NONORIGINALCHEATSFLAG_HPP
#define S4R_NONORIGINALCHEATSFLAG_HPP

#ifndef S4R_NON_ORIGINAL_CHEATS
#define S4R_NON_ORIGINAL_CHEATS 1
#endif

#endif
