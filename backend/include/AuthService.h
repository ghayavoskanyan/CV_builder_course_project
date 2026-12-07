#ifndef AUTH_SERVICE_H
#define AUTH_SERVICE_H

#include <map>
#include <optional>
#include <string>
#include "ServiceResult.h"
#include "SessionStore.h"
#include "UserRepository.h"

// Sign up, log in, log out, token authentication and per-account
// preferences (light / dark appearance).
class AuthService {
public:
    explicit AuthService(const std::string& dataDir);

    ServiceResult signUp(const std::string& username, const std::string& email,
                         const std::string& password, const std::string& appearance);
    ServiceResult login(const std::string& identifier, const std::string& password);
    void logout(const std::string& token);

    // Returns the account that owns a valid session token.
    std::optional<User> authenticate(const std::string& token);

    ServiceResult setAppearance(const std::string& userId, const std::string& appearance);

    static Json userToJson(const User& user);

private:
    struct Attempts { int failures = 0; long long windowStart = 0; };

    UserRepository users_;
    SessionStore sessions_;
    std::map<std::string, Attempts> attempts_;

    bool isLockedOut(const std::string& key) const;
    void recordFailure(const std::string& key);
    static std::string normalizeAppearance(const std::string& value);
};

#endif // AUTH_SERVICE_H
