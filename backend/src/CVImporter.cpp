#include "CVImporter.h"
#include "DocumentBuilder.h"
#include "Json.h"
#include "JsonSerializer.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <sstream>

namespace {

std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string lower(std::string v) {
    std::transform(v.begin(), v.end(), v.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return v;
}

bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }

std::string stripBullet(const std::string& line) {
    std::string t = trim(line);
    // Common bullet markers (ASCII and UTF-8 bullet U+2022).
    if (startsWith(t, "\xE2\x80\xA2")) return trim(t.substr(3));
    if (!t.empty() && (t[0] == '-' || t[0] == '*' || t[0] == '+') && t.size() > 1 && t[1] == ' ')
        return trim(t.substr(2));
    return t;
}

// Normalizes a potential heading: removes markdown '#', '*', ':' and underline decoration.
std::string headingKey(const std::string& line) {
    std::string t = trim(line);
    while (!t.empty() && (t[0] == '#' || t[0] == '*' || t[0] == '=' || t[0] == '-' || t[0] == '_')) t.erase(0, 1);
    while (!t.empty() && (t.back() == '#' || t.back() == '*' || t.back() == ':' || t.back() == '=' || t.back() == '-' || t.back() == '_')) t.pop_back();
    return lower(trim(t));
}

enum class Kind { None, Summary, Experience, Education, Skills, Projects, Certifications, Languages, Other };

Kind classifyHeading(const std::string& line) {
    const std::string k = headingKey(line);
    if (k.empty() || k.size() > 40) return Kind::None;
    if (k == "summary" || k == "professional summary" || k == "profile" || k == "about" ||
        k == "about me" || k == "objective" || k == "career objective" || k == "personal statement")
        return Kind::Summary;
    if (k == "experience" || k == "work experience" || k == "professional experience" ||
        k == "employment" || k == "employment history" || k == "work history" || k == "career history")
        return Kind::Experience;
    if (k == "education" || k == "academic background" || k == "education and training" || k == "studies")
        return Kind::Education;
    if (k == "skills" || k == "technical skills" || k == "key skills" || k == "core skills" ||
        k == "technologies" || k == "competencies")
        return Kind::Skills;
    if (k == "projects" || k == "personal projects" || k == "selected projects" || k == "academic projects")
        return Kind::Projects;
    if (k == "certifications" || k == "certificates" || k == "courses" || k == "licenses")
        return Kind::Certifications;
    if (k == "languages") return Kind::Languages;
    if (k == "awards" || k == "interests" || k == "hobbies" || k == "volunteering" ||
        k == "publications" || k == "references" || k == "achievements")
        return Kind::Other;
    return Kind::None;
}

bool hasYear(const std::string& s) {
    for (std::size_t i = 0; i + 3 < s.size(); ++i) {
        if ((s.compare(i, 2, "19") == 0 || s.compare(i, 2, "20") == 0) &&
            std::isdigit(static_cast<unsigned char>(s[i + 2])) &&
            std::isdigit(static_cast<unsigned char>(s[i + 3])) &&
            (i == 0 || !std::isdigit(static_cast<unsigned char>(s[i - 1]))) &&
            (i + 4 >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i + 4])))) {
            return true;
        }
    }
    return false;
}

bool looksLikeDateLine(const std::string& s) {
    if (s.size() > 45 || !hasYear(s)) return false;
    // Short line dominated by a date range, e.g. "2019 - Present", "Jan 2020 – Mar 2022".
    return true;
}

bool looksLikeEmail(const std::string& s) {
    auto at = s.find('@');
    return at != std::string::npos && at > 0 && s.find('.', at) != std::string::npos;
}

bool looksLikePhone(const std::string& s) {
    int digits = 0;
    for (char c : s) {
        if (std::isdigit(static_cast<unsigned char>(c))) ++digits;
        else if (c != '+' && c != '-' && c != ' ' && c != '(' && c != ')' && c != '.') return false;
    }
    return digits >= 7 && digits <= 15;
}

bool looksLikeLink(const std::string& s) {
    const std::string l = lower(s);
    return startsWith(l, "http://") || startsWith(l, "https://") || startsWith(l, "www.") ||
           l.find("linkedin.com") != std::string::npos || l.find("github.com") != std::string::npos;
}

