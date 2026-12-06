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
#include "version.h"
#include "mysql_gateway.hpp"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

namespace {

enum ControlIdsV1 {
 IDC_V1_LIST = 1001,
 IDC_V1_TITLE = 1002,
 IDC_V1_AUTHOR = 1003,
 IDC_V1_ADD_BOOK = 1004,
 IDC_V1_ISSUE = 1005,
 IDC_V1_DB_CHECK = 1006,
 IDC_V1_STATUS = 1007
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

struct StateV1 {
 Biblio::MySqlGateway db{Biblio::DbConnectionConfig{}};
 std::vector<Biblio::BookRecord> books = {
 {1, "BK-001", "Сучасний C++", "Скотт Мейєрс", "Програмування", 5, 5, 1},
 {2, "BK-002", "Бази даних MySQL", "Віктор Кроль", "Бази даних", 4, 4, 2}
 };
 std::vector<std::string> readers = {
 "R-1001: Тарас Шевченко (+380501112233)",
 "R-1002: Леся Українка (+380674445566)"
 };
 std::vector<std::string> suppliers = {
 "Основа — Олена Коваленко (книги та каталоги)"
 };
 HWND hList = nullptr;
 HWND hTitle = nullptr;
 HWND hAuthor = nullptr;
 HWND hStatus = nullptr;
 HFONT hFont = nullptr;
};

void RefreshV1(StateV1& st) {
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
 for (const auto& r: st.readers) {
 pushRow("Читач", r, "Абонемент", "Активний");
 }
 for (const auto& s: st.suppliers) {
 pushRow("Постачальник", s, "Контракт", "Діючий");
 }

 std::string sb = "Версія v" + std::string(Biblio::VersionInfo::kVersionString) +
 " (Базовий реліз) | MySQL: " + (st.db.isConnected() ? "Підключено": "Автономно");
 std::wstring wsb = ToWide(sb);
 SendMessageW(st.hStatus, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(wsb.c_str()));
}

LRESULT CALLBACK WndProcV1(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
 auto* st = reinterpret_cast<StateV1*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
 switch (msg) {
 case WM_CREATE: {
 auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
 st = static_cast<StateV1*>(cs->lpCreateParams);
 SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
 st->hFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

 CreateWindowW(L"STATIC", L"Назва:", WS_CHILD | WS_VISIBLE, 14, 16, 55, 22, hwnd, nullptr, cs->hInstance, nullptr);
 st->hTitle = CreateWindowW(L"EDIT", L"Нова книга v1.0.0", WS_CHILD | WS_VISIBLE | WS_BORDER,
 72, 14, 210, 24, hwnd, reinterpret_cast<HMENU>(IDC_V1_TITLE), cs->hInstance, nullptr);

 CreateWindowW(L"STATIC", L"Автор:", WS_CHILD | WS_VISIBLE, 290, 16, 50, 22, hwnd, nullptr, cs->hInstance, nullptr);
 st->hAuthor = CreateWindowW(L"EDIT", L"Автор", WS_CHILD | WS_VISIBLE | WS_BORDER,
 344, 14, 155, 24, hwnd, reinterpret_cast<HMENU>(IDC_V1_AUTHOR), cs->hInstance, nullptr);

 CreateWindowW(L"BUTTON", L"Додати книгу", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 508, 13, 120, 26, hwnd, reinterpret_cast<HMENU>(IDC_V1_ADD_BOOK), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"Видати 1-шу", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 636, 13, 115, 26, hwnd, reinterpret_cast<HMENU>(IDC_V1_ISSUE), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"MySQL", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 759, 13, 80, 26, hwnd, reinterpret_cast<HMENU>(IDC_V1_DB_CHECK), cs->hInstance, nullptr);

 st->hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
 WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
 14, 50, 825, 360, hwnd, reinterpret_cast<HMENU>(IDC_V1_LIST), cs->hInstance, nullptr);
 SendMessageW(st->hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

 auto addCol = [&](int idx, const wchar_t* title, int w) {
 LVCOLUMNW col{};
 col.mask = LVCF_TEXT | LVCF_WIDTH;
 col.pszText = const_cast<wchar_t*>(title);
 col.cx = w;
 SendMessageW(st->hList, LVM_INSERTCOLUMNW, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(&col));
 };
 addCol(0, L"Сутність", 160);
 addCol(1, L"Найменування", 280);
 addCol(2, L"Автор / Деталі", 200);
 addCol(3, L"Стан", 175);

 st->hStatus = CreateWindowExW(0, STATUSCLASSNAMEW, nullptr, WS_CHILD | WS_VISIBLE,
 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDC_V1_STATUS), cs->hInstance, nullptr);

 EnumChildWindows(hwnd, [](HWND ch, LPARAM lp) -> BOOL {
 SendMessageW(ch, WM_SETFONT, static_cast<WPARAM>(lp), TRUE);
 return TRUE;
 }, reinterpret_cast<LPARAM>(st->hFont));
 RefreshV1(*st);
 return 0;
 }
 case WM_COMMAND: {
 if (!st) break;
 int id = LOWORD(wParam);
 if (id == IDC_V1_ADD_BOOK) {
 wchar_t t[256]{}, a[256]{};
 GetWindowTextW(st->hTitle, t, 256);
 GetWindowTextW(st->hAuthor, a, 256);
 int nextId = static_cast<int>(st->books.size()) + 1;
 st->books.push_back({nextId, "BK-00" + std::to_string(nextId), ToUtf8(t), ToUtf8(a), "Загальне", 2, 2, 0});
 RefreshV1(*st);
 } else if (id == IDC_V1_ISSUE) {
 if (!st->books.empty() && st->books[0].availableQty > 0) {
 st->books[0].availableQty -= 1;
 st->books[0].loansCount += 1;
 RefreshV1(*st);
 }
 } else if (id == IDC_V1_DB_CHECK) {
 st->db.connect();
 RefreshV1(*st);
 std::wstring msg = ToWide(st->db.statusMessage());
 MessageBoxW(hwnd, msg.c_str(), L"MySQL (v1.0.0)", MB_OK | MB_ICONINFORMATION);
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
 wc.lpfnWndProc = WndProcV1;
 wc.hInstance = hInstance;
 wc.lpszClassName = L"BiblioV1Class";
 wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
 wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
 RegisterClassW(&wc);

 StateV1 state;
 HWND hwnd = CreateWindowExW(0, wc.lpszClassName,
 L"ІС «БібліоСервіс» — Версія v" BIBLIO_VER_WIDE,
 WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 870, 470,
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
