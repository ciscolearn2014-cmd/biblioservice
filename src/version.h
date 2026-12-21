#pragma once

#ifndef NOMINMAX
#define NOMINMAX            // щоб std::min / std::max не перекривалися макросами windows.h
#endif

// =====================================================================
//  Вибір випуску. Кожен випуск збирається окремо і містить лише свої функції.
//
//    /DBIBLIO_RELEASE=100   ->  1.0.0  Книги, Читачі, Постачальники (локальні дані)
//    /DBIBLIO_RELEASE=200   ->  2.0.0  + CD/Відео/Аудіо, Конференції, Платні послуги,
//                                        спільна БД MySQL, видача та повернення
//    /DBIBLIO_RELEASE=201   ->  2.0.1  + Журнал аудиту, картка читача, бронювання,
//                                        контроль прострочених видач, довідка
//
//  Значення за замовчуванням (рядок нижче) у git-тегах v1.0.0 / v2.0.0 / v2.0.1
//  відповідає цьому тегу, тож «збірка за замовчуванням» завжди дає саме цю версію.
// =====================================================================
#define BIBLIO_RELEASE_1_0_0 100
#define BIBLIO_RELEASE_2_0_0 200
#define BIBLIO_RELEASE_2_0_1 201

#ifndef BIBLIO_RELEASE
#define BIBLIO_RELEASE BIBLIO_RELEASE_2_0_1
#endif

#if BIBLIO_RELEASE != BIBLIO_RELEASE_1_0_0 && BIBLIO_RELEASE != BIBLIO_RELEASE_2_0_0 && BIBLIO_RELEASE != BIBLIO_RELEASE_2_0_1
#error "BIBLIO_RELEASE має бути 100, 200 або 201"
#endif

// Для розробки/демонстрації: 1 — повернути перемикач версій розділів у меню «Вигляд».
#ifndef BIBLIO_VERSION_SWITCHER
#define BIBLIO_VERSION_SWITCHER 0
#endif

// ---- Функції випуску ----
#define BIBLIO_FEATURE_MYSQL         (BIBLIO_RELEASE >= BIBLIO_RELEASE_2_0_0)  // спільна БД, синхронізація, налаштування MySQL
#define BIBLIO_FEATURE_LOANS         (BIBLIO_RELEASE >= BIBLIO_RELEASE_2_0_0)  // видача та повернення
#define BIBLIO_FEATURE_AUDIT         (BIBLIO_RELEASE >= BIBLIO_RELEASE_2_0_1)  // журнал аудиту
#define BIBLIO_FEATURE_READER_CARD   (BIBLIO_RELEASE >= BIBLIO_RELEASE_2_0_1)  // картка читача, бронювання
#define BIBLIO_FEATURE_RESERVATIONS  (BIBLIO_RELEASE >= BIBLIO_RELEASE_2_0_1)  // заявки на видачу
#define BIBLIO_FEATURE_OVERDUE       (BIBLIO_RELEASE >= BIBLIO_RELEASE_2_0_1)  // контроль прострочених видач
#define BIBLIO_FEATURE_HELP          (BIBLIO_RELEASE >= BIBLIO_RELEASE_2_0_1)  // вікно довідки (F1)

#define APP_NAME_STR       L"ІС «БібліоСервіс»"
#define APP_REVISION_STR   L"2"   // ревізія збірки: 2 — паролі читачів
#define APP_VERSION_V1_STR L"1.0.0"
#define APP_VERSION_V2_STR L"2.0.0"
#define APP_AUTHORS_STR    L"[ПІБ авторів, навчальна група]"
#define APP_SUPPORT_STR    L"[e-mail технічної підтримки], [телефон]"

#if BIBLIO_RELEASE == BIBLIO_RELEASE_1_0_0
#define APP_VERSION_STR    L"1.0.0"
#define APP_DBMS_STR       L"Локальні дані (без СКБД)"
#define APP_WINDOW_TITLE   L"ІС «БібліоСервіс» 1.0.0 — облік книг, читачів і постачальників"
#elif BIBLIO_RELEASE == BIBLIO_RELEASE_2_0_0
#define APP_VERSION_STR    L"2.0.0"
#define APP_DBMS_STR       L"MySQL 8.0 (utf8mb4, multi-device)"
#define APP_WINDOW_TITLE   L"ІС «БібліоСервіс» 2.0.0 — видача, платні послуги, спільна база MySQL"
#else
#define APP_VERSION_STR    L"2.0.1"
#define APP_DBMS_STR       L"MySQL 8.0 (utf8mb4, multi-device)"
#define APP_WINDOW_TITLE   L"ІС «БібліоСервіс» 2.0.1 — бронювання, контроль строків, журнал аудиту"
#endif