// Splits "a | b • c ; d" style contact lines.
std::vector<std::string> splitContactTokens(const std::string& line) {
    std::string t = line;
    const std::string bullet = "\xE2\x80\xA2";
    for (std::size_t p; (p = t.find(bullet)) != std::string::npos;) t.replace(p, bullet.size(), "|");
    std::vector<std::string> out;
    std::string cur;
    for (char c : t) {
        if (c == '|' || c == ';') { if (!trim(cur).empty()) out.push_back(trim(cur)); cur.clear(); }
        else cur += c;
    }
    if (!trim(cur).empty()) out.push_back(trim(cur));
    return out;
}

std::vector<std::string> splitSkills(const std::string& line) {
    std::string t = stripBullet(line);
    const std::size_t colon = t.find(':');
    if (colon != std::string::npos && colon < 30) t = t.substr(colon + 1);   // "Languages: C++, Python"
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < t.size(); ++i) {
        char c = t[i];
        bool sep = (c == ',' || c == ';' || c == '|');
        if (!sep && static_cast<unsigned char>(c) == 0xE2 && i + 2 < t.size() &&
            static_cast<unsigned char>(t[i + 1]) == 0x80 && static_cast<unsigned char>(t[i + 2]) == 0xA2) {
            sep = true; i += 2;
        }
        if (sep) { if (!trim(cur).empty()) out.push_back(trim(cur)); cur.clear(); }
        else cur += c;
    }
    if (!trim(cur).empty()) out.push_back(trim(cur));
    return out;
}

std::vector<std::vector<std::string>> splitBlocks(const std::vector<std::string>& lines) {
    std::vector<std::vector<std::string>> blocks;
    std::vector<std::string> cur;
    for (const auto& l : lines) {
        if (trim(l).empty()) {
            if (!cur.empty()) { blocks.push_back(cur); cur.clear(); }
        } else cur.push_back(trim(l));
    }
    if (!cur.empty()) blocks.push_back(cur);
    return blocks;
}

