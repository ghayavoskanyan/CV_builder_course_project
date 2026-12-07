#include "UserRepository.h"
#include "JsonFile.h"
#include "Json.h"
#include <algorithm>
#include <cctype>

namespace {
std::string lower(std::string v) {
    std::transform(v.begin(), v.end(), v.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return v;
}
}

UserRepository::UserRepository(const std::string& dataDir) : path_(dataDir + "/users.json") {
    load();
}

void UserRepository::load() {
    users_.clear();
    Json root = JsonFile::read(path_);
    for (const auto& u : root.at("users").elements()) {
        User user;
        user.id = u.at("id").asString();
        user.username = u.at("username").asString();
        user.email = u.at("email").asString();
        user.salt = u.at("salt").asString();
        user.passwordHash = u.at("passwordHash").asString();
        user.appearance = u.at("appearance").asString("light");
        user.createdAt = u.at("createdAt").asString();
        if (!user.id.empty()) users_.push_back(user);
    }
}

bool UserRepository::save() const {
    Json arr = Json::array();
    for (const auto& u : users_) {
        Json o = Json::object();
        o.set("id", u.id);
        o.set("username", u.username);
        o.set("email", u.email);
        o.set("salt", u.salt);
        o.set("passwordHash", u.passwordHash);
        o.set("appearance", u.appearance);
        o.set("createdAt", u.createdAt);
        arr.push(o);
    }
    Json root = Json::object();
    root.set("users", arr);
    return JsonFile::writeAtomic(path_, root);
}

std::optional<User> UserRepository::findById(const std::string& id) const {
    for (const auto& u : users_) if (u.id == id) return u;
    return std::nullopt;
}

std::optional<User> UserRepository::findByUsername(const std::string& username) const {
    const std::string key = lower(username);
    for (const auto& u : users_) if (lower(u.username) == key) return u;
    return std::nullopt;
}

std::optional<User> UserRepository::findByEmail(const std::string& email) const {
    const std::string key = lower(email);
    for (const auto& u : users_) if (lower(u.email) == key) return u;
    return std::nullopt;
}

bool UserRepository::add(const User& user) {
    users_.push_back(user);
    if (!save()) { users_.pop_back(); return false; }
    return true;
}

bool UserRepository::update(const User& user) {
    for (auto& u : users_) {
        if (u.id == user.id) {
            User old = u;
            u = user;
            if (!save()) { u = old; return false; }
            return true;
        }
    }
    return false;
}
