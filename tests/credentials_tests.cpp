// Тести модуля паролів (чистий C++, без Win32): ctest або вручну.
#include "credentials.hpp"
#include <cstdio>
#include <cstdlib>

using namespace biblioservice::auth;

static int g_failed = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("ПРОВАЛ: %s (рядок %d)\n", #cond, __LINE__); ++g_failed; } } while (0)

int main() {
    // Еталонні значення SHA-256 (звірено з Python hashlib)
    CHECK(toHexW(sha256Raw("")) == L"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(hashPassword(L"abcd1234abcd1234", L"1234") == L"0d46a82d5434f82f8017616004529de795e1c12ddcb9ec2b13d51797124bd355");
    CHECK(toHexW(sha256Raw(std::string(1000, 'a'))) == L"41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3");

    // Кирилиця й символи поза BMP хешуються як UTF-8
    CHECK(toHexW(sha256Raw(wideToUtf8(L"пароль😀"))) == L"bc4691e09d44e94dfdfceab68611fd3323668bcbc0720517721283c6858c50d6");

    // Сіль унікальна й має 16 символів
    const std::wstring s1 = makeSalt();
    const std::wstring s2 = makeSalt();
    CHECK(s1.size() == 16 && s2.size() == 16 && s1 != s2);

    // Правила пароля
    std::wstring err;
    CHECK(!validatePassword(L"123", err));
    CHECK(validatePassword(L"1234", err));
    CHECK(!validatePassword(std::wstring(65, L'x'), err));

    // Локальне сховище: початковий пароль 1234, потім особистий
    ReaderCredentials store;
    CHECK(store.verify(L"Коваленко Олена Сергіївна", L"1234"));
    CHECK(!store.verify(L"Коваленко Олена Сергіївна", L"0000"));
    store.set(L"Коваленко Олена Сергіївна", L"новий-пароль");
    CHECK(store.verify(L"Коваленко Олена Сергіївна", L"новий-пароль"));
    CHECK(!store.verify(L"Коваленко Олена Сергіївна", L"1234"));
    CHECK(store.verify(L"Мельник Ігор Володимирович", L"1234"));   // інші читачі не зачеплені

    if (g_failed == 0) {
        std::printf("Усі тести пройдено.\n");
    }
    return g_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
