#include "TimeUtil.h"
#include <chrono>
#include <ctime>

namespace TimeUtil {

long long nowSeconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(
               std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string isoUtc(long long seconds) {
    std::time_t t = static_cast<std::time_t>(seconds);
    std::tm tmv{};
#ifdef _WIN32
    gmtime_s(&tmv, &t);
#else
    gmtime_r(&t, &tmv);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tmv);
    return buf;
}

std::string nowIso() { return isoUtc(nowSeconds()); }

} // namespace TimeUtil
