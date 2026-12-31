/* struct tm of MSVCRT.DLL */
#ifndef S4R_MSVCTM_HPP
#define S4R_MSVCTM_HPP

namespace msvc6 {

struct MsvcTm { int sec, min, hour, mday, mon, year, wday, yday, isdst; };

} // namespace msvc6

#endif /* S4R_MSVCTM_HPP */
