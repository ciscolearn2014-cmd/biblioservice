#pragma once
// Паролі читачів: солоний хеш SHA-256 і локальне сховище (випуск 1.0.0 та запасний варіант).
// Пароль адміністратора сюди не входить і не змінюється.
#include <cstdint>
#include <map>
#include <random>
#include <string>

namespace biblioservice::auth {

constexpr const wchar_t* kDefaultReaderPassword = L"1234";   // початковий пароль усіх наявних читачів
constexpr size_t kMinPasswordLength = 4;
constexpr size_t kMaxPasswordLength = 64;

// ---- SHA-256 ----
inline std::string sha256Raw(const std::string& data) {
    static const uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    uint32_t h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };

    std::string msg = data;
    const uint64_t bit_len = static_cast<uint64_t>(data.size()) * 8ULL;
    msg.push_back(static_cast<char>(0x80));
    while (msg.size() % 64 != 56) {
        msg.push_back('\0');
    }
    for (int i = 7; i >= 0; --i) {
        msg.push_back(static_cast<char>((bit_len >> (i * 8)) & 0xff));
    }

    auto rotr = [](uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    for (size_t off = 0; off < msg.size(); off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(static_cast<unsigned char>(msg[off + i * 4])) << 24) |
                   (static_cast<uint32_t>(static_cast<unsigned char>(msg[off + i * 4 + 1])) << 16) |
                   (static_cast<uint32_t>(static_cast<unsigned char>(msg[off + i * 4 + 2])) << 8) |
                    static_cast<uint32_t>(static_cast<unsigned char>(msg[off + i * 4 + 3]));
        }
        for (int i = 16; i < 64; ++i) {
            const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            const uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const uint32_t ch = (e & f) ^ (~e & g);
            const uint32_t t1 = hh + S1 + ch + K[i] + w[i];
            const uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t t2 = S0 + mj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::string out(32, '\0');
    for (int i = 0; i < 8; ++i) {
        out[i * 4]     = static_cast<char>((h[i] >> 24) & 0xff);
        out[i * 4 + 1] = static_cast<char>((h[i] >> 16) & 0xff);
        out[i * 4 + 2] = static_cast<char>((h[i] >> 8) & 0xff);
        out[i * 4 + 3] = static_cast<char>(h[i] & 0xff);
    }
    return out;
}

inline std::wstring toHexW(const std::string& bytes) {
    static const wchar_t* digits = L"0123456789abcdef";
    std::wstring out;
    out.reserve(bytes.size() * 2);
    for (unsigned char c : bytes) {
        out.push_back(digits[c >> 4]);
        out.push_back(digits[c & 0x0f]);
    }
    return out;
}

// wchar_t -> UTF-8 (UTF-16 у Windows, UTF-32 в інших системах)
inline std::string wideToUtf8(const std::wstring& w) {
    std::string out;
    for (size_t i = 0; i < w.size(); ++i) {
        uint32_t cp = static_cast<uint32_t>(w[i]);
        if (sizeof(wchar_t) == 2 && cp >= 0xD800 && cp <= 0xDBFF && i + 1 < w.size()) {
            const uint32_t lo = static_cast<uint32_t>(w[i + 1]);
            if (lo >= 0xDC00 && lo <= 0xDFFF) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                ++i;
            }
        }
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

// Випадкова сіль: 16 шістнадцяткових символів
inline std::wstring makeSalt() {
    std::random_device rd;
    static const wchar_t* digits = L"0123456789abcdef";
    std::wstring salt;
    for (int i = 0; i < 16; ++i) {
        salt.push_back(digits[rd() & 0x0f]);
    }
    return salt;
}

// hex(SHA-256(сіль + ":" + пароль)). Той самий вираз на сервері: SHA2(CONCAT(salt, ':', password), 256)
inline std::wstring hashPassword(const std::wstring& salt, const std::wstring& password) {
    return toHexW(sha256Raw(wideToUtf8(salt + L":" + password)));
}

inline bool validatePassword(const std::wstring& password, std::wstring& error) {
    if (password.size() < kMinPasswordLength) {
        error = L"Пароль має містити щонайменше 4 символи.";
        return false;
    }
    if (password.size() > kMaxPasswordLength) {
        error = L"Пароль не може бути довшим за 64 символи.";
        return false;
    }
    return true;
}

struct Credential {
    std::wstring salt;
    std::wstring hash;
};

// Локальне сховище: для випуску 1.0.0 (без СКБД) і для читачів, яких немає в базі.
// Читач без запису має початковий пароль kDefaultReaderPassword.
class ReaderCredentials {
public:
    bool verify(const std::wstring& reader, const std::wstring& password) const {
        const auto it = items_.find(reader);
        if (it == items_.end()) {
            return password == kDefaultReaderPassword;
        }
        return hashPassword(it->second.salt, password) == it->second.hash;
    }

    void set(const std::wstring& reader, const std::wstring& password) {
        Credential c;
        c.salt = makeSalt();
        c.hash = hashPassword(c.salt, password);
        items_[reader] = std::move(c);
    }

private:
    std::map<std::wstring, Credential> items_;
};

} // namespace biblioservice::auth
