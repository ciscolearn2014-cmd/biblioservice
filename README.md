# ІС «БібліоСервіс»

Інформаційна система обліку бібліотеки: книги й носії, читачі, видача та бронювання, постачальники,
конференції, платні послуги, журнал аудиту. Win32 (C++17) + MySQL 8.0, кілька екземплярів програми
працюють з однією базою.

## Випуски

Кожен випуск збирається **окремо** і містить лише свої функції. Набір функцій задається макросом
`BIBLIO_RELEASE` у `src/version.h`; у git кожен випуск має власний тег і гілку.

| Випуск | Тег | Гілка | Що входить |
| --- | --- | --- | --- |
| 1.0.0 | `v1.0.0` | `release/1.0.0` | Книги, Читачі, Постачальники; ролі, пошук, сортування; локальні дані |
| 2.0.0 | `v2.0.0` | `release/2.0.0` | + CD/Відео/Аудіо, Конференції, Платні послуги; спільна БД MySQL, синхронізація; видача й повернення |
| 2.0.1 | `v2.0.1` | `main` | + Журнал аудиту, картка читача, бронювання й заявки, контроль прострочених видач, довідка (F1) |

## Структура

```
src/            main.cpp, ui_forms.hpp, mysql_gateway.hpp, version.h
sql/            schema_v8.sql, seed_demo_data.sql, server_extras.sql
installer/      BiblioService.iss (Inno Setup)
.github/        збірка всіх випусків у GitHub Actions
CMakeLists.txt  три цілі: BiblioService_1_0_0, _2_0_0, _2_0_1
CHANGELOG.md
```

## Збірка

Потрібні Windows 10/11 і Visual Studio 2022 (робоче навантаження «Розробка класичних програм на C++»).

```
cmake -S . -B build
cmake --build build --config Release
```

Результат: `build\Release\BiblioService_1_0_0.exe`, `..._2_0_0.exe`, `..._2_0_1.exe`.
Один випуск: `cmake --build build --config Release --target BiblioService_2_0_0`.
У Visual Studio: «Файл → Відкрити → Папка», вибрати корінь репозиторію.

Збірка без CMake (будь-який випуск): `cl /std:c++17 /utf-8 /DUNICODE /D_UNICODE /DBIBLIO_RELEASE=201 src\main.cpp user32.lib comctl32.lib`.

## База даних (випуски 2.0.0 та 2.0.1)

1. Встановіть MySQL 8.0 і виконайте `sql/schema_v8.sql` (програма також створює потрібні таблиці автоматично).
2. Для демонстрації: `sql/seed_demo_data.sql` (містить кілька прострочених видач).
3. Необов'язково: `sql/server_extras.sql` (тригер і функція розрахунку вартості).
4. У програмі: Файл → Налаштування MySQL (потрібна роль адміністратора).

## Робота з git

```
git remote add origin https://github.com/<користувач>/BiblioService.git
git push -u origin main --tags
git push origin release/1.0.0 release/2.0.0
```

* `main` — поточна розробка (останній випуск).
* `release/x.y.z` — підтримка випуску; виправлення вносяться сюди й переносяться в `main` через `git cherry-pick`.
* Нова функція: гілка `feature/<назва>` → Pull Request у `main`.
* Новий випуск: змінити значення за замовчуванням у `src/version.h`, оновити `CHANGELOG.md`, створити тег
  `git tag -a vX.Y.Z -m "Випуск X.Y.Z"`.

Переглянути конкретний випуск: `git checkout v1.0.0`.
Порівняти випуски: `git diff v1.0.0 v2.0.0 --stat`.

## Інсталятор

`ISCC /DMyAppVersion=2.0.1 installer\BiblioService.iss` (після збірки відповідного випуску).
