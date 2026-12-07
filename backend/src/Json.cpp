#include "Json.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <cstring>

Json::Json() : type_(Type::Null) {}
Json::Json(bool value) : type_(Type::Bool), bool_(value) {}
Json::Json(int value) : type_(Type::Number), number_(value), integer_(value), isInteger_(true) {}
Json::Json(long long value) : type_(Type::Number), number_(static_cast<double>(value)), integer_(value), isInteger_(true) {}
Json::Json(double value) : type_(Type::Number), number_(value) {}
Json::Json(const char* value) : type_(Type::String), string_(value ? value : "") {}
Json::Json(const std::string& value) : type_(Type::String), string_(value) {}

Json Json::array() { Json j; j.type_ = Type::Array; return j; }
Json Json::object() { Json j; j.type_ = Type::Object; return j; }

const std::string& Json::emptyString() {
    static const std::string empty;
    return empty;
}

const std::string& Json::asString(const std::string& fallback) const {
    return type_ == Type::String ? string_ : fallback;
}
bool Json::asBool(bool fallback) const { return type_ == Type::Bool ? bool_ : fallback; }
long long Json::asInt(long long fallback) const {
    if (type_ != Type::Number) return fallback;
    return isInteger_ ? integer_ : static_cast<long long>(number_);
}
double Json::asDouble(double fallback) const { return type_ == Type::Number ? number_ : fallback; }

bool Json::has(const std::string& key) const {
    return type_ == Type::Object && object_.count(key) > 0;
}
const Json& Json::at(const std::string& key) const {
    static const Json nullValue;
    if (type_ != Type::Object) return nullValue;
    auto it = object_.find(key);
    return it == object_.end() ? nullValue : it->second;
}
Json& Json::set(const std::string& key, Json value) {
    if (type_ == Type::Null) type_ = Type::Object;
    return object_[key] = std::move(value);
}
const Json::Object& Json::items() const { return object_; }

Json& Json::push(Json value) {
    if (type_ == Type::Null) type_ = Type::Array;
    array_.push_back(std::move(value));
    return array_.back();
}
const Json::Array& Json::elements() const { return array_; }
std::size_t Json::size() const {
    if (type_ == Type::Array) return array_.size();
    if (type_ == Type::Object) return object_.size();
    return 0;
}

