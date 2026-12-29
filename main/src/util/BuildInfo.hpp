/* util/BuildInfo.hpp - the commit this build is made from (tools\gen_build_info.ps1). Only BuildInfo.cpp includes the
   generated header, so a new commit recompiles that one file. */
#ifndef S4R_UTIL_BUILDINFO_HPP
#define S4R_UTIL_BUILDINFO_HPP

namespace util {
struct BuildInfo {
    static const char *CommitHash();      /* short hash, "unknown" without git */
    static const char *CommitDate();
    static const char *CommitTimestamp();
};
}

#endif
