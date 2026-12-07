#include "JSONRenderStrategy.h"
#include "JsonSerializer.h"
#include <fstream>

std::string JSONRenderStrategy::render(const Document& document, const ThemeConfig&) const {
    return JsonSerializer::documentToJson(document);
}

bool JSONRenderStrategy::save(const std::string& renderedContent, const std::string& filepath) const {
    std::ofstream out(filepath, std::ios::out | std::ios::binary);
    if (!out.is_open()) return false;
    out << renderedContent;
    return out.good();
}

std::string JSONRenderStrategy::getFileExtension() const { return ".json"; }
std::string JSONRenderStrategy::getStrategyName() const { return "JSON"; }
