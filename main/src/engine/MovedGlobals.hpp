#pragma once

namespace engine {

/* Globals of the exe that are variables of the rebuild now (tools/movable.py picks them, docs/independence.md). The scan
   behind them cannot see every access, so their old places are looked at when the game closes. */
class MovedGlobals {
public:
    /* test switch S4REBUILD_WATCHMOVED=1, on the thread that runs the game: a processor read and write watchpoint on each old
       place, which logs the first access however short-lived. Four watchpoints exist, so at most four places. */
    static void Watch();
};

} // namespace engine
