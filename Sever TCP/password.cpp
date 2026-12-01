#include "password.h"

#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")

#include <cstdint>
#include <string>

namespace {

    constexpr int    ITERATIONS = 12000; 
    constexpr size_t SALT_LEN = 16;   
    constexpr size_t KEY_LEN = 32;    

    std::string to_hex(const unsigned char* data, size_t len) {
        static const char* hex = "0123456789abcdef";
        std::string out;
        out.reserve(len * 2);
        for (size_t i = 0; i < len; ++i) {
            out += hex[data[i] >> 4];
            out += hex[data[i] & 0x0F];
        }
        return out;
    }

    bool from_hex(const std::string& s, unsigned char* out, size_t len) {
        if (s.size() != len * 2) return false;
        auto nibble = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
            };
        for (size_t i = 0; i < len; ++i) {
            int hi = nibble(s[2 * i]), lo = nibble(s[2 * i + 1]);
            if (hi < 0 || lo < 0) return false;
            out[i] = static_cast<unsigned char>((hi << 4) | lo);
        }
        return true;
    }

    std::string pbkdf2(const std::string& plain, const unsigned char* salt, size_t salt_len) {
        unsigned char key[KEY_LEN];
        BCryptDeriveKeyPBKDF2(
            BCRYPT_HMAC_SHA256_ALG_HANDLE,
            (PUCHAR)plain.c_str(), (ULONG)plain.size(),
            (PUCHAR)salt, (ULONG)salt_len,
            (ULONG)ITERATIONS, key, (ULONG)KEY_LEN, 0);
        return to_hex(key, KEY_LEN);
    }

}

namespace password {

    std::string hash(const std::string& plain) {
        unsigned char salt[SALT_LEN];
        if (BCryptGenRandom(nullptr, salt, (ULONG)SALT_LEN,
            BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
            for (size_t i = 0; i < SALT_LEN; ++i) salt[i] = (unsigned char)i;
        }
        return to_hex(salt, SALT_LEN) + ":" + pbkdf2(plain, salt, SALT_LEN);
    }

    bool verify(const std::string& plain, const std::string& hash_with_salt) {
        size_t sep = hash_with_salt.find(':');
        if (sep == std::string::npos) return false;

        unsigned char salt[SALT_LEN];
        if (!from_hex(hash_with_salt.substr(0, sep), salt, SALT_LEN)) return false;

        std::string expected = hash_with_salt.substr(sep + 1);
        std::string actual = pbkdf2(plain, salt, SALT_LEN);
        if (actual.size() != expected.size()) return false;

        volatile unsigned char diff = 0;
        for (size_t i = 0; i < actual.size(); ++i)
            diff |= (unsigned char)(actual[i] ^ expected[i]);
        return diff == 0;
    }

}
