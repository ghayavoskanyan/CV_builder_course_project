#ifndef CV_IMPORTER_H
#define CV_IMPORTER_H

#include <optional>
#include <string>
#include "Document.h"

// Turns a CV file uploaded by the user into a Document that can be
// edited. Supported inputs:
//   * .json  - a CV exported from this application (or {"document":{...}})
//   * .txt / .md / plain text - parsed heuristically (headings such as
//     "Experience", "Education", "Skills", "Projects", ...) using the
//     DocumentBuilder.
class CVImporter {
public:
    struct Result {
        bool success = false;
        std::string message;
        std::optional<Document> document;
    };

    static Result import(const std::string& filename, const std::string& content);

private:
    static Result importJson(const std::string& content);
    static Result importText(const std::string& content);
};

#endif // CV_IMPORTER_H
