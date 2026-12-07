#ifndef API_CONTROLLER_H
#define API_CONTROLLER_H

#include <optional>
#include <string>
#include "AuthService.h"
#include "CVLibraryService.h"
#include "CVService.h"
#include "HttpServer.h"
#include "Json.h"

// Facade/Controller for the JSON API. Translates HTTP requests into
// service calls and service results back into JSON responses. It is the
// ONLY thing the frontend talks to, and JSON is the only format used.
//
//   Public:  GET  /api/health          GET  /api/themes
//            POST /api/auth/signup     POST /api/auth/login
//            POST /api/preview         POST /api/export
//   Account: POST /api/auth/logout     GET  /api/auth/me
//            PUT  /api/me/preferences
//            GET/POST /api/cvs         POST /api/cvs/import
//            GET/PUT/DELETE /api/cvs/{id}
class ApiController {
public:
    explicit ApiController(const std::string& dataDir = "data");

    HttpResponse handleRequest(const HttpRequest& request);
    void startServer(int port);

private:
    CVService service_;
    AuthService auth_;
    CVLibraryService library_;

    // Route handlers
    HttpResponse handleThemes() const;
    HttpResponse handleExport(const Json& body) const;
    HttpResponse handlePreview(const Json& body) const;
    HttpResponse handleImport(const Json& body) const;

    // Helpers
    static HttpResponse json(int status, const std::string& body);
    static HttpResponse fromResult(const ServiceResult& result);
    static HttpResponse error(int status, const std::string& message);
    static std::string bearerToken(const HttpRequest& request);
    std::optional<User> authenticate(const HttpRequest& request);
};

#endif // API_CONTROLLER_H
