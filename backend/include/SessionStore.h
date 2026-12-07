#ifndef SESSION_STORE_H
#define SESSION_STORE_H

#include <map>
#include <optional>
#include <string>

// Login sessions persisted in <dataDir>/sessions.json. Only a SHA-256
// hash of each token is stored, so a leaked file cannot be used to log in.
// Sessions survive a server restart / computer shutdown until they expire.
class SessionStore {
public:
    explicit SessionStore(const std::string& dataDir, long long lifetimeSeconds = 30LL * 24 * 3600);

    // Creates a session and returns the secret token (shown only once).
    std::string create(const std::string& userId);
    // Returns the user id for a valid, non-expired token.
    std::optional<std::string> validate(const std::string& token);
    void revoke(const std::string& token);

private:
    struct Entry { std::string userId; long long expires; };

    std::string path_;
    long long lifetime_;
    std::map<std::string, Entry> sessions_;   // key = sha256(token)

    void load();
    void save() const;
    void purgeExpired();
};

#endif // SESSION_STORE_H
