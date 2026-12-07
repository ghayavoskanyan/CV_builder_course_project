#ifndef JSON_FILE_H
#define JSON_FILE_H

#include <string>
#include "Json.h"

// Persistence helpers: every piece of user data is stored as JSON files
// inside the data directory. Writes are atomic (temp file + rename) so a
// crash or power-off can never leave a half-written file behind.
namespace JsonFile {

// Reads and parses a JSON file. Returns a null Json if the file is
// missing, unreadable or corrupt.
Json read(const std::string& path);

// Writes JSON atomically; creates parent directories when needed.
bool writeAtomic(const std::string& path, const Json& value);

bool ensureDirectory(const std::string& path);

} // namespace JsonFile

#endif // JSON_FILE_H
