#include "Crypto.h"
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <random>

namespace {

const std::uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};

inline std::uint32_t rotr(std::uint32_t x, unsigned n) { return (x >> n) | (x << (32 - n)); }

void sha256Raw(const std::string& data, unsigned char out[32]) {
    std::uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};

    std::string msg = data;
    const std::uint64_t bitLen = static_cast<std::uint64_t>(data.size()) * 8ULL;
    msg += static_cast<char>(0x80);
    while (msg.size() % 64 != 56) msg += static_cast<char>(0);
    for (int i = 7; i >= 0; --i) msg += static_cast<char>((bitLen >> (i * 8)) & 0xFF);

    for (std::size_t chunk = 0; chunk < msg.size(); chunk += 64) {
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<std::uint32_t>(static_cast<unsigned char>(msg[chunk + i * 4])) << 24) |
                   (static_cast<std::uint32_t>(static_cast<unsigned char>(msg[chunk + i * 4 + 1])) << 16) |
                   (static_cast<std::uint32_t>(static_cast<unsigned char>(msg[chunk + i * 4 + 2])) << 8) |
                   (static_cast<std::uint32_t>(static_cast<unsigned char>(msg[chunk + i * 4 + 3])));
        }
        for (int i = 16; i < 64; ++i) {
            std::uint32_t s0 = rotr(w[i-15], 7) ^ rotr(w[i-15], 18) ^ (w[i-15] >> 3);
            std::uint32_t s1 = rotr(w[i-2], 17) ^ rotr(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        std::uint32_t a=h[0], b=h[1], c=h[2], d=h[3], e=h[4], f=h[5], g=h[6], hh=h[7];
        for (int i = 0; i < 64; ++i) {
            std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            std::uint32_t ch = (e & f) ^ (~e & g);
            std::uint32_t t1 = hh + S1 + ch + K[i] + w[i];
            std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            std::uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    for (int i = 0; i < 8; ++i) {
        out[i*4]   = static_cast<unsigned char>(h[i] >> 24);
        out[i*4+1] = static_cast<unsigned char>(h[i] >> 16);
        out[i*4+2] = static_cast<unsigned char>(h[i] >> 8);
        out[i*4+3] = static_cast<unsigned char>(h[i]);
    }
}

std::string toHex(const unsigned char* bytes, std::size_t n) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    out.reserve(n * 2);
    for (std::size_t i = 0; i < n; ++i) {
        out += digits[bytes[i] >> 4];
        out += digits[bytes[i] & 0x0F];
    }
    return out;
}

} // namespace

namespace Crypto {

std::string sha256Hex(const std::string& data) {
    unsigned char digest[32];
    sha256Raw(data, digest);
    return toHex(digest, 32);
}

std::string randomHex(std::size_t bytes) {
    static std::uint64_t counter = 0;
    static std::random_device rd;

    std::string out;
    while (out.size() < bytes * 2) {
        std::string seed;
        // OS entropy where available (Linux/macOS).
        std::ifstream urandom("/dev/urandom", std::ios::binary);
        if (urandom.is_open()) {
            char buf[32];
            urandom.read(buf, sizeof(buf));
            seed.append(buf, static_cast<std::size_t>(urandom.gcount()));
        }
        // Portable fallback / extra mixing (important on older MinGW
        // where std::random_device can be deterministic).
        for (int i = 0; i < 8; ++i) seed += std::to_string(rd()) + ":";
        seed += std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count());
        seed += ":" + std::to_string(++counter);
        out += sha256Hex(seed);
    }
    out.resize(bytes * 2);
    return out;
}

std::string hashPassword(const std::string& password, const std::string& salt) {
    std::string digest = sha256Hex(salt + ":" + password);
    for (int i = 0; i < 20000; ++i) {
        digest = sha256Hex(digest + salt + password);
    }
    return digest;
}

bool constantTimeEquals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    }
    return diff == 0;
}

} // namespace Crypto
