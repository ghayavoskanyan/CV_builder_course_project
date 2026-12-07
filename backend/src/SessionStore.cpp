#include "SessionStore.h"
#include "Crypto.h"
#include "Json.h"
#include "JsonFile.h"
#include "TimeUtil.h"

SessionStore::SessionStore(const std::string& dataDir, long long lifetimeSeconds)
    : path_(dataDir + "/sessions.json"), lifetime_(lifetimeSeconds) {
    load();
    purgeExpired();
}

void SessionStore::load() {
    sessions_.clear();
    Json root = JsonFile::read(path_);
    for (const auto& kv : root.at("sessions").items()) {
        sessions_[kv.first] = Entry{kv.second.at("userId").asString(), kv.second.at("expires").asInt()};
    }
}

void SessionStore::save() const {
    Json obj = Json::object();
    for (const auto& kv : sessions_) {
        Json e = Json::object();
        e.set("userId", kv.second.userId);
        e.set("expires", kv.second.expires);
        obj.set(kv.first, e);
    }
    Json root = Json::object();
    root.set("sessions", obj);
    JsonFile::writeAtomic(path_, root);
}

void SessionStore::purgeExpired() {
    const long long now = TimeUtil::nowSeconds();
    bool changed = false;
    for (auto it = sessions_.begin(); it != sessions_.end();) {
        if (it->second.expires <= now) { it = sessions_.erase(it); changed = true; }
        else ++it;
    }
    if (changed) save();
}

std::string SessionStore::create(const std::string& userId) {
    purgeExpired();
    const std::string token = Crypto::randomHex(32);
    sessions_[Crypto::sha256Hex(token)] = Entry{userId, TimeUtil::nowSeconds() + lifetime_};
    save();
    return token;
}

std::optional<std::string> SessionStore::validate(const std::string& token) {
    if (token.empty() || token.size() > 256) return std::nullopt;
    auto it = sessions_.find(Crypto::sha256Hex(token));
    if (it == sessions_.end()) return std::nullopt;
    if (it->second.expires <= TimeUtil::nowSeconds()) {
        sessions_.erase(it);
        save();
        return std::nullopt;
    }
    return it->second.userId;
}

void SessionStore::revoke(const std::string& token) {
    if (sessions_.erase(Crypto::sha256Hex(token)) > 0) save();
}
