#include "CVRepository.h"
#include "Crypto.h"
#include "JsonFile.h"
#include "TimeUtil.h"
#include <cctype>

CVRepository::CVRepository(const std::string& dataDir) : dir_(dataDir + "/cvs") {
    JsonFile::ensureDirectory(dir_);
}

bool CVRepository::safeId(const std::string& id) {
    if (id.empty() || id.size() > 64) return false;
    for (char c : id) if (!std::isalnum(static_cast<unsigned char>(c))) return false;
    return true;
}

std::string CVRepository::fileFor(const std::string& userId) const {
    return dir_ + "/" + userId + ".json";
}

Json CVRepository::list(const std::string& userId) const {
    if (!safeId(userId)) return Json::array();
    Json root = JsonFile::read(fileFor(userId));
    Json out = Json::array();
    for (const auto& cv : root.at("cvs").elements()) out.push(cv);
    return out;
}

std::optional<Json> CVRepository::get(const std::string& userId, const std::string& cvId) const {
    const Json all = list(userId);
    for (const auto& cv : all.elements()) {
        if (cv.at("id").asString() == cvId) return cv;
    }
    return std::nullopt;
}

std::optional<Json> CVRepository::create(const std::string& userId, const std::string& title,
                                         const std::string& theme, const Json& document) {
    if (!safeId(userId)) return std::nullopt;
    Json all = list(userId);
    if (all.size() >= kMaxCvsPerUser) return std::nullopt;

    Json record = Json::object();
    record.set("id", Crypto::randomHex(8));
    record.set("title", title);
    record.set("theme", theme);
    record.set("createdAt", TimeUtil::nowIso());
    record.set("updatedAt", TimeUtil::nowIso());
    record.set("document", document);
    all.push(record);

    Json root = Json::object();
    root.set("cvs", all);
    if (!JsonFile::writeAtomic(fileFor(userId), root)) return std::nullopt;
    return record;
}

std::optional<Json> CVRepository::update(const std::string& userId, const std::string& cvId,
                                         const std::string& title, const std::string& theme,
                                         const Json& document) {
    if (!safeId(userId)) return std::nullopt;
    Json all = list(userId);
    Json rebuilt = Json::array();
    std::optional<Json> updated;
    for (const auto& cv : all.elements()) {
        if (cv.at("id").asString() == cvId) {
            Json record = cv;
            record.set("title", title);
            record.set("theme", theme);
            record.set("updatedAt", TimeUtil::nowIso());
            record.set("document", document);
            rebuilt.push(record);
            updated = record;
        } else {
            rebuilt.push(cv);
        }
    }
    if (!updated) return std::nullopt;
    Json root = Json::object();
    root.set("cvs", rebuilt);
    if (!JsonFile::writeAtomic(fileFor(userId), root)) return std::nullopt;
    return updated;
}

bool CVRepository::remove(const std::string& userId, const std::string& cvId) {
    if (!safeId(userId)) return false;
    Json all = list(userId);
    Json rebuilt = Json::array();
    bool found = false;
    for (const auto& cv : all.elements()) {
        if (cv.at("id").asString() == cvId) found = true;
        else rebuilt.push(cv);
    }
    if (!found) return false;
    Json root = Json::object();
    root.set("cvs", rebuilt);
    return JsonFile::writeAtomic(fileFor(userId), root);
}
