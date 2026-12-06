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

enum ControlIdsV200 {
 IDC_V200_LIST = 2001,
 IDC_V200_ROLE = 2002,
 IDC_V200_SRV_KIND = 2003,
 IDC_V200_UNITS = 2004,
 IDC_V200_ADD_SRV = 2005,
 IDC_V200_REG_CONF = 2006,
 IDC_V200_STATUS = 2007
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

struct StateV200 {
 std::string role = "Librarian";
 std::vector<Biblio::MediaRecord> media = {
 {1, "CD", "CD-001", "Електронний каталог та лекції", "Науковий центр", 3, 3, 0},
 {2, "Video", "VH-001", "Історія світового кіно", "Відеостудія", 2, 2, 1},
 {3, "Audio", "AC-001", "Аудіокнига: вибрані твори", "Студія звуку", 4, 4, 0}
 };
 std::vector<Biblio::ConferenceRecord> conferences = {
 {1, "Конференція з ІС бібліотек", "Конференц-зал №1", "2026-12-20", 60, 2}
 };
 std::vector<Biblio::ServiceRecord> services;
 HWND hList = nullptr;
 HWND hRole = nullptr;
 HWND hSrvKind = nullptr;
 HWND hUnits = nullptr;
 HWND hStatus = nullptr;
 HFONT hFont = nullptr;
};

void RefreshV200(StateV200& st) {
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
 std::ostringstream sb;
 sb << std::fixed << std::setprecision(2);
 sb << "Версія v" << Biblio::VersionInfo::kVersionString << " | Роль: " << st.role
 << " | Послуги: " << sum << " грн | Конференція: " << st.conferences[0].registeredCount << "/" << st.conferences[0].capacity;
 std::wstring wsb = ToWide(sb.str());
 SendMessageW(st.hStatus, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(wsb.c_str()));
}

LRESULT CALLBACK WndProcV200(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
 auto* st = reinterpret_cast<StateV200*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
 switch (msg) {
 case WM_CREATE: {
 auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
 st = static_cast<StateV200*>(cs->lpCreateParams);
 SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
 st->hFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

 CreateWindowW(L"STATIC", L"Роль:", WS_CHILD | WS_VISIBLE, 14, 16, 42, 22, hwnd, nullptr, cs->hInstance, nullptr);
 st->hRole = CreateWindowW(L"COMBOBOX", nullptr, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
 60, 14, 130, 100, hwnd, reinterpret_cast<HMENU>(IDC_V200_ROLE), cs->hInstance, nullptr);
 SendMessageW(st->hRole, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Librarian"));
 SendMessageW(st->hRole, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Client"));
 SendMessageW(st->hRole, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Administrator"));
 SendMessageW(st->hRole, CB_SETCURSEL, 0, 0);

 CreateWindowW(L"STATIC", L"Послуга:", WS_CHILD | WS_VISIBLE, 200, 16, 60, 22, hwnd, nullptr, cs->hInstance, nullptr);
 st->hSrvKind = CreateWindowW(L"COMBOBOX", nullptr, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
 264, 14, 120, 100, hwnd, reinterpret_cast<HMENU>(IDC_V200_SRV_KIND), cs->hInstance, nullptr);
 SendMessageW(st->hSrvKind, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Copy"));
 SendMessageW(st->hSrvKind, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Lamination"));
 SendMessageW(st->hSrvKind, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Internet"));
 SendMessageW(st->hSrvKind, CB_SETCURSEL, 0, 0);

 st->hUnits = CreateWindowW(L"EDIT", L"10", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
 392, 14, 55, 24, hwnd, reinterpret_cast<HMENU>(IDC_V200_UNITS), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"Оформити послугу", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 455, 13, 150, 26, hwnd, reinterpret_cast<HMENU>(IDC_V200_ADD_SRV), cs->hInstance, nullptr);
 CreateWindowW(L"BUTTON", L"Запис на конференцію", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
 613, 13, 175, 26, hwnd, reinterpret_cast<HMENU>(IDC_V200_REG_CONF), cs->hInstance, nullptr);

 st->hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
 WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
 14, 50, 875, 370, hwnd, reinterpret_cast<HMENU>(IDC_V200_LIST), cs->hInstance, nullptr);
 SendMessageW(st->hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

 auto addCol = [&](int idx, const wchar_t* title, int w) {
 LVCOLUMNW col{};
 col.mask = LVCF_TEXT | LVCF_WIDTH;
 col.pszText = const_cast<wchar_t*>(title);
 col.cx = w;
 SendMessageW(st->hList, LVM_INSERTCOLUMNW, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(&col));
 };
 addCol(0, L"Тип / Послуга", 165);
 addCol(1, L"Найменування", 285);
 addCol(2, L"Автор / Зал", 200);
 addCol(3, L"Показники", 215);

 st->hStatus = CreateWindowExW(0, STATUSCLASSNAMEW, nullptr, WS_CHILD | WS_VISIBLE,
 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDC_V200_STATUS), cs->hInstance, nullptr);

 EnumChildWindows(hwnd, [](HWND ch, LPARAM lp) -> BOOL {
 SendMessageW(ch, WM_SETFONT, static_cast<WPARAM>(lp), TRUE);
 return TRUE;
 }, reinterpret_cast<LPARAM>(st->hFont));
 RefreshV200(*st);
 return 0;
 }
 case WM_COMMAND: {
 if (!st) break;
 int id = LOWORD(wParam);
 int code = HIWORD(wParam);
 if (id == IDC_V200_ROLE && code == CBN_SELCHANGE) {
 wchar_t rb[64]{};
 GetWindowTextW(st->hRole, rb, 64);
 st->role = ToUtf8(rb);
 RefreshV200(*st);
 } else if (id == IDC_V200_ADD_SRV) {
 wchar_t kb[64]{}, ub[32]{};
 GetWindowTextW(st->hSrvKind, kb, 64);
 GetWindowTextW(st->hUnits, ub, 32);
 std::string kind = ToUtf8(kb);
 int u = std::atoi(ToUtf8(ub).c_str());
 if (u <= 0) u = 1;
 double rate = (kind == "Lamination") ? Biblio::kPriceLaminationPerSheet: (kind == "Internet") ? Biblio::kPriceInternetPerMinute: Biblio::kPriceCopyPerPage;
 st->services.push_back({kind, "R-1001", u, rate, Biblio::roundAmount(rate * u)});
 RefreshV200(*st);
 } else if (id == IDC_V200_REG_CONF) {
 if (!st->conferences.empty() && st->conferences[0].registeredCount < st->conferences[0].capacity) {
 st->conferences[0].registeredCount += 1;
 RefreshV200(*st);
 }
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
 wc.lpfnWndProc = WndProcV200;
 wc.hInstance = hInstance;
 wc.lpszClassName = L"BiblioV200Class";
 wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
 wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
 RegisterClassW(&wc);

 StateV200 state;
 HWND hwnd = CreateWindowExW(0, wc.lpszClassName,
 L"ІС «БібліоСервіс» — Версія v" BIBLIO_VER_WIDE,
 WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 920, 490,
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
