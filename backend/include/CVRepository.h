#ifndef CV_REPOSITORY_H
#define CV_REPOSITORY_H

#include <optional>
#include <string>
#include "Json.h"

// Saved CVs, one JSON file per account: <dataDir>/cvs/<userId>.json
//
//   { "cvs": [ { "id", "title", "theme", "createdAt", "updatedAt",
//                "document": { ...Document JSON... } } ] }
class CVRepository {
public:
    static constexpr std::size_t kMaxCvsPerUser = 100;

    explicit CVRepository(const std::string& dataDir);

    Json list(const std::string& userId) const;                       // array of full records
    std::optional<Json> get(const std::string& userId, const std::string& cvId) const;
    std::optional<Json> create(const std::string& userId, const std::string& title,
                               const std::string& theme, const Json& document);
    std::optional<Json> update(const std::string& userId, const std::string& cvId,
                               const std::string& title, const std::string& theme,
                               const Json& document);
    bool remove(const std::string& userId, const std::string& cvId);

private:
    std::string dir_;

    std::string fileFor(const std::string& userId) const;
    static bool safeId(const std::string& id);
};

#endif // CV_REPOSITORY_H
