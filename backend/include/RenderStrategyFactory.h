#ifndef RENDER_STRATEGY_FACTORY_H
#define RENDER_STRATEGY_FACTORY_H

#include <memory>
#include <string>
#include "RenderStrategy.h"

// Factory Pattern: creates the RenderStrategy for an output format id
// ("html", "pdf", "json"), so CVService never names concrete strategies.
class RenderStrategyFactory {
public:
    static std::shared_ptr<RenderStrategy> create(const std::string& format);
    static bool isValidFormat(const std::string& format);
    static std::string mimeTypeFor(const std::string& format);
};

#endif // RENDER_STRATEGY_FACTORY_H
