#include "AuthService.h"
#include "Crypto.h"
#include "TimeUtil.h"
#include <algorithm>
#include <cctype>

namespace {

constexpr int kMaxFailures = 5;
constexpr long long kLockoutWindowSeconds = 300;

std::string lower(std::string v) {
    std::transform(v.begin(), v.end(), v.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return v;
}

std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

bool validUsername(const std::string& u) {
    if (u.size() < 3 || u.size() > 32) return false;
    for (char c : u) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '.' && c != '-') return false;
    }
    return true;
}

bool validEmail(const std::string& e) {
    if (e.size() < 5 || e.size() > 120) return false;
    const auto at = e.find('@');
    if (at == std::string::npos || at == 0 || e.find('@', at + 1) != std::string::npos) return false;
    const auto dot = e.find('.', at);
    if (dot == std::string::npos || dot == at + 1 || dot + 1 >= e.size()) return false;
    for (char c : e) if (std::isspace(static_cast<unsigned char>(c))) return false;
    return true;
}

} // namespace

AuthService::AuthService(const std::string& dataDir) : users_(dataDir), sessions_(dataDir) {}

std::string AuthService::normalizeAppearance(const std::string& value) {
    return lower(value) == "dark" ? "dark" : "light";
}

Json AuthService::userToJson(const User& user) {
    Json o = Json::object();
    o.set("id", user.id);
    o.set("username", user.username);
    o.set("email", user.email);
    o.set("appearance", user.appearance);
    o.set("createdAt", user.createdAt);
    return o;
}

bool AuthService::isLockedOut(const std::string& key) const {
    auto it = attempts_.find(key);
    if (it == attempts_.end()) return false;
    if (TimeUtil::nowSeconds() - it->second.windowStart > kLockoutWindowSeconds) return false;
    return it->second.failures >= kMaxFailures;
}

void AuthService::recordFailure(const std::string& key) {
    Attempts& a = attempts_[key];
    const long long now = TimeUtil::nowSeconds();
    if (now - a.windowStart > kLockoutWindowSeconds) { a.failures = 0; a.windowStart = now; }
    ++a.failures;
}

ServiceResult AuthService::signUp(const std::string& usernameIn, const std::string& emailIn,
                                  const std::string& password, const std::string& appearance) {
    const std::string username = trim(usernameIn);
    const std::string email = trim(emailIn);

    if (!validUsername(username))
        return ServiceResult::fail(400, "Username must be 3-32 characters: letters, digits, '_', '.' or '-'.");
    if (!validEmail(email))
        return ServiceResult::fail(400, "Please enter a valid email address.");
    if (password.size() < 8)
        return ServiceResult::fail(400, "Password must be at least 8 characters long.");
    if (password.size() > 200)
        return ServiceResult::fail(400, "Password is too long.");
    if (users_.findByUsername(username))
        return ServiceResult::fail(409, "That username is already taken.");
    if (users_.findByEmail(email))
        return ServiceResult::fail(409, "An account with that email already exists.");

    User user;
    user.id = Crypto::randomHex(8);
    user.username = username;
    user.email = email;
    user.salt = Crypto::randomHex(16);
    user.passwordHash = Crypto::hashPassword(password, user.salt);
    user.appearance = normalizeAppearance(appearance);
    user.createdAt = TimeUtil::nowIso();

    if (!users_.add(user))
        return ServiceResult::fail(500, "Could not save the new account.");

    Json data = Json::object();
    data.set("token", sessions_.create(user.id));
    data.set("user", userToJson(user));
    return ServiceResult::ok(data, 201);
}

ServiceResult AuthService::login(const std::string& identifierIn, const std::string& password) {
    const std::string identifier = trim(identifierIn);
    const std::string key = lower(identifier);

    if (identifier.empty() || password.empty())
        return ServiceResult::fail(400, "Enter your username (or email) and password.");
    if (isLockedOut(key))
        return ServiceResult::fail(429, "Too many failed attempts. Please wait a few minutes and try again.");

    std::optional<User> user = identifier.find('@') != std::string::npos
                                   ? users_.findByEmail(identifier)
                                   : users_.findByUsername(identifier);

    // Hash even for unknown users so response time does not reveal which accounts exist.
    const std::string salt = user ? user->salt : std::string("0000000000000000");
    const std::string candidate = Crypto::hashPassword(password, salt);

    if (!user || !Crypto::constantTimeEquals(candidate, user->passwordHash)) {
        recordFailure(key);
        return ServiceResult::fail(401, "Incorrect username/email or password.");
    }

    attempts_.erase(key);
    Json data = Json::object();
    data.set("token", sessions_.create(user->id));
    data.set("user", userToJson(*user));
    return ServiceResult::ok(data);
}

void AuthService::logout(const std::string& token) {
    sessions_.revoke(token);
}

std::optional<User> AuthService::authenticate(const std::string& token) {
    auto userId = sessions_.validate(token);
    if (!userId) return std::nullopt;
    return users_.findById(*userId);
}

ServiceResult AuthService::setAppearance(const std::string& userId, const std::string& appearance) {
    auto user = users_.findById(userId);
    if (!user) return ServiceResult::fail(404, "Account not found.");
    user->appearance = normalizeAppearance(appearance);
    if (!users_.update(*user)) return ServiceResult::fail(500, "Could not save preferences.");
    Json data = Json::object();
    data.set("user", userToJson(*user));
    return ServiceResult::ok(data);
}
