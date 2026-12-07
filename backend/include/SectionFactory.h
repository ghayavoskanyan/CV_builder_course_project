#ifndef SECTION_FACTORY_H
#define SECTION_FACTORY_H

#include <memory>
#include "Section.h"

// Factory Pattern: creates correctly-configured Section objects
// (default title + display order) for a given SectionType, so no caller
// has to know the title/order conventions of each section kind.
class SectionFactory {
public:
    static std::shared_ptr<Section> create(SectionType type);
    static std::shared_ptr<Section> createCustom(const std::string& title);

    static int defaultOrder(SectionType type);
};

#endif // SECTION_FACTORY_H
