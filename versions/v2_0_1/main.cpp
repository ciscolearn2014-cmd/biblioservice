#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include "version.h"
#include "mysql_gateway.hpp"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

namespace {

enum ControlIdsV201 {
 IDC_V201_LIST = 3001,
 IDC_V201_ROLE = 3002,
 IDC_V201_DB_BTN = 3003,
 IDC_V201_TITLE = 3004,
 IDC_V201_AUTHOR = 3005,
 IDC_V201_ADD_BOOK = 3006,
 IDC_V201_ISSUE = 3007,
 IDC_V201_SRV_KIND = 3008,
 IDC_V201_UNITS = 3009,
 IDC_V201_ADD_SRV = 3010,
 IDC_V201_REG_CONF = 3011,
 IDC_V201_HELP = 3012,
 IDC_V201_ABOUT = 3013,
 IDC_V201_STATUS = 3014
};

std::wstring ToWide(const std::string& s) {
 if (s.empty()) return L"";
 int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
 std::wstring out(static_cast<size_t>(n), L'\0');
 MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &out[0], n);
 return out;
}

std::string ToUtf8(const std::wstring& ws) {
 if (ws.empty()) return "";
 int n = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
 std::string out(static_cast<size_t>(n), '\0');
 WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), static_cast<int>(ws.size()), &out[0], n, nullptr, nullptr);
 return out;
}

struct StateV201 {
 std::string role = "Administrator";
 Biblio::MySqlGateway db{Biblio::DbConnectionConfig{}};
 std::vector<Biblio::BookRecord> books = {
 {1, "BK-001", "Сучасний C++", "Скотт Мейєрс", "Програмування", 5, 5, 1},
 {2, "BK-002", "Бази даних MySQL", "Віктор Кроль", "Бази даних", 4, 4, 2}
 };
 std::vector<Biblio::MediaRecord> media = {
 {1, "CD", "CD-001", "Електронний каталог та лекції", "Науковий центр", 3, 3, 0},
 {2, "Video", "VH-001", "Історія світового кіно", "Відеостудія", 2, 2, 1},
 {3, "Audio", "AC-001", "Аудіокнига: вибрані твори", "Студія звуку", 4, 4, 0}
 };
 std::vector<Biblio::ConferenceRecord> conferences = {
 {1, "Конференція з ІС бібліотек", "Конференц-зал №1", "2026-12-20", 60, 2}
 };
 std::vector<Biblio::ServiceRecord> services;
 std::vector<std::string> audit;

 HWND hList = nullptr;
 HWND hRole = nullptr;
 HWND hTitle = nullptr;
 HWND hAuthor = nullptr;
 HWND hSrvKind = nullptr;
 HWND hUnits = nullptr;
 HWND hStatus = nullptr;
 HFONT hFont = nullptr;
};

void LogV201(StateV201& st, const std::string& code, const std::string& detail) {
 st.audit.push_back("[" + st.role + "] " + code + ": " + detail);
 if (st.db.isConnected()) {
 std::string err;
 st.db.writeAudit(st.role, st.role, code, detail, err);
 }
}

