#include "ApiController.h"
#include "CVImporter.h"
#include "JsonSerializer.h"
#include <iostream>

namespace {

constexpr const char* kCvPrefix = "/api/cvs/";

bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }

} // namespace

ApiController::ApiController(const std::string& dataDir)
    : auth_(dataDir), library_(dataDir) {}

HttpResponse ApiController::json(int status, const std::string& body) {
    HttpResponse response;
    response.statusCode = status;
    response.body = body;
    return response;
}

HttpResponse ApiController::error(int status, const std::string& message) {
    return json(status, JsonSerializer::buildErrorResponse(message));
}

HttpResponse ApiController::fromResult(const ServiceResult& result) {
    if (!result.success) {
        return error(result.status, result.message);
    }
    Json body = result.data;
    if (!body.isObject()) body = Json::object();
    body.set("success", true);
    return json(result.status, body.dump());
}

std::string ApiController::bearerToken(const HttpRequest& request) {
    auto it = request.headers.find("authorization");
    if (it == request.headers.end()) return "";
    const std::string& v = it->second;
    const std::string prefix = "Bearer ";
    if (v.size() <= prefix.size() || v.compare(0, prefix.size(), prefix) != 0) return "";
    return v.substr(prefix.size());
}

std::optional<User> ApiController::authenticate(const HttpRequest& request) {
    const std::string token = bearerToken(request);
    if (token.empty()) return std::nullopt;
    return auth_.authenticate(token);
}

HttpResponse ApiController::handleThemes() const {
    return json(200, service_.themesToJson());
}

HttpResponse ApiController::handleExport(const Json& body) const {
    if (!body.at("document").isObject()) return error(400, "Missing 'document' field.");

    auto documentOpt = JsonSerializer::documentFromJson(body.at("document").dump());
    if (!documentOpt) return error(400, "Invalid document JSON.");

    const std::string theme = body.at("theme").asString();
    const std::string format = body.at("format").asString();
    if (theme.empty() || format.empty()) return error(400, "Missing 'theme' or 'format'.");

    CVService::ExportResult result = service_.exportDocument(*documentOpt, theme, format);
    if (!result.success) return error(400, result.message);

    Json out = Json::object();
    out.set("success", true);
    out.set("filename", result.filename);
    out.set("mimeType", result.mimeType);
    if (!result.content.empty()) out.set("content", result.content);
    if (!result.contentBase64.empty()) out.set("contentBase64", result.contentBase64);
    return json(200, out.dump());
}

HttpResponse ApiController::handlePreview(const Json& body) const {
    if (!body.at("document").isObject()) return error(400, "Missing 'document' field.");

    auto documentOpt = JsonSerializer::documentFromJson(body.at("document").dump());
    if (!documentOpt) return error(400, "Invalid document JSON.");

    const std::string theme = body.at("theme").asString();
    if (theme.empty()) return error(400, "Missing 'theme'.");

    CVService::ExportResult result = service_.previewDocument(*documentOpt, theme);
    if (!result.success) return error(400, result.message);

    Json out = Json::object();
    out.set("success", true);
    out.set("html", result.content);
    return json(200, out.dump());
}

HttpResponse ApiController::handleImport(const Json& body) const {
    const std::string content = body.at("content").asString();
    const std::string filename = body.at("filename").asString();
    CVImporter::Result result = CVImporter::import(filename, content);
    if (!result.success || !result.document) return error(400, result.message);

    Json out = Json::object();
    out.set("success", true);
    auto parsed = Json::parse(JsonSerializer::documentToJson(*result.document));
    out.set("document", parsed ? *parsed : Json());
    return json(200, out.dump());
}

HttpResponse ApiController::handleRequest(const HttpRequest& request) {
    if (request.method == "OPTIONS") {
        return json(204, "");
    }

    const std::string& path = request.path;
    const std::string& method = request.method;

    // Parse the JSON body once for every method that carries one.
    Json body = Json::object();
    if (method == "POST" || method == "PUT") {
        if (!request.body.empty()) {
            auto parsed = Json::parse(request.body);
            if (!parsed || !parsed->isObject()) return error(400, "Request body must be a JSON object.");
            body = *parsed;
        }
    }

    // ---------- public endpoints ----------
    if (method == "GET" && path == "/api/health") return json(200, "{\"success\":true,\"status\":\"ok\"}");
    if (method == "GET" && path == "/api/themes") return handleThemes();
    if (method == "POST" && path == "/api/preview") return handlePreview(body);
    if (method == "POST" && path == "/api/export") return handleExport(body);

    if (method == "POST" && path == "/api/auth/signup") {
        return fromResult(auth_.signUp(body.at("username").asString(), body.at("email").asString(),
                                       body.at("password").asString(), body.at("appearance").asString()));
    }
    if (method == "POST" && path == "/api/auth/login") {
        return fromResult(auth_.login(body.at("identifier").asString(), body.at("password").asString()));
    }

    // ---------- everything below needs a valid session ----------
    if (!startsWith(path, "/api/auth/") && !startsWith(path, "/api/me/") && !startsWith(path, "/api/cvs")) {
        return error(404, "Endpoint not found.");
    }

    auto user = authenticate(request);
    if (!user) return error(401, "Please log in to continue.");

    if (path == "/api/auth/logout" && method == "POST") {
        auth_.logout(bearerToken(request));
        return json(200, "{\"success\":true}");
    }
    if (path == "/api/auth/me" && method == "GET") {
        Json out = Json::object();
        out.set("success", true);
        out.set("user", AuthService::userToJson(*user));
        return json(200, out.dump());
    }
    if (path == "/api/me/preferences" && method == "PUT") {
        return fromResult(auth_.setAppearance(user->id, body.at("appearance").asString()));
    }

    if (path == "/api/cvs" && method == "GET") return fromResult(library_.list(user->id));
    if (path == "/api/cvs" && method == "POST") return fromResult(library_.create(user->id, body));
    if (path == "/api/cvs/import" && method == "POST") return handleImport(body);

    if (startsWith(path, kCvPrefix)) {
        const std::string id = path.substr(std::string(kCvPrefix).size());
        if (id.empty() || id.find('/') != std::string::npos) return error(404, "Endpoint not found.");
        if (method == "GET")    return fromResult(library_.get(user->id, id));
        if (method == "PUT")    return fromResult(library_.update(user->id, id, body));
        if (method == "DELETE") return fromResult(library_.remove(user->id, id));
        return error(405, "Method not allowed.");
    }

    return error(404, "Endpoint not found.");
}

void ApiController::startServer(int port) {
    HttpServer server(port);
    server.setHandler([this](const HttpRequest& request) {
        return handleRequest(request);
    });
    server.run();
}
