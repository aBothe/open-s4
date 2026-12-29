#include "util/BuildInfo.hpp"

/* the fallback is for checks without the build's include path */
#if __has_include("BuildInfo.generated.hpp")
#include "BuildInfo.generated.hpp"
#else
#define S4R_COMMIT_HASH      "unknown"
#define S4R_COMMIT_DATE      ""
#define S4R_COMMIT_TIMESTAMP ""
#endif

const char *util::BuildInfo::CommitHash() { return S4R_COMMIT_HASH; }
const char *util::BuildInfo::CommitDate() { return S4R_COMMIT_DATE; }
const char *util::BuildInfo::CommitTimestamp() { return S4R_COMMIT_TIMESTAMP; }