// If there are no blank lines, split a section into blocks whenever a
// non-bullet line follows a bullet line / date line (i.e. a new record).
std::vector<std::vector<std::string>> blocksOf(const std::vector<std::string>& lines) {
    auto blocks = splitBlocks(lines);
    if (blocks.size() != 1) return blocks;
    std::vector<std::vector<std::string>> out;
    std::vector<std::string> cur;
    bool lastWasBullet = false;
    for (const auto& l : blocks[0]) {
        const bool bullet = stripBullet(l) != l;
        if (!cur.empty() && lastWasBullet && !bullet) { out.push_back(cur); cur.clear(); }
        cur.push_back(l);
        lastWasBullet = bullet;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

// Splits "Left <sep> Right" on the first separator found.
bool splitPair(const std::string& s, std::string& left, std::string& right) {
    static const char* seps[] = {" at ", " @ ", " - ", " \xE2\x80\x93 ", " \xE2\x80\x94 ", " | ", ", "};
    for (const char* sep : seps) {
        auto p = s.find(sep);
        if (p != std::string::npos && p > 0) {
            left = trim(s.substr(0, p));
            right = trim(s.substr(p + std::strlen(sep)));
            if (!left.empty() && !right.empty()) return true;
        }
    }
    return false;
}

std::string joinDetails(const std::vector<std::string>& lines, std::size_t from, const std::string* skipA = nullptr) {
    std::string out;
    for (std::size_t i = from; i < lines.size(); ++i) {
        if (skipA && lines[i] == *skipA) continue;
        std::string t = stripBullet(lines[i]);
        if (t.empty()) continue;
        if (!out.empty()) out += "\n";
        out += t;
    }
    return out;
}

} // namespace

CVImporter::Result CVImporter::import(const std::string& filename, const std::string& content) {
    Result r;
    if (content.empty()) {
        r.message = "The uploaded file is empty.";
        return r;
    }
    const std::string name = lower(filename);
    const bool jsonName = name.size() >= 5 && name.compare(name.size() - 5, 5, ".json") == 0;
    const std::string head = trim(content.substr(0, 64));
    if (jsonName || (!head.empty() && head[0] == '{')) {
        Result j = importJson(content);
        if (j.success || jsonName) return j;
    }
    // Binary formats cannot be parsed without third-party libraries.
    if (content.compare(0, 4, "%PDF") == 0 || content.compare(0, 2, "PK") == 0) {
        r.message = "PDF and Word files cannot be read directly. Upload a .json CV exported from "
                    "this app, or a plain-text (.txt/.md) version of your CV.";
        return r;
    }
    return importText(content);
}

CVImporter::Result CVImporter::importJson(const std::string& content) {
    Result r;
    auto parsed = Json::parse(content);
    if (!parsed || !parsed->isObject()) {
        r.message = "This file is not valid JSON.";
        return r;
    }
    // Accept both a bare document and a saved-CV record containing "document".
    const Json& docJson = parsed->has("document") ? parsed->at("document") : *parsed;
    auto doc = JsonSerializer::documentFromJson(docJson.dump());
    if (!doc || (doc->getSections().empty() && doc->getFullName() == "Untitled Candidate")) {
        r.message = "The JSON does not look like a CV exported from this app.";
        return r;
    }
    r.success = true;
    r.document = std::move(*doc);
    return r;
}

CVImporter::Result CVImporter::importText(const std::string& content) {
    Result r;

    std::vector<std::string> lines;
    {
        std::istringstream in(content);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            lines.push_back(line);
        }
    }

    DocumentBuilder builder;

    // ---- header: name, job title, contact lines (everything before the first heading) ----
    std::size_t i = 0;
    while (i < lines.size() && trim(lines[i]).empty()) ++i;
    if (i >= lines.size()) {
        r.message = "The uploaded file has no readable text.";
        return r;
    }
    std::string name = trim(lines[i]);
    while (!name.empty() && (name[0] == '#' || name[0] == '*')) name.erase(0, 1);
    while (!name.empty() && name.back() == '*') name.pop_back();
    builder.withName(trim(name));
    ++i;

    bool titleTaken = false;
    bool locationTaken = false;
    for (; i < lines.size(); ++i) {
        const std::string t = trim(lines[i]);
        if (t.empty()) continue;
        if (classifyHeading(t) != Kind::None) break;
        bool consumed = false;
        for (const auto& tok : splitContactTokens(t)) {
            std::string v = tok;
            const std::size_t colon = v.find(':');
            if (colon != std::string::npos && colon < 12 && !startsWith(lower(v), "http")) v = trim(v.substr(colon + 1));
            if (looksLikeEmail(v))      { builder.withContact("Email", v); consumed = true; }
            else if (looksLikePhone(v)) { builder.withContact("Phone", v); consumed = true; }
            else if (looksLikeLink(v))  { builder.withContact("Link", v); consumed = true; }
            else if (!locationTaken && consumed && v.size() <= 60) { builder.withContact("Location", v); locationTaken = true; }
        }
        if (!consumed) {
            if (!titleTaken && t.size() <= 70) { builder.withJobTitle(t); titleTaken = true; }
            else if (t.size() <= 60 && t.find(',') != std::string::npos) builder.withContact("Location", t);
            else break;   // body text without heading: stop header parsing
        }
    }

    // ---- sections ----
    struct Chunk { Kind kind; std::string title; std::vector<std::string> lines; };
    std::vector<Chunk> chunks;
    Chunk* current = nullptr;
    for (; i < lines.size(); ++i) {
        Kind k = classifyHeading(lines[i]);
        if (k != Kind::None) {
            std::string title = trim(lines[i]);
            while (!title.empty() && (title[0] == '#' || title[0] == '*' || title[0] == '=')) title.erase(0, 1);
            while (!title.empty() && (title.back() == '#' || title.back() == '*' || title.back() == ':' || title.back() == '=')) title.pop_back();
            chunks.push_back({k, trim(title), {}});
            current = &chunks.back();
            continue;
        }
        const std::string t = trim(lines[i]);
        // Skip underline decorations such as "-----" or "=====".
        if (!t.empty() && t.find_first_not_of("-=_") == std::string::npos) continue;
        if (!current) {
            chunks.push_back({Kind::Summary, "Professional Summary", {}});
            current = &chunks.back();
        }
        current->lines.push_back(lines[i]);
    }

    std::string summary;
    for (const auto& c : chunks) {
        switch (c.kind) {
            case Kind::Summary: {
                std::string text;
                for (const auto& l : c.lines) {
                    std::string t = stripBullet(l);
                    if (t.empty()) continue;
                    if (!text.empty()) text += " ";
                    text += t;
                }
                if (!summary.empty()) summary += " ";
                summary += text;
                break;
            }
            case Kind::Experience:
                for (const auto& b : blocksOf(c.lines)) {
                    std::string role = stripBullet(b[0]), company, duration;
                    std::string consumedDate;
                    // Date may be on the first line ("Dev at Acme (2020 - 2023)") or its own line.
                    std::size_t paren = role.find('(');
                    if (paren != std::string::npos && role.back() == ')' && hasYear(role.substr(paren))) {
                        duration = trim(role.substr(paren + 1, role.size() - paren - 2));
                        role = trim(role.substr(0, paren));
                    }
                    std::string left, right;
                    if (splitPair(role, left, right)) { role = left; company = right; }
                    std::size_t from = 1;
                    if (b.size() > 1 && company.empty() && !looksLikeDateLine(b[1]) && b[1].size() <= 60 &&
                        stripBullet(b[1]) == b[1]) {
                        company = b[1]; from = 2;
                    }
                    if (duration.empty()) {
                        for (std::size_t k = 1; k < b.size() && k <= 3; ++k) {
                            if (looksLikeDateLine(b[k])) { duration = trim(b[k]); consumedDate = b[k]; break; }
                        }
                    }
                    std::vector<std::string> rest(b.begin() + static_cast<long>(from), b.end());
                    builder.addExperience(role, company, duration, joinDetails(rest, 0, consumedDate.empty() ? nullptr : &consumedDate));
                }
                break;
            case Kind::Education:
                for (const auto& b : blocksOf(c.lines)) {
                    std::string degree = stripBullet(b[0]), inst, year;
                    std::size_t paren = degree.find('(');
                    if (paren != std::string::npos && degree.back() == ')' && hasYear(degree.substr(paren))) {
                        year = trim(degree.substr(paren + 1, degree.size() - paren - 2));
                        degree = trim(degree.substr(0, paren));
                    }
                    std::string left, right;
                    if (splitPair(degree, left, right)) { degree = left; inst = right; }
                    std::string consumedDate;
                    for (std::size_t k = 1; k < b.size() && k <= 3; ++k) {
                        if (year.empty() && looksLikeDateLine(b[k])) { year = trim(b[k]); consumedDate = b[k]; break; }
                    }
                    std::size_t from = 1;
                    if (inst.empty() && b.size() > 1 && !looksLikeDateLine(b[1]) && b[1].size() <= 70) { inst = b[1]; from = 2; }
                    std::vector<std::string> rest(b.begin() + static_cast<long>(from), b.end());
                    builder.addEducation(degree, inst, year, joinDetails(rest, 0, consumedDate.empty() ? nullptr : &consumedDate));
                }
                break;
            case Kind::Skills:
                for (const auto& l : c.lines)
                    for (const auto& s : splitSkills(l)) builder.addSkill(s);
                break;
            case Kind::Projects:
                for (const auto& b : blocksOf(c.lines)) {
                    std::string project = stripBullet(b[0]), stack;
                    std::vector<std::string> rest;
                    for (std::size_t k = 1; k < b.size(); ++k) {
                        const std::string l = lower(stripBullet(b[k]));
                        if (stack.empty() && (startsWith(l, "stack:") || startsWith(l, "tech:") ||
                                              startsWith(l, "technologies:") || startsWith(l, "built with:"))) {
                            const std::string raw = stripBullet(b[k]);
                            stack = trim(raw.substr(raw.find(':') + 1));
                        } else rest.push_back(b[k]);
                    }
                    builder.addProject(project, stack, joinDetails(rest, 0));
                }
                break;
            case Kind::Certifications:
                for (const auto& l : c.lines) { std::string t = stripBullet(l); if (!t.empty()) builder.addCertification(t); }
                break;
            case Kind::Languages:
                for (const auto& l : c.lines)
                    for (const auto& s : splitSkills(l)) builder.addLanguage(s);
                break;
            case Kind::Other: {
                std::vector<std::string> out;
                for (const auto& l : c.lines) { std::string t = stripBullet(l); if (!t.empty()) out.push_back(t); }
                builder.addCustomSection(c.title, out);
                break;
            }
            case Kind::None: break;
        }
    }
    if (!summary.empty()) builder.withSummary(summary);

    Document doc = builder.build();
    if (doc.getSections().empty()) {
        r.message = "No CV sections were recognised. Use headings such as Summary, Experience, "
                    "Education, Skills, Projects, or upload a .json CV exported from this app.";
        return r;
    }
    r.success = true;
    r.document = std::move(doc);
    return r;
}
