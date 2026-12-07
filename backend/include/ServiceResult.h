#ifndef SERVICE_RESULT_H
#define SERVICE_RESULT_H

#include <string>
#include "Json.h"

// Uniform outcome of an application-service call: success flag, the
// HTTP status the controller should answer with, and a JSON payload.
struct ServiceResult {
    bool success = false;
    int status = 500;
    std::string message;
    Json data = Json::object();

    static ServiceResult ok(Json data = Json::object(), int status = 200) {
        ServiceResult r; r.success = true; r.status = status; r.data = std::move(data); return r;
    }
    static ServiceResult fail(int status, const std::string& message) {
        ServiceResult r; r.success = false; r.status = status; r.message = message; return r;
    }
};

#endif // SERVICE_RESULT_H
