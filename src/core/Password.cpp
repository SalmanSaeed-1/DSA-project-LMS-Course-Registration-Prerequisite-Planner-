#include "core/Password.h"

#include <cstdint>

namespace {

const std::uint64_t FNV_OFFSET = 14695981039346656037ULL;
const std::uint64_t FNV_PRIME = 1099511628211ULL;
const int HASH_DIGITS = 16;   // 64 bits = 16 hex digits

bool isHexDigit(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }

}  // namespace

std::string hashPassword(const std::string& accountId, const std::string& password) {
    std::string text = accountId + ":" + password;

    // FNV-1a: for every byte, XOR it into the hash, then multiply by the prime.
    std::uint64_t hash = FNV_OFFSET;
    for (char c : text) {
        hash ^= static_cast<unsigned char>(c);
        hash *= FNV_PRIME;
    }

    // Write the 64 bits as 16 hex digits, most significant first.
    const char* const digits = "0123456789abcdef";
    std::string result(HASH_DIGITS, '0');
    for (int i = HASH_DIGITS - 1; i >= 0; i--) {
        result[i] = digits[hash & 0xF];
        hash >>= 4;
    }
    return result;
}

bool isPasswordHash(const std::string& text) {
    if (static_cast<int>(text.size()) != HASH_DIGITS) {
        return false;
    }
    for (char c : text) {
        if (!isHexDigit(c)) return false;
    }
    return true;
}

bool isValidPassword(const std::string& password, std::string& error) {
    if (password.size() < 4 || password.size() > 30) {
        error = "The password must be 4 to 30 characters long.";
        return false;
    }
    for (char c : password) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            error = "The password must not contain spaces.";
            return false;
        }
    }
    return true;
}
