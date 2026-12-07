#include "JsonFile.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>

namespace fs = std::filesystem;

namespace JsonFile {

bool ensureDirectory(const std::string& path) {
    std::error_code ec;
    fs::create_directories(path, ec);
    return !ec;
}

Json read(const std::string& path) {
    std::ifstream in(path, std::ios::in | std::ios::binary);
    if (!in.is_open()) return Json();
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto parsed = Json::parse(text);
    return parsed ? *parsed : Json();
}

bool writeAtomic(const std::string& path, const Json& value) {
    std::error_code ec;
    fs::path target(path);
    if (target.has_parent_path()) fs::create_directories(target.parent_path(), ec);

    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!out.is_open()) return false;
        out << value.dump();
        out.flush();
        if (!out.good()) return false;
    }
    // rename() does not overwrite on Windows via std::rename; use filesystem.
    fs::rename(tmp, target, ec);
    if (ec) {
        // Fallback for platforms where rename over an existing file fails.
        fs::remove(target, ec);
        ec.clear();
        fs::rename(tmp, target, ec);
        if (ec) return false;
    }
    return true;
}

} // namespace JsonFile