void RefreshV201(StateV201& st) {
 SendMessageW(st.hList, LVM_DELETEALLITEMS, 0, 0);
 int row = 0;
 auto pushRow = [&](const std::string& c0, const std::string& c1, const std::string& c2, const std::string& c3) {
 std::wstring w0 = ToWide(c0), w1 = ToWide(c1), w2 = ToWide(c2), w3 = ToWide(c3);
 LVITEMW item{};
 item.mask = LVIF_TEXT;
 item.iItem = row;
 item.pszText = const_cast<wchar_t*>(w0.c_str());
 SendMessageW(st.hList, LVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(&item));
 auto setCol = [&](int idx, const std::wstring& txt) {
 LVITEMW sub{};
 sub.iSubItem = idx;
 sub.pszText = const_cast<wchar_t*>(txt.c_str());
 SendMessageW(st.hList, LVM_SETITEMTEXTW, static_cast<WPARAM>(row), reinterpret_cast<LPARAM>(&sub));
 };
 setCol(1, w1);
 setCol(2, w2);
 setCol(3, w3);
 ++row;
 };

 for (const auto& b: st.books) {
 pushRow("Книга [" + b.invNumber + "]", b.title, b.author,
 "Доступно: " + std::to_string(b.availableQty) + "/" + std::to_string(b.totalQty));
 }
 for (const auto& m: st.media) {
 pushRow(m.kind + " [" + m.invNumber + "]", m.title, m.creator,
 "Доступно: " + std::to_string(m.availableQty) + "/" + std::to_string(m.totalQty));
 }
 for (const auto& c: st.conferences) {
 pushRow("Конференція", c.title, c.hallName,
 "Місць: " + std::to_string(c.registeredCount) + "/" + std::to_string(c.capacity));
 }
 double sum = 0.0;
 for (const auto& s: st.services) {
 sum += s.totalAmount;
 std::ostringstream oss;
 oss << std::fixed << std::setprecision(2) << s.totalAmount << " грн (" << s.units << " од.)";
 pushRow("Послуга: " + s.kind, "Читач: " + s.readerCard, "Тариф", oss.str());
 }
 for (auto it = st.audit.rbegin(); it != st.audit.rend(); ++it) {
 pushRow("Аудит", *it, "Роль: " + st.role, "Зафіксовано");
 }

 std::ostringstream sb;
 sb << std::fixed << std::setprecision(2);
 sb << "Версія v" << Biblio::VersionInfo::kVersionString << " | Роль: " << st.role
 << " | MySQL: " << (st.db.isConnected() ? "Підключено": "Автономно")
 << " | Послуги: " << sum << " грн";
 std::wstring wsb = ToWide(sb.str());
 SendMessageW(st.hStatus, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(wsb.c_str()));
}

