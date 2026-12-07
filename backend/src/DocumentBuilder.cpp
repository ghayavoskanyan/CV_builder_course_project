#include "DocumentBuilder.h"
#include "SectionFactory.h"

void DocumentBuilder::addIfNotEmpty(Pairs& entry, const std::string& key, const std::string& value) {
    if (!value.empty()) entry.emplace_back(key, value);
}

DocumentBuilder& DocumentBuilder::withName(const std::string& name) { name_ = name; return *this; }
DocumentBuilder& DocumentBuilder::withJobTitle(const std::string& title) { jobTitle_ = title; return *this; }

DocumentBuilder& DocumentBuilder::withPhoto(const std::string& base64, const std::string& mimeType) {
    photoBase64_ = base64;
    photoMime_ = mimeType;
    return *this;
}

DocumentBuilder& DocumentBuilder::withContact(const std::string& key, const std::string& value) {
    if (!value.empty()) contact_.emplace_back(key, value);
    return *this;
}

DocumentBuilder& DocumentBuilder::withSummary(const std::string& summary) { summary_ = summary; return *this; }

DocumentBuilder& DocumentBuilder::addExperience(const std::string& role, const std::string& company,
                                                const std::string& duration, const std::string& details) {
    Pairs e;
    addIfNotEmpty(e, "Role", role);
    addIfNotEmpty(e, "Company", company);
    addIfNotEmpty(e, "Duration", duration);
    addIfNotEmpty(e, "Details", details);
    if (!e.empty()) experience_.push_back(e);
    return *this;
}

DocumentBuilder& DocumentBuilder::addEducation(const std::string& degree, const std::string& institution,
                                               const std::string& year, const std::string& notes) {
    Pairs e;
    addIfNotEmpty(e, "Degree", degree);
    addIfNotEmpty(e, "Institution", institution);
    addIfNotEmpty(e, "Year", year);
    addIfNotEmpty(e, "Notes", notes);
    if (!e.empty()) education_.push_back(e);
    return *this;
}

DocumentBuilder& DocumentBuilder::addSkill(const std::string& skill) {
    if (!skill.empty()) skills_.push_back(skill);
    return *this;
}

DocumentBuilder& DocumentBuilder::addProject(const std::string& project, const std::string& stack,
                                             const std::string& details) {
    Pairs e;
    addIfNotEmpty(e, "Project", project);
    addIfNotEmpty(e, "Stack", stack);
    addIfNotEmpty(e, "Details", details);
    if (!e.empty()) projects_.push_back(e);
    return *this;
}

DocumentBuilder& DocumentBuilder::addLanguage(const std::string& language) {
    if (!language.empty()) languages_.push_back(language);
    return *this;
}

DocumentBuilder& DocumentBuilder::addCertification(const std::string& certification) {
    if (!certification.empty()) certifications_.push_back(certification);
    return *this;
}

DocumentBuilder& DocumentBuilder::addCustomSection(const std::string& title,
                                                   const std::vector<std::string>& lines) {
    if (!lines.empty()) custom_.emplace_back(title, lines);
    return *this;
}

Document DocumentBuilder::build() {
    Document doc(name_.empty() ? "Untitled Candidate" : name_);
    doc.setJobTitle(jobTitle_);
    if (!photoBase64_.empty()) doc.setPhoto(photoBase64_, photoMime_);

    if (!contact_.empty()) {
        auto s = SectionFactory::create(SectionType::PERSONAL_INFO);
        for (const auto& c : contact_) s->addField(c.first, c.second);
        doc.addSection(s);
    }
    if (!summary_.empty()) {
        auto s = SectionFactory::create(SectionType::SUMMARY);
        s->addField("", summary_);
        doc.addSection(s);
    }
    if (!experience_.empty()) {
        auto s = SectionFactory::create(SectionType::WORK_EXPERIENCE);
        for (const auto& e : experience_) s->addEntry(e);
        doc.addSection(s);
    }
    if (!education_.empty()) {
        auto s = SectionFactory::create(SectionType::EDUCATION);
        for (const auto& e : education_) s->addEntry(e);
        doc.addSection(s);
    }
    if (!skills_.empty()) {
        auto s = SectionFactory::create(SectionType::SKILLS);
        for (const auto& k : skills_) s->addField("", k);
        doc.addSection(s);
    }
    if (!projects_.empty()) {
        auto s = SectionFactory::create(SectionType::PROJECTS);
        for (const auto& e : projects_) s->addEntry(e);
        doc.addSection(s);
    }
    if (!certifications_.empty()) {
        auto s = SectionFactory::create(SectionType::CERTIFICATIONS);
        for (const auto& c : certifications_) s->addField("", c);
        doc.addSection(s);
    }
    if (!languages_.empty()) {
        auto s = SectionFactory::create(SectionType::LANGUAGES);
        for (const auto& l : languages_) s->addField("", l);
        doc.addSection(s);
    }
    for (const auto& c : custom_) {
        auto s = SectionFactory::createCustom(c.first);
        for (const auto& line : c.second) s->addField("", line);
        doc.addSection(s);
    }

    // Reset so the builder can be reused for another document.
    *this = DocumentBuilder();
    return doc;
}
