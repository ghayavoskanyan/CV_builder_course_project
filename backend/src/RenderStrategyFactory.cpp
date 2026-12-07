#include "RenderStrategyFactory.h"
#include "HTMLRenderStrategy.h"
#include "PDFRenderStrategy.h"
#include "JSONRenderStrategy.h"
#include <algorithm>
#include <cctype>

namespace {
std::string lower(std::string v) {
    std::transform(v.begin(), v.end(), v.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return v;
}
}

std::shared_ptr<RenderStrategy> RenderStrategyFactory::create(const std::string& format) {
    const std::string f = lower(format);
    if (f == "html") return std::make_shared<HTMLRenderStrategy>();
    if (f == "pdf")  return std::make_shared<PDFRenderStrategy>();
    if (f == "json") return std::make_shared<JSONRenderStrategy>();
    return nullptr;
}

bool RenderStrategyFactory::isValidFormat(const std::string& format) {
    const std::string f = lower(format);
    return f == "html" || f == "pdf" || f == "json";
}

std::string RenderStrategyFactory::mimeTypeFor(const std::string& format) {
    const std::string f = lower(format);
    if (f == "html") return "text/html";
    if (f == "pdf")  return "application/pdf";
    return "application/json";
}
