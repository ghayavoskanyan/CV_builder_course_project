#include "CVService.h"
#include "TemplateFactory.h"
#include "RenderStrategyFactory.h"
#include "JsonSerializer.h"
#include "Base64.h"
#include <fstream>
#include <sstream>
#include <cctype>
#include <cstdio>

namespace {

std::string sanitizeFilename(const std::string& name) {
    std::string out;
    for (char c : name) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            out += c;
        } else if (c == ' ' || c == '-') {
            out += '_';
        }
    }
    if (out.empty()) {
        out = "cv";
    }
    return out;
}

std::string toLowerCopy(std::string value) {
    for (char& c : value) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return value;
}

} // namespace

CVService::ExportResult CVService::exportDocument(
    const Document& document,
    const std::string& themeId,
    const std::string& format) const {

    ExportResult result;

    if (!TemplateFactory::isValidTheme(themeId)) {
        result.message = "Unknown theme: " + themeId;
        return result;
    }

    const std::string fmt = toLowerCopy(format);
    if (!RenderStrategyFactory::isValidFormat(fmt)) {
        result.message = "Unknown format: " + format + ". Use 'html', 'pdf' or 'json'.";
        return result;
    }

    Document sorted = document;
    sorted.sortSectionsByOrder();

    const std::string baseName = sanitizeFilename(document.getFullName());

    // Factory Pattern: the format id selects the Strategy, the theme id
    // selects the Template; CVService names no concrete class.
    auto strategy = RenderStrategyFactory::create(fmt);
    auto templ = TemplateFactory::create(themeId, strategy);
    if (!strategy || !templ) {
        result.message = "Failed to create template.";
        return result;
    }

    const std::string markup = templ->renderToString(sorted);
    if (markup.empty()) {
        result.message = "Export failed: document must have a name and at least one section.";
        return result;
    }

    result.mimeType = RenderStrategyFactory::mimeTypeFor(fmt);
    result.filename = baseName + "_cv" + strategy->getFileExtension();

    if (fmt != "pdf") {
        result.content = markup;     // html / json are plain text
        result.success = true;
        return result;
    }

    const std::string tempPath = "__cv_export_temp.pdf";
    if (!strategy->save(markup, tempPath)) {
        result.message = "PDF generation failed.";
        return result;
    }

    std::ifstream in(tempPath, std::ios::in | std::ios::binary);
    if (!in.is_open()) {
        result.message = "Failed to read generated PDF.";
        return result;
    }
    std::string pdfBytes((std::istreambuf_iterator<char>(in)),
                         std::istreambuf_iterator<char>());
    in.close();
    std::remove(tempPath.c_str());

    result.contentBase64 = Base64::encode(pdfBytes);
    result.success = true;
    return result;
}

CVService::ExportResult CVService::previewDocument(
    const Document& document,
    const std::string& themeId) const {

    return exportDocument(document, themeId, "html");
}

std::string CVService::themesToJson() {
    std::ostringstream json;
    json << "{\"themes\":[";
    const auto themes = TemplateFactory::listThemes();
    for (std::size_t i = 0; i < themes.size(); ++i) {
        if (i > 0) {
            json << ',';
        }
        json << "{\"id\":\"" << JsonSerializer::escapeJsonString(themes[i].id) << "\""
             << ",\"name\":\"" << JsonSerializer::escapeJsonString(themes[i].name) << "\""
             << ",\"description\":\"" << JsonSerializer::escapeJsonString(themes[i].description) << "\""
             << ",\"layoutStyle\":\"" << JsonSerializer::escapeJsonString(themes[i].layoutStyle) << "\""
             << ",\"primaryColor\":\"" << JsonSerializer::escapeJsonString(themes[i].primaryColor) << "\""
             << "}";
    }
    json << "]}";
    return json.str();
}
