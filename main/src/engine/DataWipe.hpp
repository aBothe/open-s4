#ifndef ENGINE_DATA_WIPE_HPP
#define ENGINE_DATA_WIPE_HPP

namespace engine {

/**
 * @brief The data wipe test (S4REBUILD_DATAWIPE, docs/independence.md): the pages of the exe's writable data are made
 * unusable again every few milliseconds; the access that faults is logged ("DATA" lines) and the page is opened until
 * the next round, so the report is a sample: run all the tests.
 *
 * A system call whose buffer lies in a closed page fails instead of faulting, so it does not show in the report.
 */
class DataWipe {
public:
    /* starts the wipe if S4REBUILD_DATAWIPE asks for it (its value: the milliseconds between two rounds) */
    static void StartIfRequested();
};

} // namespace engine

#endif
