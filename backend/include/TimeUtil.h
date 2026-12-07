#ifndef TIME_UTIL_H
#define TIME_UTIL_H

#include <string>

namespace TimeUtil {
long long nowSeconds();               // Unix time
std::string isoUtc(long long seconds); // e.g. 2025-01-31T14:05:09Z
std::string nowIso();
}

#endif // TIME_UTIL_H
