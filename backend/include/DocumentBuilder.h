#ifndef DOCUMENT_BUILDER_H
#define DOCUMENT_BUILDER_H

#include <memory>
#include <string>
#include <vector>
#include "Document.h"

// Builder Pattern: assembles a Document step by step through a fluent
// interface. The builder hides how Sections are created (it delegates
// to SectionFactory) and guarantees that build() only returns sections
// that actually contain data.
//
//   Document cv = DocumentBuilder()
//       .withName("Jane Doe").withJobTitle("Engineer")
//       .withContact("Email", "jane@example.com")
//       .withSummary("...")
//       .addExperience("Dev", "Acme", "2020-2024", "Built things")
//       .addSkill("C++")
//       .build();
class DocumentBuilder {
public:
    DocumentBuilder& withName(const std::string& name);
    DocumentBuilder& withJobTitle(const std::string& title);
    DocumentBuilder& withPhoto(const std::string& base64, const std::string& mimeType);
    DocumentBuilder& withContact(const std::string& key, const std::string& value);
    DocumentBuilder& withSummary(const std::string& summary);
    DocumentBuilder& addExperience(const std::string& role, const std::string& company,
                                   const std::string& duration, const std::string& details);
    DocumentBuilder& addEducation(const std::string& degree, const std::string& institution,
                                  const std::string& year, const std::string& notes);
    DocumentBuilder& addSkill(const std::string& skill);
    DocumentBuilder& addProject(const std::string& project, const std::string& stack,
                                const std::string& details);
    DocumentBuilder& addLanguage(const std::string& language);
    DocumentBuilder& addCertification(const std::string& certification);
    // Free-form section (title + lines of text).
    DocumentBuilder& addCustomSection(const std::string& title, const std::vector<std::string>& lines);

    // Produces the finished Document and resets the builder for reuse.
    Document build();

private:
    using Pairs = std::vector<std::pair<std::string, std::string>>;

    std::string name_;
    std::string jobTitle_;
    std::string photoBase64_;
    std::string photoMime_;
    Pairs contact_;
    std::string summary_;
    std::vector<Pairs> experience_;
    std::vector<Pairs> education_;
    std::vector<std::string> skills_;
    std::vector<Pairs> projects_;
    std::vector<std::string> languages_;
    std::vector<std::string> certifications_;
    std::vector<std::pair<std::string, std::vector<std::string>>> custom_;

    static void addIfNotEmpty(Pairs& entry, const std::string& key, const std::string& value);
};

#endif // DOCUMENT_BUILDER_H
