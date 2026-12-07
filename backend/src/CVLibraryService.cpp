#include "CVLibraryService.h"
#include "JsonSerializer.h"
#include "TemplateFactory.h"
#include <cctype>

namespace {
std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

Json summaryOf(const Json& cv) {
    const Json& doc = cv.at("document");
    Json s = Json::object();
    s.set("id", cv.at("id"));
    s.set("title", cv.at("title"));
    s.set("theme", cv.at("theme"));
    s.set("createdAt", cv.at("createdAt"));
    s.set("updatedAt", cv.at("updatedAt"));
    s.set("fullName", doc.at("fullName"));
    s.set("jobTitle", doc.at("jobTitle"));
    s.set("sectionCount", static_cast<long long>(doc.at("sections").size()));
    return s;
}
}

CVLibraryService::CVLibraryService(const std::string& dataDir) : repo_(dataDir) {}

bool CVLibraryService::normalizeDocument(const Json& input, Json& normalized, std::string& fullName) {
    if (!input.isObject()) return false;
    auto doc = JsonSerializer::documentFromJson(input.dump());
    if (!doc) return false;
    auto reparsed = Json::parse(JsonSerializer::documentToJson(*doc));
    if (!reparsed) return false;
    normalized = *reparsed;
    fullName = doc->getFullName();
    return true;
}

std::string CVLibraryService::cleanTitle(const std::string& title, const std::string& fallbackName) {
    std::string t = trim(title);
    if (t.empty()) t = fallbackName.empty() ? "Untitled CV" : fallbackName + " - CV";
    if (t.size() > 100) t.resize(100);
    return t;
}

ServiceResult CVLibraryService::list(const std::string& userId) const {
    Json arr = Json::array();
    const Json all = repo_.list(userId);
    for (const auto& cv : all.elements()) arr.push(summaryOf(cv));
    Json data = Json::object();
    data.set("cvs", arr);
    return ServiceResult::ok(data);
}

ServiceResult CVLibraryService::get(const std::string& userId, const std::string& cvId) const {
    auto cv = repo_.get(userId, cvId);
    if (!cv) return ServiceResult::fail(404, "CV not found.");
    Json data = Json::object();
    data.set("cv", *cv);
    return ServiceResult::ok(data);
}

ServiceResult CVLibraryService::create(const std::string& userId, const Json& body) {
    Json document;
    std::string fullName;
    if (!normalizeDocument(body.at("document"), document, fullName))
        return ServiceResult::fail(400, "Invalid or missing 'document'.");

    std::string theme = body.at("theme").asString("classic");
    if (!TemplateFactory::isValidTheme(theme)) theme = "classic";

    auto record = repo_.create(userId, cleanTitle(body.at("title").asString(), fullName), theme, document);
    if (!record) return ServiceResult::fail(507, "Could not save the CV (storage error or the 100 CV limit was reached).");

    Json data = Json::object();
    data.set("cv", *record);
    return ServiceResult::ok(data, 201);
}

ServiceResult CVLibraryService::update(const std::string& userId, const std::string& cvId, const Json& body) {
    Json document;
    std::string fullName;
    if (!normalizeDocument(body.at("document"), document, fullName))
        return ServiceResult::fail(400, "Invalid or missing 'document'.");

    std::string theme = body.at("theme").asString("classic");
    if (!TemplateFactory::isValidTheme(theme)) theme = "classic";

    auto record = repo_.update(userId, cvId, cleanTitle(body.at("title").asString(), fullName), theme, document);
    if (!record) return ServiceResult::fail(404, "CV not found.");

    Json data = Json::object();
    data.set("cv", *record);
    return ServiceResult::ok(data);
}

ServiceResult CVLibraryService::remove(const std::string& userId, const std::string& cvId) {
    if (!repo_.remove(userId, cvId)) return ServiceResult::fail(404, "CV not found.");
    return ServiceResult::ok();
}