std::string Json::escape(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (unsigned char c : input) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

void Json::dumpTo(std::string& out) const {
    switch (type_) {
        case Type::Null:   out += "null"; break;
        case Type::Bool:   out += bool_ ? "true" : "false"; break;
        case Type::Number: {
            if (isInteger_) {
                out += std::to_string(integer_);
            } else if (std::isfinite(number_)) {
                char buf[40];
                std::snprintf(buf, sizeof(buf), "%.15g", number_);
                out += buf;
            } else {
                out += "null";
            }
            break;
        }
        case Type::String:
            out += '"'; out += escape(string_); out += '"';
            break;
        case Type::Array: {
            out += '[';
            bool first = true;
            for (const auto& e : array_) {
                if (!first) out += ',';
                first = false;
                e.dumpTo(out);
            }
            out += ']';
            break;
        }
        case Type::Object: {
            out += '{';
            bool first = true;
            for (const auto& kv : object_) {
                if (!first) out += ',';
                first = false;
                out += '"'; out += escape(kv.first); out += "\":";
                kv.second.dumpTo(out);
            }
            out += '}';
            break;
        }
    }
}

std::string Json::dump() const {
    std::string out;
    dumpTo(out);
    return out;
}

namespace {

struct Parser {
    const std::string& s;
    std::size_t pos = 0;
    int depth = 0;

    explicit Parser(const std::string& text) : s(text) {}

    void ws() {
        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r')) ++pos;
    }

    static void appendUtf8(std::string& out, unsigned cp) {
        if (cp < 0x80) out += static_cast<char>(cp);
        else if (cp < 0x800) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }

    bool hex4(unsigned& out) {
        if (pos + 4 > s.size()) return false;
        out = 0;
        for (int i = 0; i < 4; ++i) {
            char c = s[pos++];
            out <<= 4;
            if (c >= '0' && c <= '9') out |= static_cast<unsigned>(c - '0');
            else if (c >= 'a' && c <= 'f') out |= static_cast<unsigned>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') out |= static_cast<unsigned>(c - 'A' + 10);
            else return false;
        }
        return true;
    }

    bool parseString(std::string& out) {
        if (pos >= s.size() || s[pos] != '"') return false;
        ++pos;
        while (pos < s.size()) {
            char c = s[pos++];
            if (c == '"') return true;
            if (c != '\\') { out += c; continue; }
            if (pos >= s.size()) return false;
            char e = s[pos++];
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    unsigned cp;
                    if (!hex4(cp)) return false;
                    if (cp >= 0xD800 && cp <= 0xDBFF) {
                        if (pos + 1 < s.size() && s[pos] == '\\' && s[pos + 1] == 'u') {
                            pos += 2;
                            unsigned lo;
                            if (!hex4(lo)) return false;
                            if (lo >= 0xDC00 && lo <= 0xDFFF)
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            else return false;
                        } else return false;
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default: return false;
            }
        }
        return false;
    }

    bool parseValue(Json& out) {
        ws();
        if (pos >= s.size()) return false;
        if (++depth > 200) return false;
        bool ok = parseValueInner(out);
        --depth;
        return ok;
    }

    bool parseValueInner(Json& out) {
        char c = s[pos];
        if (c == '{') {
            ++pos;
            out = Json::object();
            ws();
            if (pos < s.size() && s[pos] == '}') { ++pos; return true; }
            while (true) {
                ws();
                std::string key;
                if (!parseString(key)) return false;
                ws();
                if (pos >= s.size() || s[pos] != ':') return false;
                ++pos;
                Json v;
                if (!parseValue(v)) return false;
                out.set(key, std::move(v));
                ws();
                if (pos >= s.size()) return false;
                if (s[pos] == ',') { ++pos; continue; }
                if (s[pos] == '}') { ++pos; return true; }
                return false;
            }
        }
        if (c == '[') {
            ++pos;
            out = Json::array();
            ws();
            if (pos < s.size() && s[pos] == ']') { ++pos; return true; }
            while (true) {
                Json v;
                if (!parseValue(v)) return false;
                out.push(std::move(v));
                ws();
                if (pos >= s.size()) return false;
                if (s[pos] == ',') { ++pos; continue; }
                if (s[pos] == ']') { ++pos; return true; }
                return false;
            }
        }
        if (c == '"') {
            std::string str;
            if (!parseString(str)) return false;
            out = Json(str);
            return true;
        }
        if (s.compare(pos, 4, "true") == 0)  { pos += 4; out = Json(true); return true; }
        if (s.compare(pos, 5, "false") == 0) { pos += 5; out = Json(false); return true; }
        if (s.compare(pos, 4, "null") == 0)  { pos += 4; out = Json(); return true; }
        if (c == '-' || (c >= '0' && c <= '9')) {
            std::size_t start = pos;
            bool isInt = true;
            if (s[pos] == '-') ++pos;
            while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
            if (pos < s.size() && s[pos] == '.') {
                isInt = false; ++pos;
                while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
            }
            if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
                isInt = false; ++pos;
                if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) ++pos;
                while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
            }
            std::string num = s.substr(start, pos - start);
            if (num.empty() || num == "-") return false;
            if (isInt && num.size() < 18) out = Json(static_cast<long long>(std::strtoll(num.c_str(), nullptr, 10)));
            else out = Json(std::strtod(num.c_str(), nullptr));
            return true;
        }
        return false;
    }
};

} // namespace

std::optional<Json> Json::parse(const std::string& text) {
    Parser p(text);
    Json value;
    if (!p.parseValue(value)) return std::nullopt;
    p.ws();
    if (p.pos != text.size()) return std::nullopt;
    return value;
}