LRESULT CALLBACK WndProcV201(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
 auto* st = reinterpret_cast<StateV201*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
 switch (msg) {
 case WM_CREATE: {
 auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
 st = static_cast<StateV201*>(cs->lpCreateParams);
 SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
 st->hFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

 CreateWindowW(L"STATIC", L"Роль:", WS_CHILD | WS_VISIBLE, 14, 15, 42, 22, hwnd, nullptr, cs->hInstance, nullptr);
 st->hRole = CreateWindowW(L"COMBOBOX", nullptr, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
 60, 12, 140, 100, hwnd, reinterpret_cast<HMENU>(IDC_V201_ROLE), cs->hInstance, nullptr);
 SendMessageW(st->hRole, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Administrator"));
 SendMessageW(st->hRole, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Librarian"));
 SendMessageW(st->hRole, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Client"));
 SendMessageW(st->hRole, CB_SETCURSEL, 0, 0);

 CreateWindowW(L"BUTTON", L"Підключити MySQL", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 210, 12, 145, 25, hwnd, reinterpret_cast<HMENU>(IDC_V201_DB_BTN), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"Help", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 760, 12, 70, 25, hwnd, reinterpret_cast<HMENU>(IDC_V201_HELP), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"About", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 838, 12, 75, 25, hwnd, reinterpret_cast<HMENU>(IDC_V201_ABOUT), cs->hInstance, nullptr);

 CreateWindowW(L"STATIC", L"Книга:", WS_CHILD | WS_VISIBLE, 14, 48, 52, 22, hwnd, nullptr, cs->hInstance, nullptr);
 st->hTitle = CreateWindowW(L"EDIT", L"Патерни проєктування", WS_CHILD | WS_VISIBLE | WS_BORDER,
 70, 46, 200, 24, hwnd, reinterpret_cast<HMENU>(IDC_V201_TITLE), cs->hInstance, nullptr);
 st->hAuthor = CreateWindowW(L"EDIT", L"Еріх Гамма", WS_CHILD | WS_VISIBLE | WS_BORDER,
 278, 46, 150, 24, hwnd, reinterpret_cast<HMENU>(IDC_V201_AUTHOR), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"Додати книгу", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 436, 45, 120, 26, hwnd, reinterpret_cast<HMENU>(IDC_V201_ADD_BOOK), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"Видати 1-шу", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 564, 45, 115, 26, hwnd, reinterpret_cast<HMENU>(IDC_V201_ISSUE), cs->hInstance, nullptr);

 st->hSrvKind = CreateWindowW(L"COMBOBOX", nullptr, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
 14, 80, 125, 100, hwnd, reinterpret_cast<HMENU>(IDC_V201_SRV_KIND), cs->hInstance, nullptr);
 SendMessageW(st->hSrvKind, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Copy"));
 SendMessageW(st->hSrvKind, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Lamination"));
 SendMessageW(st->hSrvKind, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Internet"));
 SendMessageW(st->hSrvKind, CB_SETCURSEL, 0, 0);

 st->hUnits = CreateWindowW(L"EDIT", L"10", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
 147, 80, 55, 24, hwnd, reinterpret_cast<HMENU>(IDC_V201_UNITS), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"Оформити послугу", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 210, 79, 150, 26, hwnd, reinterpret_cast<HMENU>(IDC_V201_ADD_SRV), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"Запис на конференцію", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 368, 79, 175, 26, hwnd, reinterpret_cast<HMENU>(IDC_V201_REG_CONF), cs->hInstance, nullptr);

 st->hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
 WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
 14, 114, 900, 380, hwnd, reinterpret_cast<HMENU>(IDC_V201_LIST), cs->hInstance, nullptr);
 SendMessageW(st->hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

 auto addCol = [&](int idx, const wchar_t* title, int w) {
 LVCOLUMNW col{};
 col.mask = LVCF_TEXT | LVCF_WIDTH;
 col.pszText = const_cast<wchar_t*>(title);
 col.cx = w;
 SendMessageW(st->hList, LVM_INSERTCOLUMNW, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(&col));
 };
 addCol(0, L"Розділ", 165);
 addCol(1, L"Найменування / Подія", 300);
 addCol(2, L"Автор / Зал / Роль", 210);
 addCol(3, L"Показники", 225);

 st->hStatus = CreateWindowExW(0, STATUSCLASSNAMEW, nullptr, WS_CHILD | WS_VISIBLE,
 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDC_V201_STATUS), cs->hInstance, nullptr);

 EnumChildWindows(hwnd, [](HWND ch, LPARAM lp) -> BOOL {
 SendMessageW(ch, WM_SETFONT, static_cast<WPARAM>(lp), TRUE);
 return TRUE;
 }, reinterpret_cast<LPARAM>(st->hFont));

 LogV201(*st, "START", "Запуск ІС «БібліоСервіс» v2.0.1");
 RefreshV201(*st);
 return 0;
 }
 case WM_COMMAND: {
 if (!st) break;
 int id = LOWORD(wParam);
 int code = HIWORD(wParam);
 if (id == IDC_V201_ROLE && code == CBN_SELCHANGE) {
 wchar_t rb[64]{};
 GetWindowTextW(st->hRole, rb, 64);
 st->role = ToUtf8(rb);
 LogV201(*st, "ROLE", "Активна роль: " + st->role);
 RefreshV201(*st);
 } else if (id == IDC_V201_DB_BTN) {
 st->db.connect();
 LogV201(*st, "MYSQL", st->db.statusMessage());
 RefreshV201(*st);
 std::wstring m = ToWide(st->db.statusMessage());
 MessageBoxW(hwnd, m.c_str(), L"MySQL (v2.0.1)", MB_OK | MB_ICONINFORMATION);
 } else if (id == IDC_V201_ADD_BOOK) {
 if (st->role == "Client") {
 MessageBoxW(hwnd, L"Роль Client не має прав на додавання книг.", L"Доступ обмежено", MB_ICONWARNING);
 return 0;
 }
 wchar_t tb[256]{}, ab[256]{};
 GetWindowTextW(st->hTitle, tb, 256);
 GetWindowTextW(st->hAuthor, ab, 256);
 int nextId = static_cast<int>(st->books.size()) + 1;
 Biblio::BookRecord b{nextId, "BK-00" + std::to_string(nextId), ToUtf8(tb), ToUtf8(ab), "Загальне", 3, 3, 0};
 st->books.push_back(b);
 if (st->db.isConnected()) {
 std::string err;
 st->db.insertBook(b, err);
 }
 LogV201(*st, "BOOK_ADD", b.title);
 RefreshV201(*st);
 } else if (id == IDC_V201_ISSUE) {
 if (st->role == "Client") {
 MessageBoxW(hwnd, L"Видачу книг виконує Librarian або Administrator.", L"Доступ обмежено", MB_ICONWARNING);
 return 0;
 }
 if (!st->books.empty() && st->books[0].availableQty > 0) {
 st->books[0].availableQty -= 1;
 st->books[0].loansCount += 1;
 LogV201(*st, "BOOK_ISSUE", st->books[0].title);
 RefreshV201(*st);
 }
 } else if (id == IDC_V201_ADD_SRV) {
 wchar_t kb[64]{}, ub[32]{};
 GetWindowTextW(st->hSrvKind, kb, 64);
 GetWindowTextW(st->hUnits, ub, 32);
 std::string kind = ToUtf8(kb);
 int u = std::atoi(ToUtf8(ub).c_str());
 if (u <= 0) u = 1;
 double rate = (kind == "Lamination") ? Biblio::kPriceLaminationPerSheet: (kind == "Internet") ? Biblio::kPriceInternetPerMinute: Biblio::kPriceCopyPerPage;
 Biblio::ServiceRecord s{kind, "R-1001", u, rate, Biblio::roundAmount(rate * u)};
 st->services.push_back(s);
 if (st->db.isConnected()) {
 std::string err;
 st->db.insertService(s, err);
 }
 LogV201(*st, "SERVICE", kind + " x" + std::to_string(u));
 RefreshV201(*st);
 } else if (id == IDC_V201_REG_CONF) {
 if (!st->conferences.empty() && st->conferences[0].registeredCount < st->conferences[0].capacity) {
 st->conferences[0].registeredCount += 1;
 LogV201(*st, "CONF_REG", st->conferences[0].title);
 RefreshV201(*st);
 }
 } else if (id == IDC_V201_HELP) {
 MessageBoxW(hwnd,
 L"ІС «БібліоСервіс» v2.0.1\n\n"
 L"• Книги та медіафонд: додавання, видача, облік CD / Video / Audio.\n"
 L"• Послуги: Copy (2.50 грн), Lamination (15.00 грн), Internet (0.50 грн).\n"
 L"• Конференції: контроль місткості залу.\n"
 L"• Аудит: фіксація дій користувачів у таблиці та списку.",
 L"Help — Довідка (v2.0.1)", MB_OK | MB_ICONINFORMATION);
 } else if (id == IDC_V201_ABOUT) {
 MessageBoxW(hwnd,
 L"Програма: ІС «БібліоСервіс»\n"
 L"Версія: v" BIBLIO_VER_WIDE L"\n"
 L"Архітектура: окремі версії у Git (v1.0.0, v2.0.0, v2.0.1), C++17 + Win32 + MySQL",
 L"About — Про програму (v2.0.1)", MB_OK | MB_ICONINFORMATION);
 }
 return 0;
 }
 case WM_DESTROY:
 if (st && st->hFont) DeleteObject(st->hFont);
 PostQuitMessage(0);
 return 0;
 }
 return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
 INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES};
 InitCommonControlsEx(&icc);
 WNDCLASSW wc{};
 wc.lpfnWndProc = WndProcV201;
 wc.hInstance = hInstance;
 wc.lpszClassName = L"BiblioV201Class";
 wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
 wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
 RegisterClassW(&wc);

 StateV201 state;
 HWND hwnd = CreateWindowExW(0, wc.lpszClassName,
 L"ІС «БібліоСервіс» — Версія v" BIBLIO_VER_WIDE,
 WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 940, 550,
 nullptr, nullptr, hInstance, &state);
 ShowWindow(hwnd, nCmdShow);
 UpdateWindow(hwnd);

 MSG msg{};
 while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
 TranslateMessage(&msg);
 DispatchMessageW(&msg);
 }
 return static_cast<int>(msg.wParam);
}
