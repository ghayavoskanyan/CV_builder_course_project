#ifndef CRYPTO_H
#define CRYPTO_H

#include <string>

// Minimal crypto helpers, no third-party libraries.
namespace Crypto {

// SHA-256 digest of `data`, as 64 lowercase hex characters.
std::string sha256Hex(const std::string& data);

// Cryptographically-minded random token: `bytes` random bytes as hex.
// Reads /dev/urandom when available, and always mixes in
// std::random_device + clock + a counter through SHA-256.
std::string randomHex(std::size_t bytes);

// Salted, iterated SHA-256 password hash (key stretching).
std::string hashPassword(const std::string& password, const std::string& salt);

// Constant-time string comparison.
bool constantTimeEquals(const std::string& a, const std::string& b);

} // namespace Crypto

#endif // CRYPTO_H
