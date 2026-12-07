#ifndef JSON_H
#define JSON_H

#include <map>
#include <optional>
#include <string>
#include <vector>

// Small, dependency-free JSON DOM (parser + writer).
//
// Used by the persistence layer (users.json, sessions.json, <user>.json)
// and by the API layer to read request bodies robustly. Objects keep
// their keys sorted (std::map), which makes the files on disk stable.
class Json {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    using Array  = std::vector<Json>;
    using Object = std::map<std::string, Json>;

    Json();                              // null
    Json(bool value);
    Json(int value);
    Json(long long value);
    Json(double value);
    Json(const char* value);
    Json(const std::string& value);

    static Json array();
    static Json object();

    Type type() const { return type_; }
    bool isNull() const { return type_ == Type::Null; }
    bool isBool() const { return type_ == Type::Bool; }
    bool isNumber() const { return type_ == Type::Number; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    // Safe accessors: return the fallback when the type does not match.
    const std::string& asString(const std::string& fallback = emptyString()) const;
    bool asBool(bool fallback = false) const;
    long long asInt(long long fallback = 0) const;
    double asDouble(double fallback = 0.0) const;

    // Object access.
    bool has(const std::string& key) const;
    const Json& at(const std::string& key) const;   // returns a null Json when missing
    Json& set(const std::string& key, Json value);  // converts *this to an object if null
    const Object& items() const;

    // Array access.
    Json& push(Json value);                          // converts *this to an array if null
    const Array& elements() const;
    std::size_t size() const;

    // Serialization. Output is compact; non-ASCII bytes pass through as UTF-8.
    std::string dump() const;

    // Parses text; returns std::nullopt on any syntax error.
    static std::optional<Json> parse(const std::string& text);

    static std::string escape(const std::string& input);

private:
    Type type_;
    bool bool_ = false;
    double number_ = 0.0;
    long long integer_ = 0;
    bool isInteger_ = false;
    std::string string_;
    Array array_;
    Object object_;

    static const std::string& emptyString();
    void dumpTo(std::string& out) const;
};

#endif // JSON_H
