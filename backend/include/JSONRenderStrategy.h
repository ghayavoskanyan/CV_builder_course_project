#ifndef JSON_RENDER_STRATEGY_H
#define JSON_RENDER_STRATEGY_H

#include "RenderStrategy.h"

// Concrete Strategy: exports the Document as its JSON representation
// (a portable backup that can be uploaded again later).
class JSONRenderStrategy : public RenderStrategy {
public:
    std::string render(const Document& document, const ThemeConfig& theme) const override;
    bool save(const std::string& renderedContent, const std::string& filepath) const override;
    std::string getFileExtension() const override;
    std::string getStrategyName() const override;
};

#endif // JSON_RENDER_STRATEGY_H
