#include "SectionFactory.h"

int SectionFactory::defaultOrder(SectionType type) {
    switch (type) {
        case SectionType::PERSONAL_INFO:   return 0;
        case SectionType::SUMMARY:         return 1;
        case SectionType::WORK_EXPERIENCE: return 2;
        case SectionType::EDUCATION:       return 3;
        case SectionType::SKILLS:          return 4;
        case SectionType::PROJECTS:        return 5;
        case SectionType::CERTIFICATIONS:  return 6;
        case SectionType::LANGUAGES:       return 7;
        case SectionType::CUSTOM:          return 8;
    }
    return 8;
}

std::shared_ptr<Section> SectionFactory::create(SectionType type) {
    auto section = std::make_shared<Section>(type, sectionTypeToString(type));
    section->setOrder(defaultOrder(type));
    return section;
}

std::shared_ptr<Section> SectionFactory::createCustom(const std::string& title) {
    auto section = std::make_shared<Section>(SectionType::CUSTOM, title.empty() ? "Additional" : title);
    section->setOrder(defaultOrder(SectionType::CUSTOM));
    return section;
}
