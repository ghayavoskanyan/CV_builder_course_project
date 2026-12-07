#ifndef CV_LIBRARY_SERVICE_H
#define CV_LIBRARY_SERVICE_H

#include <string>
#include "CVRepository.h"
#include "ServiceResult.h"

// Per-account CV library: create / list / open / edit / delete saved CVs.
// Every incoming document is validated and normalised through the
// Document model (JsonSerializer) before it is written to disk.
class CVLibraryService {
public:
    explicit CVLibraryService(const std::string& dataDir);

    ServiceResult list(const std::string& userId) const;
    ServiceResult get(const std::string& userId, const std::string& cvId) const;
    ServiceResult create(const std::string& userId, const Json& body);
    ServiceResult update(const std::string& userId, const std::string& cvId, const Json& body);
    ServiceResult remove(const std::string& userId, const std::string& cvId);

private:
    CVRepository repo_;

    static bool normalizeDocument(const Json& input, Json& normalized, std::string& fullName);
    static std::string cleanTitle(const std::string& title, const std::string& fallbackName);
};

#endif // CV_LIBRARY_SERVICE_H
