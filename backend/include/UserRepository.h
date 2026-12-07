#ifndef USER_REPOSITORY_H
#define USER_REPOSITORY_H

#include <optional>
#include <string>
#include <vector>

struct User {
    std::string id;
    std::string username;
    std::string email;
    std::string salt;
    std::string passwordHash;
    std::string appearance = "light";   // "light" | "dark"
    std::string createdAt;
};

// Stores user accounts in <dataDir>/users.json.
class UserRepository {
public:
    explicit UserRepository(const std::string& dataDir);

    std::optional<User> findById(const std::string& id) const;
    std::optional<User> findByUsername(const std::string& username) const;  // case-insensitive
    std::optional<User> findByEmail(const std::string& email) const;        // case-insensitive
    bool add(const User& user);
    bool update(const User& user);

private:
    std::string path_;
    std::vector<User> users_;

    void load();
    bool save() const;
};

#endif // USER_REPOSITORY_H
