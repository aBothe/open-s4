#pragma once

namespace engine {

/* Globals of the exe that are variables of the rebuild now (tools/movable.py picks them, docs/independence.md). The scan
   behind them cannot see every access, so a move is run with S4REBUILD_WATCHMOVED=1. */
class MovedGlobals {
public:
    /* test switch S4REBUILD_WATCHMOVED=1, on the thread that runs the game: a processor read and write watchpoint on each old
       single variable, which logs the first access however short-lived (four watchpoints exist), and a fill byte over the old
       place of every moved structure, which Check() looks at */
    static void Watch();

    /* logs, once per structure, when something wrote into its old place; nothing without the test switch. Called every tick. */
    static void Check();
};

} // namespace engine
